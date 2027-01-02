package life.neurone.shared.ui

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.BoxWithConstraints
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.WindowInsets
import androidx.compose.foundation.layout.WindowInsetsSides
import androidx.compose.foundation.layout.add
import androidx.compose.foundation.layout.consumeWindowInsets
import androidx.compose.foundation.layout.displayCutout
import androidx.compose.foundation.layout.ime
import androidx.compose.foundation.layout.only
import androidx.compose.foundation.layout.systemBars
import androidx.compose.foundation.layout.union
import androidx.compose.foundation.layout.widthIn
import androidx.compose.foundation.layout.windowInsetsPadding
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.ui.Alignment
import androidx.compose.material3.TextButton
import androidx.compose.material3.NavigationRail
import androidx.compose.material3.NavigationRailItem
import androidx.compose.foundation.layout.padding
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.DateRange
import androidx.compose.material.icons.filled.Lock
import androidx.compose.material.icons.filled.PlayArrow
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material.icons.filled.ShoppingCart
import androidx.compose.material3.Icon
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.Surface
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.runtime.Composable
import androidx.compose.runtime.CompositionLocalProvider
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.MutableState
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.compositionLocalOf
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.layout.SubcomposeLayout
import androidx.compose.ui.platform.testTag
import androidx.compose.ui.semantics.clearAndSetSemantics
import androidx.compose.ui.unit.dp
import androidx.compose.ui.graphics.vector.ImageVector
import life.neurone.core.setup.SetupFlow
import life.neurone.core.common.StorageProtection
import life.neurone.core.protocol.PersistedKeys
import life.neurone.shared.AppServices
import life.neurone.shared.KeepScreenOn
import life.neurone.shared.LocalScreenAwakeGuard
import life.neurone.shared.LocalScreenCaptureGuard
import life.neurone.shared.PlatformServices
import life.neurone.shared.migration.ClearStep
import life.neurone.shared.migration.EraseStep
import life.neurone.shared.resources.*
import life.neurone.shared.text.InstallValidationText
import org.jetbrains.compose.resources.StringResource
import org.jetbrains.compose.resources.stringResource

/** Storage keys of the onboarding steps. The values are the ones the Android app has always written. */
object OnboardingKeys {
    const val BIPA_ACCEPTED = "np.onboarding.bipa-accepted"

    /** Set by either answer to the biometric release, so a decline is remembered and the screen is not asked again. */
    const val BIPA_SHOWN = "np.onboarding.bipa-shown"
    const val CONSENT_SHOWN = "np.onboarding.consent-shown"
}

/** Where a screen reports the outcome of an action (an upload, a refusal) without leaving the screen. */
val LocalSnackbarHost = compositionLocalOf { SnackbarHostState() }

/** The five top-level destinations, in tab order. */
enum class AppTab(val label: StringResource, val icon: ImageVector) {
    SESSION(Res.string.session_title, Icons.Filled.PlayArrow),
    HISTORY(Res.string.tab_history, Icons.Filled.DateRange),
    CONSUMABLES(Res.string.tab_consumables, Icons.Filled.ShoppingCart),
    PRIVACY(Res.string.setup_privacy_card_title, Icons.Filled.Lock),
    SETTINGS(Res.string.tab_settings, Icons.Filled.Settings),
}

/**
 * The whole app, for every platform: onboarding gates, then the five tabs.
 *
 * Onboarding gates precede ALL personal-data collection or display (age gate before consent layers,
 * BIPA release before EEG), and the order is decided here, once, so no platform can reorder it.

 * There is no per-host override: every tab is the shared screen, so the platforms can differ only through
 * `PlatformServices`.
 */
@Composable
fun NeurOneApp(services: AppServices) {
    // The validator's messages are locale keys until their text is read (asynchronously, once).
    InstallValidationText()
    MaterialTheme {
        CompositionLocalProvider(
            LocalScreenCaptureGuard provides services.screenCaptureGuard,
            LocalScreenAwakeGuard provides services.screenAwakeGuard,
        ) {
            KeepScreenOnDuringClearOrErase(services)
            // The hosts draw this edge to edge (the iOS host ignores the safe area, an Android window is edge to edge from targetSdk 35),
            // so the background reaches every edge and the content is kept out of the safe area here, once: the top (status bar,
            // camera) and both sides, where a landscape camera or a vertical system bar can sit and can move when the window changes
            // (iPhone Duo puts its bar on a side and changes size at every fold). The bottom is left to each screen, so the main bottom bar
            // can reach under the home indicator and stay under the keyboard while the screen above it keeps clear of both.
            Column(Modifier.wholeWindow()) {
                SimulatedHubNotice(services)
                StorageNotice(services)
                UnreadableHealthDataNotice(services)
                PresenceGate(services) {
                    Root(services)
                    HeldWithdrawalsQuestion(services)
                }
            }
        }
    }
}

/**
 * Keeps a phone's screen on while it is cleared or erased (`SWR-MG-06`, `SWR-MG-17` (f)), from the first step to the last, the waits for the
 * network included. The two pages do not ask for it themselves, because [PresenceGate] takes them away when it closes, and what they show goes on.
 */
@Composable
private fun KeepScreenOnDuringClearOrErase(services: AppServices) {
    val clear = services.clearing.model.collectAsState().value?.step?.collectAsState()?.value
    val erase = services.eraseDevice?.step?.collectAsState()?.value
    if (clear == ClearStep.Running || erase == EraseStep.Running) KeepScreenOn()
}

/** The background to every edge of the window, and the content out of its safe area at the top and both sides. */
@Composable
private fun Modifier.wholeWindow(): Modifier = fillMaxSize()
    .background(MaterialTheme.colorScheme.background)
    .windowInsetsPadding(safeAreaInsets().only(WindowInsetsSides.Top + WindowInsetsSides.Horizontal))

/**
 * The whole app on a host that keeps its state on disk: the screens of the run [holder] holds, composed again from scratch when a phone's is
 * replaced after an erase (`SWR-MG-17` (d)) or after the clear that follows a move (`SWR-MG-06`), so no screen keeps a reference to, or state
 * from, the run that was dropped. The fresh run then says what was done, until the person dismisses it ([ErasedNotice], [ClearedNotice]).
 * While there is no run yet, the one page there is says what is being finished ([StoppedClearPage]).
 */
@Composable
fun NeurOneApp(holder: life.neurone.shared.RestartableAppServices) {
    val services by holder.current.collectAsState()
    val wiped by holder.lastErase.collectAsState()
    val run = services
    if (run != null) {
        androidx.compose.runtime.key(run) { NeurOneApp(run) }
    } else {
        holder.stopped?.let { clear ->
            MaterialTheme {
                CompositionLocalProvider(LocalScreenAwakeGuard provides holder.screenAwakeGuard) {
                    Column(Modifier.wholeWindow()) { StoppedClearPage(clear, holder.platform, holder::finish) }
                }
            }
        }
    }
    wiped?.let { done ->
        MaterialTheme {
            when (done) {
                is EraseStep.Done -> ErasedNotice(done, holder.platform) { holder.acknowledgeErase() }
                is ClearStep.Done -> ClearedNotice(done) { holder.acknowledgeErase() }
            }
        }
    }
}

/**
 * Says so, above every screen, when the hub this app is talking to is the simulator's twin and not a helmet (`REQ-SIMFW-19` (c)). Nothing
 * when the host has a real central.
 */
@Composable
private fun SimulatedHubNotice(services: AppServices) {
    if (!services.platform.simulatedHub) return
    Surface(color = MaterialTheme.colorScheme.tertiaryContainer, contentColor = MaterialTheme.colorScheme.onTertiaryContainer) {
        Text(
            stringResource(Res.string.simulated_hub_notice),
            modifier = Modifier.padding(12.dp).testTag(SIMULATED_HUB_NOTICE_TAG),
            style = MaterialTheme.typography.bodyMedium,
        )
    }
}

const val SIMULATED_HUB_NOTICE_TAG = "simulated_hub_notice"

/**
 * Says so when the protected data is not sealed on this run (desktop audit item 1, SWR-MG-13). Locked: the saved data cannot be
 * opened and is untouched, and what is done now is not saved. Unsealed: the host has no usable credential store, so the data is
 * on disk as plain text; said on every host that keeps state on disk, phones included (`SWR-MG-13` (c), `OI-PRIV-61`), and a host
 * that keeps it in memory only says that instead. Shown above every screen, and nothing when the data is sealed.
 */
@Composable
private fun StorageNotice(services: AppServices) {
    val text = when {
        services.platform.holdsStateInMemoryOnly -> Res.string.storage_memory_only_notice
        services.storageProtection == StorageProtection.LOCKED -> Res.string.storage_locked_notice
        services.storageProtection == StorageProtection.UNSEALED -> Res.string.storage_unsealed_notice
        else -> return
    }
    Surface(color = MaterialTheme.colorScheme.errorContainer, contentColor = MaterialTheme.colorScheme.onErrorContainer) {
        Text(stringResource(text), modifier = Modifier.padding(12.dp), style = MaterialTheme.typography.bodyMedium)
    }
}

/**
 * Says so when some of the person's saved health data could not be opened because the key that protected it is gone (`REQ-PRES-09` (d),
 * #936): the system deletes the gate's key when the screen lock or passcode is removed, and the app then opens with that data absent. The
 * person can restore it from a backup; they dismiss the notice, and it comes back only if more data turns out unreadable.
 */
@Composable
private fun UnreadableHealthDataNotice(services: AppServices) {
    val show by services.unreadableHealthData.collectAsState()
    if (!show) return
    Surface(color = MaterialTheme.colorScheme.errorContainer, contentColor = MaterialTheme.colorScheme.onErrorContainer) {
        Column(Modifier.padding(12.dp).testTag(UNREADABLE_HEALTH_DATA_NOTICE_TAG)) {
            Text(stringResource(Res.string.presence_unreadable_notice), style = MaterialTheme.typography.bodyMedium)
            TextButton(onClick = { services.acknowledgeUnreadableHealthData() }) { Text(stringResource(Res.string.common_ok)) }
        }
    }
}

const val UNREADABLE_HEALTH_DATA_NOTICE_TAG = "unreadable_health_data_notice"

/**
 * Three pages come before everything of a person's, whoever is open: the clear of this phone once it is confirmed ([AppServices.clearing]),
 * the erase of this device once it is asked for ([AppServices.eraseDevice]) and the report of a restore ([AppServices.restoreReport]). A
 * move straight from or to another phone is a page like them from the start ([AppServices.receiving], [AppServices.sending]), and so are a
 * backup and a restore ([AppServices.backingUp], [AppServices.restoring]).
 *
 * Whose state is shown (`REQ-SW03-47` (a), (b)): with no profile open, the person chooses theirs or adds one before anything of a person's
 * is collected or shown; with one open, that person's own onboarding and then the app, composed afresh for each person so no screen
 * keeps another person's state.
 */
@Composable
private fun Root(services: AppServices) {
    val openId by services.openProfile.idFlow.collectAsState()
    val id = openId
    // The page the open person chose. It outlives those pages, so back from a clear that failed is Settings again, where it was asked for.
    val chosen = remember(id) { mutableStateOf<AppTab?>(null) }

    val clearing by services.clearing.model.collectAsState()
    val confirmed = clearing
    val erasing = services.eraseDevice?.takeIf { it.step.collectAsState().value != EraseStep.Idle }
    val restored by services.restoreReport.collectAsState()
    val report = restored
    val moveHere = services.receiving.model.collectAsState().value
    val moveAway = services.sending.phase.collectAsState().value
    val restore = services.restoring.page.collectAsState().value
    val backup = services.backingUp.page.collectAsState().value
    if (confirmed != null || erasing != null || report != null || moveHere != null || moveAway != null || restore != null || backup != null) {
        Frame(services, AppTab.SETTINGS, onSelect = null) { modifier ->
            if (confirmed != null) ClearSteps(services, confirmed, services.clearing::leave, modifier)
            else if (erasing != null) ErasePage(services, erasing, modifier)
            else if (report != null) RestoredPage(report, services::acknowledgeRestore, modifier)
            else if (moveHere != null) MigrationLinkReceiveScreen(services, moveHere, services.receiving::leave, modifier)
            else if (moveAway != null) MigrationLinkSendScreen(services, moveAway, services.sending::leave, modifier)
            else if (restore != null) MigrationRestoreScreen(services, restore, modifier)
            else if (backup != null) MigrationBackupScreen(services, backup.model, services.backingUp::leave, modifier, held = backup)
        }
        return
    }
    if (id == null) {
        val hub by services.gattManager.hubIdentifier.collectAsState()
        PageBeforeTheApp(services) {
            ProfilesScreen(
                store = services.limitsStore,
                onDone = {},
                choosing = true,
                onRemove = { services.removeProfile(it) },
                removalBlocked = services::removalBlocked,
                stealthLockedByOwner = services.stealthForbidden(hub),
            )
        }
        return
    }
    androidx.compose.runtime.key(id) { PersonRoot(services, chosen) }
}

/** The open person's onboarding gates, then the app: the age declaration, the biometric release and research consent are each person's own. */
@Composable
private fun PersonRoot(services: AppServices, chosen: MutableState<AppTab?>) {
    val kv = services.keyValueStore
    var ageConfirmed by remember { mutableStateOf(kv.getBoolean(PersistedKeys.AGE_CONFIRMED_KEY)) }
    // An install that accepted before the shown flag existed has answered.
    var bipaAnswered by remember {
        mutableStateOf(kv.getBoolean(OnboardingKeys.BIPA_SHOWN) || kv.getBoolean(OnboardingKeys.BIPA_ACCEPTED))
    }
    var consentShown by remember { mutableStateOf(kv.getBoolean(OnboardingKeys.CONSENT_SHOWN)) }

    when {
        !ageConfirmed -> PageBeforeTheApp(services) {
            AgeGateScreen(
                onConfirmed = {
                    kv.putBoolean(PersistedKeys.AGE_CONFIRMED_KEY, true)
                    ageConfirmed = true
                },
            )
        }
        !bipaAnswered -> PageBeforeTheApp(services) { BipaConsentScreen(
            onAccepted = {
                kv.putBoolean(OnboardingKeys.BIPA_ACCEPTED, true)
                kv.putBoolean(OnboardingKeys.BIPA_SHOWN, true)
                bipaAnswered = true
            },
            // Declined: EEG stays off (the protocol menu's consent gate reads the accepted flag), and the rest of the app opens.
            onDeclined = {
                kv.putBoolean(OnboardingKeys.BIPA_ACCEPTED, false)
                kv.putBoolean(OnboardingKeys.BIPA_SHOWN, true)
                bipaAnswered = true
            },
        ) }
        // Research-consent onboarding (L1–L4) follows biometric consent, before the app proper.
        // All layers are optional.
        !consentShown -> PageBeforeTheApp(services) {
            ConsentOnboardingScreen(
                store = services.consentStore,
                onComplete = {
                    kv.putBoolean(OnboardingKeys.CONSENT_SHOWN, true)
                    consentShown = true
                },
            )
        }
        else -> {
            val live by services.eegLive.open.collectAsState()
            val helmetLinked by services.gattManager.allCharacteristicsResolved.collectAsState()
            // The whole window, so its label is; never over a linked helmet, whose Stop has to stay in reach (SWR-SS-09).
            if (live && !helmetLinked) {
                PageBeforeTheApp(services) { EegLiveScreen(services.eegLive, services.eegPlayback, services.platform.rememberFileTransfer(), onDone = { services.eegLive.open.value = false }) }
            } else {
                MainScaffold(services, chosen)
            }
        }
    }
}

/**
 * What a page that comes before the app stands in: the choice of a profile, and each person's first ones. It has no destinations, so it
 * keeps clear of the bottom of the safe area, and of the keyboard, itself.
 *
 * A session goes on while such a page shows, for one when a move opens the profile of the person who was moved (`SWR-MG-10`). So the panic
 * control is over it too, in the place that [Frame] gives it (`SWR-SS-09`), and the page ends above the control meanwhile: what is at its
 * foot can be the button that declines a consent.
 */
@Composable
private fun PageBeforeTheApp(services: AppServices, page: @Composable () -> Unit) {
    val room = roomForPanicControl(services)
    SubcomposeLayout(Modifier.fillMaxSize()) { constraints ->
        val window = constraints.copy(minWidth = 0, minHeight = 0)
        val wide = window.maxWidth.toDp() >= WIDE_LAYOUT_MIN_WIDTH
        // The app's bar is measured and not placed, so it does not show: how high it is depends on the size of the text.
        val bar = if (wide || room == 0.dp) null else subcompose(BeforeTheApp.BAR) {
            Box(Modifier.clearAndSetSemantics {}) { BottomBar(AppTab.SETTINGS, onSelect = null) }
        }.single().measure(window).height.toDp()
        val shown = subcompose(BeforeTheApp.PAGE) {
            val foot = if (bar == null) safeAreaInsets() else WindowInsets(bottom = bar)
            Box(Modifier.windowInsetsPadding(bottomInsets(services.platform, foot.add(WindowInsets(bottom = room))))) { page() }
            PanicControlLayer(services, Modifier.windowInsetsPadding(foot.only(WindowInsetsSides.Bottom)))
        }.map { it.measure(window) }
        layout(constraints.maxWidth, constraints.maxHeight) { shown.forEach { it.place(0, 0) } }
    }
}

/** What [PageBeforeTheApp] lays out: the app's bar, for its height only, and the page with the panic control over it. */
private enum class BeforeTheApp { BAR, PAGE }

@Composable
private fun MainScaffold(services: AppServices, chosen: MutableState<AppTab?>) {
    // Parity with MainTabView of the retired SwiftUI app: until hardware setup has finished once, the Session tab cannot be
    // reached and the app opens on Settings, where the setup wizard is shown.
    val flow = remember { SetupFlow(services.keyValueStore) }
    var setupComplete by remember { mutableStateOf(flow.isFirstSetupComplete) }
    val first = remember { if (setupComplete) AppTab.SESSION else AppTab.SETTINGS }
    val selected = chosen.value ?: first

    // The warranty owner's page is put first for a helmet whose owner has never been asked, once the first setup is done (`REQ-SHDR-10` (o)).
    val hub by services.gattManager.hubIdentifier.collectAsState()
    val ownerOffer = remember { OwnerFirstOffer(services.warrantyAnalyticsGate) }
    var ownerFirst by remember { mutableStateOf(false) }
    // Someone here handed the open person the owner role (`REQ-SW03-48` (f), (h)): they are asked as their profile opens, before anything else.
    val me = services.openProfile.id
    var takeOver by remember { mutableStateOf(services.ownerHandOver.handedBy(me) != null) }
    // Held back while the owner is backing up or restoring from Settings: it would end the run, or drop a backup not yet saved to its file.
    var ownerBusy by remember { mutableStateOf(false) }
    LaunchedEffect(hub, setupComplete, ownerBusy, takeOver) {
        val h = hub
        if (setupComplete && !ownerBusy && !takeOver && h != null && ownerOffer.due(h) && services.ownerHandOver.isOpenTo(me, h)) {
            ownerOffer.markOffered(h)
            ownerFirst = true
        }
    }

    Frame(services, selected, onSelect = { tab -> if (tab != AppTab.SESSION || setupComplete) chosen.value = tab }) { modifier ->
        if (takeOver && setupComplete) {
            OwnerTakeOverScreen(services, onDone = { takeOver = false }, modifier = modifier)
        } else if (ownerFirst) {
            WarrantyOwnerScreen(services, onDone = { ownerFirst = false }, modifier = modifier, first = true)
        } else when (selected) {
            AppTab.SESSION -> SessionTab(services, modifier)
            AppTab.HISTORY -> HistoryScreen(services.sessionHistoryStore, modifier, services.edfDownload, services.platform.rememberFileTransfer())
            AppTab.CONSUMABLES -> ConsumablesScreen(services, modifier)
            AppTab.PRIVACY -> ConsentDashboardScreen(services, modifier)
            AppTab.SETTINGS -> SettingsScreen(
                services,
                modifier,
                setupRequired = !setupComplete,
                onOwnerBusy = { ownerBusy = it },
                onSetupFinished = {
                    setupComplete = flow.isFirstSetupComplete
                },
            )
        }
    }
}

/**
 * What a page past onboarding stands in: the destinations, the messages, and the panic control over every screen, always in the same place
 * (`SWR-SS-09`). With no [onSelect] there is no other page to go to until this one is finished with: the destinations show and do nothing,
 * and the page ends above the control, which could otherwise lie over the one button that leads on.
 */
@Composable
private fun Frame(services: AppServices, selected: AppTab, onSelect: ((AppTab) -> Unit)?, content: @Composable (Modifier) -> Unit) {
    val snackbar = remember { SnackbarHostState() }
    val room = if (onSelect == null) roomForPanicControl(services) else 0.dp
    // A wide window (a tablet, a desktop window) puts the destinations in a rail at the side and keeps the content to a readable width;
    // a narrow one (a phone) keeps the bottom bar and the full width. The screens are the same either way.
    BoxWithConstraints(Modifier.fillMaxSize()) {
        val wide = maxWidth >= WIDE_LAYOUT_MIN_WIDTH
        Scaffold(
            snackbarHost = { SnackbarHost(snackbar) },
            bottomBar = { if (!wide) BottomBar(selected, onSelect) },
        ) { padding ->
            // The panic control is laid over the content (not beside it), so it takes no width from the screens. The padding is
            // consumed, so the rail and the screens inside do not keep out of the same insets a second time.
            Box(Modifier.padding(padding).consumeWindowInsets(padding).fillMaxSize()) {
            Row(Modifier.fillMaxSize()) {
                if (wide) {
                    NavigationRail {
                        AppTab.entries.forEach { tab ->
                            NavigationRailItem(
                                selected = selected == tab,
                                onClick = { onSelect?.invoke(tab) },
                                enabled = onSelect != null,
                                icon = { Icon(tab.icon, contentDescription = null) },
                                label = { Text(stringResource(tab.label)) },
                            )
                        }
                    }
                }
                // The screens keep clear of the keyboard where it reaches above the bottom bar, or above the bottom of the safe area in
                // the wide layout (the Scaffold's padding is consumed above, so only the rest is added). The bar and the panic control
                // stay where they are, under the keyboard while it is up: the control's place is fixed (SWR-SS-09).
                Column(
                    Modifier.fillMaxHeight().weight(1f).windowInsetsPadding(keyboardInsets(services.platform)).padding(bottom = room),
                    horizontalAlignment = Alignment.CenterHorizontally,
                ) {
                    CompositionLocalProvider(LocalSnackbarHost provides snackbar) {
                        content(Modifier.fillMaxWidth().widthIn(max = CONTENT_MAX_WIDTH))
                    }
                }
            }
            // SWR-SS-09: the panic control, over every screen, in the lower left corner.
            PanicControlLayer(services)
            }
        }
    }
}

/** The destinations along the foot of a narrow window. With no [onSelect] they show and do nothing. */
@Composable
private fun BottomBar(selected: AppTab, onSelect: ((AppTab) -> Unit)?) {
    NavigationBar {
        AppTab.entries.forEach { tab ->
            NavigationBarItem(
                selected = selected == tab,
                onClick = { onSelect?.invoke(tab) },
                enabled = onSelect != null,
                icon = { Icon(tab.icon, contentDescription = null) },
                label = { Text(stringResource(tab.label)) },
            )
        }
    }
}

/**
 * The part of the window that no system bar, camera cutout or vertical system bar covers (on iOS, the safe area). Not the keyboard, which
 * is [keyboardInsets]: whether the screens keep clear of it depends on the host.
 */
@Composable
internal fun safeAreaInsets(): WindowInsets = WindowInsets.systemBars.union(WindowInsets.displayCutout)

/**
 * The on-screen keyboard, where the screens keep clear of it themselves. An edge-to-edge Android window (Android 15 and later) is not
 * resized for the keyboard and, with `adjustResize` in the manifest, does not pan either: it reports the keyboard as an inset, and the
 * screens make room for it, so a field low on a screen, the error text under it and what follows can be scrolled into view above the
 * keyboard. An older Android window, which the host does not make edge to edge, is resized by the system instead and reports no keyboard
 * inset, so nothing is added twice. Nothing on iOS, where Compose already moves the focused field above the keyboard and making room as
 * well would move the screens twice ([PlatformServices.movesFocusedFieldAboveKeyboard]). A computer and a browser report no keyboard.
 */
@Composable
internal fun keyboardInsets(platform: PlatformServices): WindowInsets =
    if (platform.movesFocusedFieldAboveKeyboard) NO_INSETS else WindowInsets.ime

/**
 * What a screen with no bottom bar keeps clear of at the bottom: [foot], the safe area unless there is more, or [keyboardInsets], whichever
 * reaches higher.
 */
@Composable
internal fun bottomInsets(platform: PlatformServices, foot: WindowInsets = safeAreaInsets()): WindowInsets =
    foot.union(keyboardInsets(platform)).only(WindowInsetsSides.Bottom)

private val NO_INSETS = WindowInsets(0, 0, 0, 0)

/** From this width the destinations move to a side rail (the Material guidance for a medium window). */
private val WIDE_LAYOUT_MIN_WIDTH = 600.dp

/** The widest a screen's content is drawn; wider windows leave the rest empty rather than stretch lines of text across them. */
private val CONTENT_MAX_WIDTH = 840.dp
