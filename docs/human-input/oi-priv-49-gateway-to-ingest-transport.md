# Principal ruling: OI-PRIV-49, how the fleet gateway reaches the ingest

**Status:** ANSWERED 2026-11-26 by [the principal](../GLOSSARY.md#the-principal), in the Claude Code session: **option A, mutual [TLS](../GLOSSARY.md#tls)** (with the client certificate, as the option names it). Built and recorded in `NP-INFRA-001` §3.3b and `REQ-SHDR-07` (j); logged in `docs/status/completed-decisions.md` (`OI-PRIV-49`). No rationale beyond the option's description was given. Originally: DRAFT, asked in the session of 2026-11-26. Not a [controlled document](../GLOSSARY.md#controlled-document); see `docs/human-input/README.md`.

**GitHub issue:** [#1097](https://github.com/stevehickman/NeuroPulse/issues/1097)

**From:** [NeurOne](../GLOSSARY.md#neurone) Software (`OI-PRIV-49` in `docs/status/pending-decisions.md`; privacy review of `infra/`, Finding I5)

**To:** The principal (no other addressee named)

**Response needed:** one option (A, B, C or D below), the date, and for C the boundary you accept.

**Why this is a human decision and not a code one:** each option either adds cryptographic dependencies and a certificate authority to run (`CLAUDE.md` §22, `NP-SOUP-RUST-001`), constrains where the gateway and the ingest may be deployed, or accepts a privacy exposure on behalf of the [warranty owner](../GLOSSARY.md#warranty-owner). `OI-ANALYTICS-02` (4) accepted the same exposure for the analytics stack; nothing has accepted or refused it for the fleet.

## 1. The question

The [Oblivious HTTP](../GLOSSARY.md#ohttp) gateway opens each sealed upload and passes `POST /v1/shdr`, the permanent device token (`X-NP-Device-Token`) and the [SHDR](../GLOSSARY.md#shdr) record to the ingest service. Today it does this in plain [HTTP](../GLOSSARY.md#http) over [TCP](../GLOSSARY.md#tcp) to `INGEST_ADDR` (`infra/fleet/gateway/src/lib.rs`, `forward()`). **How should that hop be protected?**

## 2. What is known

- **What crosses the hop.** Every record with its token, in the clear, one TCP connection per upload. Oblivious HTTP exists so that no single party holds the phone's address and the record together (`NP-INFRA-001` §3.3b). This hop does not carry the address (the ingest sees the gateway), so a reader of it learns **every record and the token it belongs to**, not where it came from. That is the whole [fleet database](../GLOSSARY.md#fleet-database), gathered as it is written, and the token is permanent.
- **What also crosses it, the other way.** Nothing authenticates the gateway to the ingest. Anyone who can reach `INGEST_ADDR` can post records under any token they know or guess, which `NP-INFRA-001` §3.4 item 4 ("reject unknown tokens to prevent blind data injection") only partly covers: a known token is enough.
- **The phone-facing ingest edge is already TLS.** `fleet.neurone.internal` is served by Caddy with a certificate from an internal CA (`NP-INFRA-001` §3.5, `infra/fleet/Caddyfile`). So a private CA is already part of the plan; the gateway hop is the one place inside the fleet path that has none.
- **The deployment does not exist yet.** Who runs the gateway, on which host, and whether the ingest shares it, is open (`OI-FLEET-01` (a), (e)). The ingest service itself is not in the repository.
- **The gateway** is a small synchronous [Rust](../GLOSSARY.md#rust) program on `std::net`, no async runtime, one dependency besides the shared core (`serde_json`).

## 3. What is assumed, and not checked

- That the ingest can terminate TLS. If `INGEST_ADDR` points at the Caddy edge, Caddy does TLS and client-certificate checks natively; if it points at the ingest application directly, that application (not in the repository) must, or a TLS terminator sits in front of it on its own host.
- That the gateway and the ingest are run by the same party (NeurOne). §3.3b requires only the relay to be another party.
- The crate list in option A was produced with `cargo` on 2026-11-26 in a scratch crate (rustls 0.23.46 with the `ring` provider, `std`, `tls12` features). It has not been built into the gateway or scanned with `cargo audit`.

## 4. The options

| | Option | Protects against | Does not protect against | Cost |
|---|---|---|---|---|
| **A** | **Mutual TLS from the gateway to the ingest.** The gateway connects with `rustls` (pure Rust TLS; `ring` as its cryptographic provider), trusts only NeurOne's internal CA (no public roots), checks the ingest's name, and presents its own client certificate; the ingest accepts `/v1/shdr` only from a client certificate the CA issued to a gateway. | Anyone reading or writing the network between the two hosts: a neighbour on the segment, a mirrored port, a cloud provider's network layer, a misrouted or later-widened network. Records posted by anything that is not a gateway (blind injection with a known token). Works whatever the topology. | A compromise of either host (both read the record by design). A stolen gateway client key until it expires or is revoked. | **Code:** about 60 lines in `forward()` plus three settings (`INGEST_CA_FILE`, `INGEST_SERVER_NAME`, the client certificate and key files) and tests against a local TLS server. **Crates (§22, `NP-SOUP-RUST-001`):** 9 new to the gateway's lock file: `rustls` 0.23.46 (Apache-2.0 OR ISC OR MIT), `ring` 0.17.14 (Apache-2.0 AND ISC), `rustls-webpki` 0.103.17 (ISC), `rustls-pki-types` 1.16.0 (MIT OR Apache-2.0), `untrusted` 0.9.0 (ISC), `once_cell` 1.21.4 (MIT OR Apache-2.0), and at build time only `cc`, `shlex`, `find-msvc-tools` (MIT OR Apache-2.0). `subtle`, `zeroize`, `getrandom`, `libc`, `cfg-if` are already in the tree. None is copyleft. `ring` compiles C and assembly, so the build needs a C compiler. Each joins `NP-SOUP-RUST-001` with a RustSec scan. (`aws-lc-rs`, rustls's default provider, needs [CMake](../GLOSSARY.md#cmake) and carries OpenSSL-licensed code; `ring` is the smaller choice.) **Operations:** the internal CA issues two certificates (the ingest's server certificate, likely the one §3.5 already plans, and the gateway's client certificate); a lifetime and a renewal procedure, which has no derivation and becomes a `docs/status/unjustified-choices.md` row (`CLAUDE.md` §19); the gateway's private key kept as a secret beside its OHTTP key. A CA-only setup (no client certificate) is cheaper and drops the injection protection; it is not recommended. |
| **B** | **A Unix domain socket**, if the gateway and the ingest (or the TLS terminator in front of it) run on one host. The gateway connects to a socket path (`INGEST_ADDR=unix:/run/np-ingest/sock`); the socket is owned by the ingest's user, and only the gateway's group may connect. | Everything A protects against on the network, by having no network: the record never leaves the host. Injection by anything on the host outside the permitted group (filesystem permissions). | A compromise of the host, or of root on it. Any process in the permitted group. | **Code:** small; `std::os::unix::net::UnixStream`, no new crate, no CA, nothing to renew. **Constraint:** the two must share a host (or a pod with a shared volume) for as long as this holds; moving the ingest to another host later needs A, or a new ruling. Not available on Windows hosts (none is planned). |
| **C** | **Accept plain HTTP inside a stated boundary**, as `OI-ANALYTICS-02` (4) did for analytics, and write the boundary into `NP-INFRA-001` §3.3b: for example, "a network segment whose only members are the gateway and the ingest, with no other host, no port mirroring and no route to it from outside". | Nothing in itself; it relies on the boundary holding. | Everything A lists, the moment the boundary is wrong, widened later, or shared with a provider's tooling. Nothing checks the boundary (it is a deployment fact, like the relay's operator). | **Code:** none. **Docs:** the boundary in §3.3b and a statement of what it does not protect. The token is permanent, so a single lapse exposes every token seen during it for good. |
| **D** | **Encrypt the network instead of the hop** (WireGuard or IPsec between the two hosts), and keep the gateway's plain HTTP inside the tunnel. | The network between the hosts, as A, without changing the gateway. | The same as A, plus anything on either host that can reach the tunnel's interface. Injection protection only as far as the tunnel's peers are the two hosts. | **Code:** none; **operations:** tunnel keys per host, outside the repository, so nothing in CI shows it is there. A fact of the deployment, like C, but a checkable one. |

A and B can be combined (a Unix socket when co-located, mutual TLS otherwise, chosen by the form of `INGEST_ADDR`), at the cost of both.

## 5. The session's view, for what it is worth and not a ruling

**A, mutual TLS.** It holds whatever topology `OI-FLEET-01` (a) and (e) end up with, it closes the injection hole as well as the reading one, it is checked by the gateway's own tests rather than by a deployment fact, and it reuses the internal CA the fleet edge already needs. Its price is nine crates (none copyleft, three build-time only) and one more certificate to renew. **B is the better answer if you already know the two will share a host**: no crate, no certificate, and the strongest of the four, but it fixes the topology. C repeats the analytics acceptance for data that is the whole fleet database under permanent tokens, which is the weakest place to accept it.

## 6. What to send back

- The option (A, B, C, D, or A with B).
- For A: whether the client certificate (mutual TLS) is wanted, or server-only TLS.
- For C: the boundary you accept, in words that can go into `NP-INFRA-001` §3.3b.
- A short rationale (`CLAUDE.md` §18), and what would reopen it.
