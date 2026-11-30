import SwiftUI
import XCTest

// The iOS host's app-switcher cover (REQ-SW03-36 (d); NP-PRIV-ANALYSIS-006 F-12). AppSwitcherCover.swift is compiled into this bundle
// directly (project.yml), so the test needs neither the app nor the Kotlin framework. It shows the decision only: that the view then
// draws the cover, and that iOS's snapshot shows it, is not tested here and has not been seen on a device.
final class AppSwitcherCoverTests: XCTestCase {
    // @verifies REQ-SW03-36#d
    func testTheWindowIsCoveredWhenTheSceneIsInactive() {
        XCTAssertTrue(AppSwitcherCover.covers(.inactive), "the switcher opening or a system prompt can take the snapshot while inactive")
    }

    // @verifies REQ-SW03-36#d
    func testTheWindowIsCoveredInTheBackground() {
        XCTAssertTrue(AppSwitcherCover.covers(.background))
    }

    // @verifies REQ-SW03-36#d
    func testTheWindowIsUncoveredOnlyWhileActive() {
        XCTAssertFalse(AppSwitcherCover.covers(.active), "the person sees the app while the scene is active")
    }
}
