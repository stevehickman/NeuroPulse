//! The push channel a device subscribes with, the wake the service sends to it, and the seam a push sender fills
//! (`NP-SW-PORTAL-API-001` §6a calls 1 to 3).
//!
//! **No sender is built.** Sending needs the platforms' credentials (an APNs key, an FCM service account), which are a
//! deployment's and out of this service's scope, so the only senders are the ones a test supplies. With none, the
//! service refuses to publish a request rather than keep one it cannot announce (`Portal::publish`).

use neurone_npps_core::ohttp::PAD_TO;
use serde_json::json;

/// The push services a subscription may name. Only the phones' two: desktop and web push are proposed in `OI-PRIV-68`
/// and not ruled, except that web is eligible (2026-11-22), and no web channel is built.
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub enum Platform {
    Apns,
    Fcm,
}

impl Platform {
    pub fn name(self) -> &'static str {
        match self {
            Platform::Apns => "apns",
            Platform::Fcm => "fcm",
        }
    }

    pub fn parse(s: &str) -> Option<Platform> {
        match s {
            "apns" => Some(Platform::Apns),
            "fcm" => Some(Platform::Fcm),
            _ => None,
        }
    }
}

/// The longest token a channel may carry: a whole device call's body is at most one padding bucket of the sealed request
/// ([`crate::MAX_CALL_BODY`], the core's [`PAD_TO`]), so no token is longer.
pub const MAX_TOKEN: usize = PAD_TO;

/// A push channel: the platform and the token its push service issued. It is the device's own address at that service and
/// names no person (§6a call 1). The ordering is by platform and then token, so a set of channels is held in an order that
/// says nothing about when each arrived.
#[derive(Clone, Debug, PartialEq, Eq, PartialOrd, Ord, Hash)]
pub struct Channel {
    platform: Platform,
    token: String,
}

impl Channel {
    /// A channel, or `None` when the token is empty, longer than [`MAX_TOKEN`] or holds anything but printable ASCII (no
    /// space): the form both services' tokens take.
    pub fn new(platform: Platform, token: &str) -> Option<Channel> {
        let ok = !token.is_empty() && token.len() <= MAX_TOKEN && token.bytes().all(|b| b.is_ascii_graphic());
        ok.then(|| Channel { platform, token: token.to_string() })
    }

    pub fn platform(&self) -> Platform {
        self.platform
    }

    pub fn token(&self) -> &str {
        &self.token
    }
}

/// What every subscribed channel is sent, the same to all: the latest request and notice sequence numbers and nothing else
/// (§6a call 3; ruled 2026-11-21, `OI-PRIV-68`). No descriptor rides in it, so the push service learns that something was
/// published and not what.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Wake {
    pub request_sequence: u64,
    pub notice_sequence: u64,
}

impl Wake {
    /// The payload a sender carries in the platform's data field: `{"noticeSequence":M,"requestSequence":N}`. The app reads
    /// it with `StudyRequestChannel.Wake.parse` and accepts nothing else.
    pub fn payload(&self) -> String {
        json!({ "requestSequence": self.request_sequence, "noticeSequence": self.notice_sequence }).to_string()
    }
}

/// What a push service said about one send.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Sent {
    Delivered,
    /// The service reports the channel invalid (unregistered, expired): the service drops it (§6a call 2).
    Invalid,
    /// Not sent this time (no answer, a refusal that is not about the channel). The channel is kept; the next wake carries
    /// the latest sequence numbers, so nothing needs resending.
    Failed,
}

/// Sends a wake to one channel. A sender holds the platform's credentials and is the deployment's to supply.
pub trait Push: Send + Sync {
    fn send(&self, channel: &Channel, wake: &Wake) -> Sent;
}
