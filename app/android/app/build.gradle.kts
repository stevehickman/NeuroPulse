// :app — Android application shell. Compose UI, BLE, Keystore-backed storage.
// Requires the Android SDK; the privacy-critical logic it wires up lives in
// :core, which builds and tests on any JVM.

plugins {
    id("com.android.application")
    kotlin("android")
    kotlin("plugin.compose")
}

// ── Localized strings (CLAUDE.md §17) ─────────────────────────────────────────
//
// res/values*/strings.xml is generated from locales/*.json, the one committed
// copy of every user-facing string, and is NOT checked in. It lands in the
// module build directory and is added as a res srcDir, so the Android source
// tree never holds a generated file at all — there is nothing to hand-edit and
// nothing to leave stale across a branch switch.
//
// The generator is a Bun script shared with the web and iOS builds; bun must be
// on PATH (the repository is bun-only — see the root .gitignore note on the
// absent npm lockfile). CI installs it via oven-sh/setup-bun.
val repoRoot: java.io.File = rootProject.projectDir.parentFile.parentFile
val generatedLocaleRes: Provider<Directory> = layout.buildDirectory.dir("generated/res/locales")

val syncLocales by tasks.registering(Exec::class) {
    group = "localization"
    description = "Generate res/values*/strings.xml from canonical locales/*.json"

    // Declared so Gradle can skip the task when nothing it reads has changed;
    // without these it re-runs on every build and invalidates resource merging
    // each time.
    inputs.dir(File(repoRoot, "locales")).withPathSensitivity(PathSensitivity.RELATIVE)
    inputs.file(File(repoRoot, "scripts/sync-locales.ts"))
        .withPathSensitivity(PathSensitivity.RELATIVE)
    outputs.dir(generatedLocaleRes)

    workingDir = repoRoot
    commandLine(
        "bun",
        "scripts/sync-locales.ts",
        "--android-res=${generatedLocaleRes.get().asFile.absolutePath}",
    )
}

// ── The shared NPPS core, packaged (OI-NPPS-CORE-01) ──────────────────────────
//
// :core's HubDescriptorCompiler calls the Rust core through JNI (NppsCore), so the APK must carry
// libneurone_npps_jni.so for every ABI it installs on; without it the first descriptor compile
// throws UnsatisfiedLinkError and no protocol uploads. cargo-ndk builds the four ABIs into a
// directory that is added as a jniLibs source. Needs `cargo-ndk`, the four Rust Android targets
// and an NDK (ANDROID_NDK_HOME); android-ci.yml installs all three and checks the APK for the
// library. `-PskipNppsCoreNative` skips it for a build that never runs a compile (a UI-only
// iteration); such an APK cannot upload a protocol.
val nppsCoreJniLibs: Provider<Directory> = layout.buildDirectory.dir("generated/jniLibs/npps")

// The pinning checks (common/cloudstore PinnedTransportChecks, run by OkHttpPinnedTransportTest) read the shared reference
// certificates from disk, so a regenerated file reruns the unit tests rather than leaving them up to date (REQ-SHDR-04).
tasks.withType<Test>().configureEach {
    inputs.file(File(repoRoot, "app/NeurOneShared/TestData/tls-pin-cases.json")).withPathSensitivity(PathSensitivity.RELATIVE)
}

val buildNppsCoreNative by tasks.registering(Exec::class) {
    group = "build"
    description = "Builds libneurone_npps_jni.so for arm64-v8a, armeabi-v7a, x86_64 and x86 with cargo-ndk."
    val common = File(repoRoot, "common")
    workingDir = common
    commandLine(
        "cargo", "ndk",
        "-t", "arm64-v8a", "-t", "armeabi-v7a", "-t", "x86_64", "-t", "x86",
        "-o", nppsCoreJniLibs.get().asFile.absolutePath,
        "build", "--release", "--locked", "-p", "neurone-npps-jni",
    )
    inputs.dir(File(common, "npps-core")).withPathSensitivity(PathSensitivity.RELATIVE)
    inputs.dir(File(common, "npps-channel")).withPathSensitivity(PathSensitivity.RELATIVE)
    inputs.dir(File(common, "npps-jni")).withPathSensitivity(PathSensitivity.RELATIVE)
    inputs.dir(File(common, "npps")).withPathSensitivity(PathSensitivity.RELATIVE) // compiled into the core: the fields, the apps' stored keys
    inputs.file(File(common, "Cargo.lock"))
    outputs.dir(nppsCoreJniLibs)
}

if (!project.hasProperty("skipNppsCoreNative")) {
    // Every task that merges or packages native libraries, for every variant.
    tasks.matching { it.name.matches(Regex("merge.*JniLibFolders")) }
        .configureEach { dependsOn(buildNppsCoreNative) }
}

// ── Release builds refuse the placeholder fleet certificate pins (privacy review Finding 9, REQ-SHDR-04) ──
//
// The pins in FleetConfig (:core) are placeholders until the real fleet certificate exists. They fail closed, so a release built with
// them looks fine and uploads no SHDR record, ever. This stops assembleRelease and bundleRelease instead. Debug builds and the
// unit-test variants are untouched, so CI stays green while the placeholders are in the tree.
val checkReleaseFleetPins by tasks.registering(Exec::class) {
    group = "verification"
    description = "Fails if a fleet certificate pin is a placeholder (scripts/check-release-pins.ts --release)."
    workingDir = repoRoot
    commandLine("bun", "scripts/check-release-pins.ts", "--release")
}
tasks.matching { it.name == "assembleRelease" || it.name == "bundleRelease" }
    .configureEach { dependsOn(checkReleaseFleetPins) }

// The assets of every variant (and the unit-test variants that merge them) need the staged user documents first.
tasks.matching { it.name.startsWith("merge") && it.name.endsWith("Assets") }
    .configureEach { dependsOn(rootProject.tasks.named("stageUserDocs")) }

// preBuild is an ancestor of every variant task, resource merging included, so
// this single edge covers debug, release and the unit-test variants alike.
tasks.named("preBuild") { dependsOn(syncLocales) }

android {
    namespace = "life.neurone.app"
    // compileSdk tracks the newest installed SDK platform on the build machine (36).
    // targetSdk stays at 35 (runtime behavior contract); compileSdk ≥ targetSdk is standard.
    compileSdk = 36

    defaultConfig {
        // Production application ID — not a placeholder (parity with ISC-7 of the retired SwiftUI app).
        applicationId = "life.neurone.app"
        minSdk = 29
        targetSdk = 35
        versionCode = 1
        versionName = "0.1.0"

        // The scheme the system browser returns a cloud sign-in to (SWR-MG-19). Each provider's registered redirect URI must begin
        // with it, so it is set when the clients are registered: -PcloudAuthRedirectScheme=... on the build. Until then the
        // default is a reverse-domain scheme of the application ID, which no provider has been told about.
        manifestPlaceholders["cloudAuthRedirectScheme"] = (findProperty("cloudAuthRedirectScheme") as String?) ?: "life.neurone.app.oauth"

        // The https App Link the system browser can also return a sign-in to (SWR-MG-25). Google does not take a custom scheme on Android (its installed-app
        // page: "Custom URI schemes are no longer supported on Android and Chrome apps"), so its redirect must be an https address of a domain the
        // owner controls, with /.well-known/assetlinks.json on it naming this app. -PcloudAuthRedirectHost=... and -PcloudAuthRedirectPath=... on the build.
        // The default host ends in .invalid, which RFC 6761 reserves so that it never resolves: until a real one is set, nothing can claim the link.
        manifestPlaceholders["cloudAuthRedirectHost"] = (findProperty("cloudAuthRedirectHost") as String?) ?: "oauth.invalid"
        manifestPlaceholders["cloudAuthRedirectPath"] = (findProperty("cloudAuthRedirectPath") as String?) ?: "/oauth2redirect"

        // The analytics host and the vendor's project token, from the build and not from source (REQ-SW03-20). Either empty and
        // analytics is off on this build. Set ANALYTICS_HOST (a bare host name, e.g. analytics.example.org) and
        // POSTHOG_PROJECT_TOKEN in the environment or as Gradle properties; never commit a token.
        fun setting(name: String): String = (providers.gradleProperty(name).orNull ?: providers.environmentVariable(name).orNull ?: "")
            .replace("\\", "").replace("\"", "")
        buildConfigField("String", "ANALYTICS_HOST", "\"${setting("ANALYTICS_HOST")}\"")
        buildConfigField("String", "POSTHOG_PROJECT_TOKEN", "\"${setting("POSTHOG_PROJECT_TOKEN")}\"")
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro",
            )
        }
    }

    sourceSets["main"].res.srcDir(generatedLocaleRes)
    sourceSets["main"].jniLibs.srcDir(nppsCoreJniLibs)
    // Every user document ships in the APK (assets/user-docs/), staged by the root project's stageUserDocs.
    sourceSets["main"].assets.srcDir(rootProject.layout.buildDirectory.dir("generated/user-docs"))

    buildFeatures {
        compose = true
        buildConfig = true
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    kotlinOptions { jvmTarget = "17" }
}

// A registered redirect the manifest does not claim is a sign-in that ends at an error page (SWR-MG-25). Checked here, from the same properties
// :shared reads (cloudAuth.<provider>.redirectUri, or the environment variable), so the mismatch fails the build and not the person's sign-in.
run {
    fun input(property: String, env: String): String? =
        ((findProperty(property) as String?) ?: System.getenv(env))?.trim()?.takeIf { it.isNotEmpty() }
    val scheme = (findProperty("cloudAuthRedirectScheme") as String?) ?: "life.neurone.app.oauth"
    val host = (findProperty("cloudAuthRedirectHost") as String?) ?: "oauth.invalid"
    val path = (findProperty("cloudAuthRedirectPath") as String?) ?: "/oauth2redirect"
    val registered = listOf(
        "Google" to input("cloudAuth.google.redirectUri", "CLOUDAUTH_GOOGLE_REDIRECT_URI"),
        "Microsoft" to input("cloudAuth.microsoft.redirectUri", "CLOUDAUTH_MICROSOFT_REDIRECT_URI"),
        "Dropbox" to input("cloudAuth.dropbox.redirectUri", "CLOUDAUTH_DROPBOX_REDIRECT_URI"),
    )
    for ((provider, uri) in registered) {
        if (uri == null) continue
        val claimed = uri.startsWith("$scheme:") || uri.startsWith("https://$host$path")
        if (!claimed) {
            throw GradleException(
                "The $provider redirect address does not match what the Android manifest claims. It must begin with \"$scheme:\" " +
                    "(cloudAuthRedirectScheme) or with \"https://$host$path\" (cloudAuthRedirectHost and cloudAuthRedirectPath). " +
                    "Google needs the https form on Android. See docs/np_sw_cloudstore_001.md section 4c.13.",
            )
        }
    }
}

dependencies {
    implementation(project(":core"))
    implementation(project(":shared"))
    // Sign-in to the cloud providers (SWR-MG-19): the browser launcher is the only part of it this module touches.
    implementation(project(":cloudauth"))

    // Only what this module's own code imports. The screens are in :shared, which brings Compose; the cryptography is the
    // shared Rust core's (the SHDR token is sealed through it), so no crypto, biometric or Argon2 library is declared here.
    val composeBom = platform("androidx.compose:compose-bom:2024.12.01")
    implementation(composeBom)
    implementation("androidx.compose.ui:ui")
    implementation("androidx.activity:activity-compose:1.9.3")

    // SHDR fleet upload with SPKI certificate pinning.
    implementation("com.squareup.okhttp3:okhttp:4.12.0")

    // The camera that reads a colleague's creator key code (REQ-NPPS-44): CameraX holds the camera and hands over frames; the reading
    // is the Rust core's. Nothing is recorded, saved or sent.
    val cameraX = "1.4.1"
    implementation("androidx.camera:camera-core:$cameraX")
    implementation("androidx.camera:camera-camera2:$cameraX")
    implementation("androidx.camera:camera-lifecycle:$cameraX")
    implementation("androidx.camera:camera-view:$cameraX")

    // The automatic backup's wake-up request to the system (SWR-MG-03): a periodic job the system runs when it chooses.
    implementation("androidx.work:work-runtime-ktx:2.10.0")

    testImplementation(kotlin("test"))
    testImplementation("junit:junit:4.13.2")
    // HttpTransportChecks, shared with the desktop transport (common/cloudstore).
    testImplementation(project(path = ":cloudstore", configuration = "testClasses"))
    testRuntimeOnly("org.jetbrains.kotlinx:kotlinx-coroutines-core:1.9.0")
}
