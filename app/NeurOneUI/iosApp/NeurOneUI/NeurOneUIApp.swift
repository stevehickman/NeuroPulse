import SwiftUI
import NeurOneShared

// The iOS host of the shared app: a SwiftUI shell around one Kotlin view controller. All screens and
// all flow logic are in app/NeurOneUI/shared; this file only hosts them.
@main
struct NeurOneUIApp: App {
    // iOS refuses a background-task handler registered after launch finishes, so it is registered here, before any scene.
    init() {
        IosBackgroundBackupKt.registerBackgroundBackup()
    }

    // The scene's phase, for the app-switcher cover below.
    @Environment(\.scenePhase) private var scenePhase

    var body: some Scene {
        WindowGroup {
            ZStack {
                // Every edge, on purpose: the Compose layer draws its background under the bars and keeps its own content out of the
                // safe area (NeurOneApp.kt, safeAreaInsets), so the layout, including a vertical bar on iPhone Duo, is in the shared code.
                ComposeHost().ignoresSafeArea()
                // REQ-SW03-36 (d): an opaque cover over the whole window whenever the scene is not active, so the app-switcher
                // snapshot shows no screen (AppSwitcherCover.swift says when, and why). Opaque rather than a blur: a blur leaves large
                // text, such as the recovery code, readable.
                if AppSwitcherCover.covers(scenePhase) {
                    Color(uiColor: .systemBackground).ignoresSafeArea()
                }
            }
        }
    }
}

struct ComposeHost: UIViewControllerRepresentable {
    func makeUIViewController(context: Context) -> UIViewController {
        MainViewControllerKt.MainViewController()
    }

    func updateUIViewController(_ uiViewController: UIViewController, context: Context) {}
}
