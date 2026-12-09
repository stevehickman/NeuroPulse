import SwiftUI

// REQ-SW03-36 (d): when the host covers the whole window. iOS takes the app-switcher snapshot as the app leaves the foreground, and
// shows it to anyone who opens the switcher. Every screen can hold health data (the recovery code, consent, the history, a session), so
// the whole window is covered whenever the scene is not active, not one screen. Inactive counts too (the switcher opening, the system's
// Face ID prompt), because the snapshot may be taken before the scene reaches the background. iOS has no switch that keeps a window out
// of a screenshot; this covers the snapshot only.
//
// The decision is here, apart from the view, so the NeurOneUITests bundle can compile this file alone (without the Kotlin framework)
// and test it on the simulator. Whether the snapshot iOS takes then shows the cover is not something that test can see.
enum AppSwitcherCover {
    /// Whether the window is covered in this scene phase: in every phase but `.active`, including any phase a later iOS adds.
    static func covers(_ phase: ScenePhase) -> Bool {
        phase != .active
    }
}
