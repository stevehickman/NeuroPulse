//! tES pad sites: the hardware profile's `TES_SITES`, and what a `tdcs` block's electrode pairs say about them
//! (NP-NPPS-REF-001 `REQ-NPPS-65` to `REQ-NPPS-68`; NP-FW-HUB-001 `REQ-FWHUB-133`).
//!
//! A site is one place on the scalp a tES pad can be put, listed in the hardware profile of the target helmet
//! (`hardware/profiles/hw-v<N>.json`, `TES_SITES`). Its wire code is its place in that list, so the hub, which reads the
//! same list from `np_hw_profiles.h`, drives the site the author named. A site may have more than one name (the 10-20
//! system's older T3 is the same position as T7), and a label matches a site's names whatever its case.
//!
//! The compiler and the validator both read the pairs through `check_pairs`, so a label the compiler refuses is one the
//! validator reports, with the same reason. Nothing here maps one site to another: a label that is not a site is refused
//! by name, never replaced (`REQ-NPPS-65`).

use crate::constants::hardware_profile::HardwareProfile;
use serde_json::Value;

/// The wire code of the site `label` names in `profile`: its place in `TES_SITES`. `None` when no site has that name.
pub fn site_code(profile: &HardwareProfile, label: &str) -> Option<u8> {
    let want = label.trim();
    if want.is_empty() {
        return None;
    }
    profile
        .TES_SITES
        .iter()
        .position(|names| names.iter().any(|n| n.eq_ignore_ascii_case(want)))
        .and_then(|i| u8::try_from(i).ok())
}

/// The name the record uses for the site with wire code `code`: the first of its names. `None` past the end of the list.
pub fn site_name(profile: &HardwareProfile, code: u8) -> Option<&'static str> {
    profile.TES_SITES.get(code as usize).and_then(|names| names.first().copied())
}

/// How many anode-cathode pairs the target helmet drives at once: the profile's `TDCS_DRIVEN_PAIRS` (`REQ-NPPS-68`).
pub fn driven_pairs(profile: &HardwareProfile) -> usize {
    profile.TDCS_DRIVEN_PAIRS as usize
}

/// One reason a `tdcs` block's `electrodePairs` cannot be compiled as written.
#[derive(Debug, Clone, PartialEq)]
pub enum PairProblem {
    /// `electrodePairs` is missing, or is not a list of pairs.
    NotAList,
    /// The list holds no pair: a tDCS block with no anode and no cathode drives nothing (`REQ-NPPS-68`).
    NoPair,
    /// More pairs than the helmet drives (`REQ-NPPS-68`). Nothing in the hardware documents says how a second pair
    /// would be delivered, so a block naming one is refused rather than given one pair's montage (`OI-NPPS-TES-01`).
    MoreThanDriven { count: usize, driven: usize },
    /// The pair at `index` (from 0) is not a list of exactly two labels, an anode then a cathode.
    Shape { index: usize },
    /// A label of the pair at `index` is not one of the profile's sites (`REQ-NPPS-65`).
    UnknownSite { index: usize, label: String },
    /// The pair at `index` names one site twice (directly, or by two names of one site): no current path (`REQ-NPPS-66`).
    SameSite { index: usize, anode: String, cathode: String },
}

/// The anode and cathode of each pair, as site codes, in the order the author wrote them: the first label of a pair is
/// the anode (`REQ-NPPS-67`).
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub struct SitePair {
    pub anode: u8,
    pub cathode: u8,
}

/// Read a `tdcs` block's `electrodePairs` against `profile`: every pair that resolves, and every reason the block cannot
/// be compiled as written. The block compiles only when the problems are empty; the compiler refuses on the first and the
/// validator reports them all.
pub fn check_pairs(profile: &HardwareProfile, pairs: &Value) -> (Vec<SitePair>, Vec<PairProblem>) {
    let mut resolved = Vec::new();
    let mut problems = Vec::new();
    let Some(list) = pairs.as_array() else {
        problems.push(PairProblem::NotAList);
        return (resolved, problems);
    };
    if list.is_empty() {
        problems.push(PairProblem::NoPair);
    }
    let driven = driven_pairs(profile);
    if list.len() > driven {
        problems.push(PairProblem::MoreThanDriven { count: list.len(), driven });
    }
    for (index, pair) in list.iter().enumerate() {
        let labels = match pair.as_array() {
            Some(a) if a.len() == 2 && a.iter().all(Value::is_string) => {
                (a[0].as_str().unwrap_or(""), a[1].as_str().unwrap_or(""))
            }
            _ => {
                problems.push(PairProblem::Shape { index });
                continue;
            }
        };
        let codes = (site_code(profile, labels.0), site_code(profile, labels.1));
        for (label, code) in [(labels.0, codes.0), (labels.1, codes.1)] {
            if code.is_none() {
                problems.push(PairProblem::UnknownSite { index, label: label.to_string() });
            }
        }
        if let (Some(anode), Some(cathode)) = codes {
            if anode == cathode {
                problems.push(PairProblem::SameSite { index, anode: labels.0.to_string(), cathode: labels.1.to_string() });
            } else {
                resolved.push(SitePair { anode, cathode });
            }
        }
    }
    (resolved, problems)
}

/// The site names of `profile`, the first name of each, joined for a message: "Fp1, Fp2, F7, …".
pub fn site_names(profile: &HardwareProfile) -> String {
    profile.TES_SITES.iter().filter_map(|names| names.first().copied()).collect::<Vec<_>>().join(", ")
}

/// A compiler diagnostic for one problem (hub-compiler diagnostics are English and not translated, localization.md
/// §17.3). `version` is the hardware version the profile is for.
pub fn describe(problem: &PairProblem, profile: &HardwareProfile, version: u8) -> String {
    match problem {
        PairProblem::NotAList => "tDCS: electrodePairs must be a list of pairs, each an anode site then a cathode site (e.g. electrode_pairs: [[\"F3\", \"Fp2\"]]). The protocol is refused.".into(),
        PairProblem::NoPair => "tDCS: electrodePairs names no pair, so there is no anode and no cathode to drive. The protocol is refused.".into(),
        PairProblem::MoreThanDriven { count, driven } => format!(
            "tDCS: electrodePairs names {count} pairs and hardware version {version} drives {driven} at a time (TDCS_DRIVEN_PAIRS). How a further pair would be delivered is not specified, so the protocol is refused, not run with one of its pairs."
        ),
        PairProblem::Shape { index } => format!(
            "tDCS: electrode pair {} is not two site names, an anode then a cathode (e.g. [\"F3\", \"Fp2\"]). The protocol is refused.",
            index + 1
        ),
        PairProblem::UnknownSite { index, label } => format!(
            "tDCS: electrode pair {}: '{label}' is not a tES site of hardware version {version}. The sites are {}. The protocol is refused, not placed at another site.",
            index + 1,
            site_names(profile)
        ),
        PairProblem::SameSite { index, anode, cathode } => format!(
            "tDCS: electrode pair {} puts the anode ('{anode}') and the cathode ('{cathode}') at one site, which is no current path. The protocol is refused.",
            index + 1
        ),
    }
}

