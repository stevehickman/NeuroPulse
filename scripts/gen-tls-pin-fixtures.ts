#!/usr/bin/env bun
/**
 * gen-tls-pin-fixtures.ts — throwaway certificates, and the SPKI SHA-256 pin of each, that every platform's fleet pinning
 * test reads (REQ-SHDR-04).
 *
 *   bun scripts/gen-tls-pin-fixtures.ts     # rewrites app/NeurOneShared/TestData/tls-pin-cases.json
 *
 * The same certificates go to Android, the desktop and iOS, so the three implementations of the pin are held to one answer:
 * a pin is `sha256/` + base64(SHA-256(the certificate's SubjectPublicKeyInfo, DER)). The expected pins are computed here by
 * node:crypto, which shares no code with any app, so a platform that hashes the wrong bytes disagrees with this file.
 *
 * What it writes:
 *   · ca        a P-256 CA, the trust anchor a test that evaluates a chain is given
 *   · leaves    one TLS server certificate per key type, issued by `ca` for `host`: ECDSA P-256 and P-384, RSA 2048 and 4096
 *               (the four the iOS pinning recognises), and ECDSA P-521 (one it does not)
 *   · stranger  a self-signed server certificate for the same host, chaining to nothing the tests trust
 *   · verifyAt  a time inside every certificate's validity, so a trust evaluation that takes a date stays valid for good
 *
 * Every certificate is new on each run and no private key is kept: the tests that need a live handshake (the JVM checks in
 * common/cloudstore) issue their own at run time. The leaves are valid for 398 days, under the 825-day ceiling Apple's TLS
 * policy puts on a server certificate, so iOS evaluates them as it would a real one.
 *
 * Needs `openssl` (3.0 or later) on the PATH. Nothing here is, or was ever, a fleet certificate.
 */
import { execFileSync } from 'node:child_process';
import { createHash, randomBytes, X509Certificate } from 'node:crypto';
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, resolve } from 'node:path';

/** Refuses any argument this script does not take (exit 2): an ignored flag is a silent wrong run (`--chek` would
 *  regenerate the outputs where a check was meant). A `valued` flag takes the next argument as its value; a `prefixed` one is `--name=<dir>`. */
function refuseUnknownArgs(flags: readonly string[], valued: readonly string[] = [], prefixed: readonly string[] = []): void {
  const args = process.argv.slice(2);
  for (let i = 0; i < args.length; i++) {
    const a = args[i]!;
    if (valued.includes(a)) { i++; continue; }
    if (flags.includes(a) || prefixed.some((p) => a.startsWith(p))) continue;
    const takes = [...flags, ...valued.map((v) => `${v} <value>`), ...prefixed.map((p) => `${p}<dir>`)];
    console.error(`unknown argument ${a}; this script takes ${takes.length ? takes.join(", ") : "no arguments"}`);
    process.exit(2);
  }
}
refuseUnknownArgs([]);

const ROOT = resolve(import.meta.dir, '..');
const OUT = join(ROOT, 'app/NeurOneShared/TestData/tls-pin-cases.json');
const HOST = 'relay.pinning.test';

const EC = (curve: string) => ['-algorithm', 'EC', '-pkeyopt', `ec_paramgen_curve:${curve}`];
const RSA = (bits: number) => ['-algorithm', 'RSA', '-pkeyopt', `rsa_keygen_bits:${bits}`];

const LEAVES: { keyType: string; genpkey: string[]; keyUsage: string }[] = [
  { keyType: 'ec-p256', genpkey: EC('P-256'), keyUsage: 'digitalSignature' },
  { keyType: 'ec-p384', genpkey: EC('P-384'), keyUsage: 'digitalSignature' },
  { keyType: 'rsa-2048', genpkey: RSA(2048), keyUsage: 'digitalSignature,keyEncipherment' },
  { keyType: 'rsa-4096', genpkey: RSA(4096), keyUsage: 'digitalSignature,keyEncipherment' },
  { keyType: 'ec-p521', genpkey: EC('P-521'), keyUsage: 'digitalSignature' },
];

const CA_EXT = 'basicConstraints=critical,CA:TRUE\nkeyUsage=critical,keyCertSign,cRLSign\n';
const serverExt = (keyUsage: string) =>
  `basicConstraints=critical,CA:FALSE\nkeyUsage=critical,${keyUsage}\nextendedKeyUsage=serverAuth\nsubjectAltName=DNS:${HOST}\n`;

/** The pin of a certificate: sha256/ + base64(SHA-256(SubjectPublicKeyInfo DER)), by node:crypto alone. */
function pinOf(pem: string): string {
  const spki = new X509Certificate(pem).publicKey.export({ type: 'spki', format: 'der' });
  return 'sha256/' + createHash('sha256').update(spki).digest('base64');
}

const work = mkdtempSync(join(tmpdir(), 'np-tls-pin-'));
const at = (f: string) => join(work, f);
const openssl = (args: string[]) => execFileSync('openssl', args, { stdio: ['ignore', 'ignore', 'pipe'] });

/**
 * A new key and a certificate for it, signed by [signer] (or by itself), with exactly the extensions in [ext]. Every
 * certificate goes through `x509 -req`, so no openssl.cnf default adds an extension the test did not ask for.
 */
function issue(name: string, genpkey: string[], subject: string, ext: string, days: number, signer?: string): string {
  writeFileSync(at(`${name}.ext`), ext);
  openssl(['genpkey', ...genpkey, '-out', at(`${name}.key`)]);
  openssl(['req', '-new', '-key', at(`${name}.key`), '-subj', subject, '-out', at(`${name}.csr`)]);
  const signing = signer ? ['-CA', at(`${signer}.pem`), '-CAkey', at(`${signer}.key`)] : ['-key', at(`${name}.key`)];
  openssl(['x509', '-req', '-in', at(`${name}.csr`), ...signing, '-set_serial', '0x' + randomBytes(8).toString('hex'),
    '-days', String(days), '-sha256', '-extfile', at(`${name}.ext`), '-out', at(`${name}.pem`)]);
  return readFileSync(at(`${name}.pem`), 'utf8');
}

try {
  const caPem = issue('ca', EC('P-256'), '/CN=NeurOne pinning test CA (throwaway)', CA_EXT, 7300);
  const leaves = LEAVES.map(({ keyType, genpkey, keyUsage }) => {
    const pem = issue(keyType, genpkey, `/CN=${HOST}`, serverExt(keyUsage), 398, 'ca');
    return { keyType, pem, pin: pinOf(pem) };
  });
  const strangerPem = issue('stranger', EC('P-256'), `/CN=${HOST}`, serverExt('digitalSignature'), 398);

  // A moment inside every validity window: 30 days after the latest notBefore, which is well before the earliest notAfter.
  const all = [caPem, strangerPem, ...leaves.map((l) => l.pem)].map((p) => new X509Certificate(p));
  const latestStart = Math.max(...all.map((c) => Date.parse(c.validFrom)));
  const earliestEnd = Math.min(...all.map((c) => Date.parse(c.validTo)));
  const verifyAt = new Date(latestStart + 30 * 24 * 3600 * 1000);
  if (verifyAt.getTime() >= earliestEnd) throw new Error('no moment lies inside every certificate\'s validity');
  // Every leaf names the CA as its issuer, and the stranger names itself (the chain each test builds depends on it).
  for (const leaf of all.slice(2)) if (!leaf.checkIssued(all[0])) throw new Error(`${leaf.subject} is not issued by the CA`);
  // (checkIssued would refuse it: an end-entity certificate's key usage does not include signing certificates.)
  if (all[1].issuer !== all[1].subject || !all[1].verify(all[1].publicKey)) throw new Error('the stranger is not self-signed');

  const fixture = {
    _comment: 'GENERATED by scripts/gen-tls-pin-fixtures.ts. Throwaway certificates for the REQ-SHDR-04 pinning tests on every '
      + 'platform; none was ever the fleet\'s and no private key was kept. A pin is sha256/ + base64(SHA-256(SPKI DER)), computed '
      + 'by node:crypto. Regenerate rather than edit.',
    host: HOST,
    verifyAt: verifyAt.toISOString().replace(/\.\d{3}Z$/, 'Z'),
    ca: { pem: caPem, pin: pinOf(caPem) },
    leaves,
    stranger: { pem: strangerPem, pin: pinOf(strangerPem) },
  };
  writeFileSync(OUT, JSON.stringify(fixture, null, 2) + '\n');
  console.log(`wrote ${OUT.slice(ROOT.length + 1)}: ${leaves.length} leaves, verifyAt ${fixture.verifyAt}`);
} finally {
  rmSync(work, { recursive: true, force: true });
}
