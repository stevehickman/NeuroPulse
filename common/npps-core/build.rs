//! Compile-time constants for the core: `common/npps/constants.json` and the helmet's socket map.
//!
//! The core has no copy of a constant to go stale. A figure the other runtimes also need is written once, in
//! `common/npps/constants.json` (and `hardware/np_socket_map_v1.json` for the socket numbering), and this turns it into
//! Rust constants with the same UPPER_SNAKE_CASE names every runtime uses (`scripts/sync-constants.ts` writes the others).
//! A typo in a constant name is a compile error here, where a runtime lookup by string would have been a panic.

use serde_json::Value;
use std::{collections::BTreeMap, env, fs, path::PathBuf};

fn read(path: &PathBuf) -> Value {
    println!("cargo:rerun-if-changed={}", path.display());
    serde_json::from_str(&fs::read_to_string(path).unwrap_or_else(|e| panic!("{}: {e}", path.display())))
        .unwrap_or_else(|e| panic!("{}: {e}", path.display()))
}

/// `hardware/profiles/hw-v<N>.json` → `pub mod hardware_profile`: one `HardwareProfile` per helmet hardware version, and
/// `for_version`. Every profile must define the same constants, so the struct is the set every version has; a profile that
/// leaves one out, adds one, or names a version its file name does not is a build error, not a runtime surprise.
fn hardware_profiles(root: &PathBuf) -> String {
    let dir = root.join("hardware/profiles");
    println!("cargo:rerun-if-changed={}", dir.display());
    let mut files: Vec<PathBuf> = fs::read_dir(&dir)
        .unwrap_or_else(|e| panic!("{}: {e}", dir.display()))
        .map(|e| e.unwrap().path())
        .filter(|p| p.extension().map_or(false, |x| x == "json"))
        .collect();
    files.sort();
    assert!(!files.is_empty(), "hardware/profiles holds no profile");

    let mut names: Option<Vec<String>> = None;
    let mut rows = String::new();
    let mut seen = Vec::new();
    for path in &files {
        let profile = read(path);
        let v = profile["hardwareVersion"].as_u64().unwrap_or_else(|| panic!("{}: no hardwareVersion", path.display()));
        assert!((1..=15).contains(&v), "{}: hardwareVersion {v} is not 1 to 15 (SWR-HV-08)", path.display());
        let file = path.file_name().unwrap().to_string_lossy().to_string();
        assert_eq!(file, format!("hw-v{v}.json"), "{}: a profile is named for its version", path.display());
        assert!(!seen.contains(&v), "hardware version {v} has two profiles");
        seen.push(v);
        let constants = profile["constants"].as_array().unwrap_or_else(|| panic!("{}: no constants", path.display()));
        let these: Vec<String> = constants.iter().map(|c| c["name"].as_str().expect("a profile constant has a name").to_string()).collect();
        match &names {
            None => names = Some(these.clone()),
            Some(first) => assert_eq!(first, &these, "{}: every profile defines the same constants, in the same order", path.display()),
        }
        rows.push_str(&format!("        HardwareProfile {{\n            hardware_version: {v},\n"));
        for c in constants {
            let value = c["value"].as_f64().unwrap_or_else(|| panic!("{}: {} is not a number", path.display(), c["name"]));
            assert!(value.is_finite() && value > 0.0, "{}: {} must be a positive number", path.display(), c["name"]);
            rows.push_str(&format!("            {}: {:?},\n", c["name"].as_str().unwrap(), value));
        }
        rows.push_str("        },\n");
    }

    let first = read(&files[0]);
    let mut fields = String::new();
    for c in first["constants"].as_array().unwrap() {
        if let Some(note) = c["note"].as_str() {
            fields.push_str(&format!("    /// {note}\n"));
        }
        fields.push_str(&format!("    pub {}: f64,\n", c["name"].as_str().unwrap()));
    }
    format!(
        "/// The hardware design constants of each helmet hardware version, from hardware/profiles/hw-v<N>.json. A protocol\n\
         /// never states one: the compiler and the validator look the profile up by the target helmet's hardware version.\n\
         pub mod hardware_profile {{\n\
         #[allow(non_snake_case)]\n\
         #[derive(Debug, Clone, PartialEq)]\n\
         pub struct HardwareProfile {{\n    /// The version the helmet reports and the descriptor header carries (SWR-HV-08), 1 to 15.\n    pub hardware_version: u8,\n{fields}}}\n\n\
         pub const PROFILES: &[HardwareProfile] = &[\n{rows}];\n\n\
         /// The profile of one hardware version, or `None` when no profile defines it.\n\
         pub fn for_version(v: u8) -> Option<&'static HardwareProfile> {{\n    PROFILES.iter().find(|p| p.hardware_version == v)\n}}\n}}\n\n"
    )
}

/// Each profile constant's value in every profile, by name: what a `fromProfile` entry of constants.json is checked against.
fn profile_values(root: &PathBuf) -> BTreeMap<String, Vec<f64>> {
    let dir = root.join("hardware/profiles");
    let mut files: Vec<PathBuf> = fs::read_dir(&dir).unwrap().map(|e| e.unwrap().path()).filter(|p| p.extension().map_or(false, |x| x == "json")).collect();
    files.sort();
    let mut out: BTreeMap<String, Vec<f64>> = BTreeMap::new();
    for path in &files {
        for c in read(path)["constants"].as_array().unwrap() {
            out.entry(c["name"].as_str().unwrap().to_string()).or_default().push(c["value"].as_f64().unwrap());
        }
    }
    out
}

fn main() {
    let manifest = PathBuf::from(env::var("CARGO_MANIFEST_DIR").unwrap());
    let root = manifest.join("../..");
    let mut out = String::from("// Generated by build.rs from common/npps/constants.json and hardware/np_socket_map_v1.json.\n\n");

    let constants = read(&root.join("common/npps/constants.json"));
    // A hardware design constant lives in the profile only. constants.json may name one with "fromProfile": true (and no
    // value) for the targets that cannot ask which version they are for; scripts/sync-constants.ts fills those in while
    // every profile agrees, and so that a disagreement fails here as it fails there, it is checked here too. The core
    // itself never reads such a constant as one value: it has the version, so it reads the profile (OI-HWPROF-01 (3)).
    let by_profile = profile_values(&root);
    for group in constants["groups"].as_array().expect("constants.json has groups") {
        for c in group["constants"].as_array().unwrap() {
            let name = c["name"].as_str().unwrap();
            if c["fromProfile"] == true {
                assert!(c.get("value").is_none(), "constants.json {name}: a fromProfile entry states no value; the profiles do");
                let values = by_profile.get(name).unwrap_or_else(|| panic!("constants.json {name}: fromProfile, but no hardware profile defines it"));
                assert!(values.windows(2).all(|w| w[0] == w[1]), "{name} differs between hardware versions ({values:?}), but constants.json gives it one value");
            } else {
                assert!(!by_profile.contains_key(name), "{name} is both a profile constant and a value in constants.json: a hardware design constant lives in the profile only");
            }
        }
    }
    for group in constants["groups"].as_array().expect("constants.json has groups") {
        if !group["targets"].as_array().map_or(false, |t| t.iter().any(|x| x == "rust")) {
            continue;
        }
        let module = group["rust"].as_str().expect("a rust group names its module");
        out.push_str(&format!("pub mod {module} {{\n"));
        for c in group["constants"].as_array().unwrap() {
            let name = c["name"].as_str().unwrap();
            if c["fromProfile"] == true {
                continue; // read per version: crate::constants::hardware_profile
            }
            if let Some(note) = c["note"].as_str() {
                out.push_str(&format!("    /// {note}\n"));
            }
            let int_type = group["intTypes"]["rust"].as_str().unwrap_or("i64");
            if c["int"] == true && int_type != "f64" {
                out.push_str(&format!("    pub const {name}: {int_type} = {};\n", c["value"].as_i64().unwrap()));
            } else {
                // `{:?}` keeps the decimal point, so `1` is written `1.0` and stays an f64 literal.
                out.push_str(&format!("    pub const {name}: f64 = {:?};\n", c["value"].as_f64().unwrap()));
            }
        }
        out.push_str("}\n\n");
    }

    out.push_str(&hardware_profiles(&root));

    // The helmet's socket numbering: `scripts/sync-socket-map.ts` writes it, and the parser's "is this a socket" check reads it.
    let map = read(&root.join("hardware/np_socket_map_v1.json"));
    out.push_str("/// The helmet's socket ids, from hardware/np_socket_map_v1.json.\npub mod socket_lattice {\n");
    for (name, key) in [("NP_SOCKET_COUNT", "socketCount"), ("NP_SOCKET_NUMBERING_BASE", "numberingBase"), ("NP_SOCKET_ID_MIN", "socketIdMin"), ("NP_SOCKET_ID_MAX", "socketIdMax")] {
        out.push_str(&format!("    pub const {name}: i64 = {};\n", map[key].as_i64().unwrap_or_else(|| panic!("np_socket_map_v1.json has no {key}"))));
    }
    out.push_str("}\n");

    fs::write(PathBuf::from(env::var("OUT_DIR").unwrap()).join("constants.rs"), out).unwrap();
}
