//! What the desktop central reports when the app is not allowed to use Bluetooth (`REQ-SW03-46` (a), `OI-UI-KMP-03`).

use neurone_btle_jni::central::{authorization_code, open_failure, AdapterCode};

// @verifies REQ-SW03-46#a
#[test]
fn a_refused_permission_opening_the_adapter_is_unauthorized_and_any_other_failure_is_off() {
    // On macOS btleplug refuses to open the adapter when the permission was denied before the app started.
    assert_eq!(open_failure(&btleplug::Error::PermissionDenied), AdapterCode::Unauthorized);
    assert_eq!(open_failure(&btleplug::Error::DeviceNotFound), AdapterCode::Off);
    assert_eq!(open_failure(&btleplug::Error::NotConnected), AdapterCode::Off);
}

// @verifies REQ-SW03-46#a
#[test]
fn a_permission_refused_after_the_adapter_opened_is_unauthorized_and_an_undecided_one_stays_unknown() {
    // CBManagerAuthorization: NotDetermined 0, Restricted 1, Denied 2, AllowedAlways 3.
    assert_eq!(authorization_code(1), AdapterCode::Unauthorized);
    assert_eq!(authorization_code(2), AdapterCode::Unauthorized);
    assert_eq!(authorization_code(0), AdapterCode::Unknown);
    assert_eq!(authorization_code(3), AdapterCode::Unknown);
}
