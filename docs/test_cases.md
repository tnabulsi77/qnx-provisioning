# mfg_qnx+ Test Cases

| # | Name | Description | Coverage | Key Artifact / Log |
|---|------|-------------|----------|--------------------|
| T1 | Enroll | Fresh device with no cert/key — full enrollment from scratch | MissingKeyAndCert → FullEnroll path | logs/enroll.log · device.crt written |
| T2 | ReEnroll | Valid cert/key present — reenroll forced via `--mode=test` | Valid → ReEnroll test-mode path | logs/reenroll.log |
| T3 | Corrupt Cert | Cert file contains garbage — recovery via full enroll | CorruptCert → FullEnroll | logs/corrupt.log |
| T4 | Missing Key | Key file deleted · cert present | MissingKey → FullEnroll | logs/missing_key.log |
| T5 | Missing Cert | Cert file deleted · key present | MissingCert → FullEnroll | logs/missing_cert.log |
| T6 | Idempotency | Valid cert/key · production mode — no action taken | Valid → None · exits 0 | logs/idempotent.log |
| T7 | CA Path Empty | No CA certs in trust store — TLS handshake blocked | No CA → curl SSL error → exit 1 | logs/no_ca.log |
| T8 | ReEnroll Fallback | Corrupt cert planted after enroll — reenroll fails · falls back to full enroll | ReEnroll failure → FullEnroll fallback | logs/reenroll_fail.log |
| T9 | Invalid System Time | System clock set to year 2000 — cert not yet valid | InvalidSystemTime → Abort → exit 1 | logs/time_invalid.log |
| T10 | Trust Store Rehash | CA installed — verify `openssl rehash` created symlinks | Hash symlinks (`*.0`) present in CAPATH | $CAPATH/*.0 |
| T11 | Certificate Metadata | Enrolled cert is valid PEM parseable by OpenSSL | `openssl x509 -dates` exits 0 | logs/cert_metadata.log |
| T12 | Credential Persistence | Both device.crt and device.key exist after enroll | File presence after enroll | $DEVICE_DIR/device.crt · device.key |
| T13 | Missing Bootstrap CA | No CA at all — full enrollment attempt must fail | No CA → exit 1 | logs/missing_bootstrap_ca.log |
| T14 | Cert/Key Mismatch | New key generated and planted — mismatches existing cert | CertKeyMismatch → FullEnroll (EVP_PKEY_eq) | logs/cert_key_mismatch.log |
| T15 | Corrupt Key | Key file overwritten with plaintext garbage | CorruptKey → FullEnroll (PEM_read_PrivateKey) | logs/corrupt_key.log |
| T16 | ReEnroll on Expiry Threshold | Cert replaced with one expiring in 2 days — auto-reenroll without test flag | needsReenroll(5 days) → reenroll in production mode | logs/expiry_reenroll.log |
| T17 | ReEnroll Fallback Cert Written | Mismatched key planted — reenroll fails · fallback enroll writes valid cert | Post-fallback device.crt is valid PEM | logs/reenroll_fallback_cert.log · device.crt |
| T18 | Enroll Exit Code | Successful fresh enroll returns exit code 0 | Exit code correctness on enroll | logs/enroll_exit.log |
| T19 | ReEnroll Exit Code | Successful reenroll returns exit code 0 | Exit code correctness on reenroll | logs/reenroll_exit.log |
| T20 | Device Serial Persisted | Server returns `X-Device-Serial` header — file written to disk | Serial header → device.serial file written | $DEVICE_DIR/device.serial |
| T21 | No Unnecessary ReEnroll | Fresh valid cert in production mode — no reenroll or enroll triggered | Idempotency guard (no Re-enroll/FULL ENROLL in log) | logs/no_reenroll.log |
| T22 | Cert/Key Consistency After ReEnroll | After reenroll · cert public key modulus matches private key | `openssl x509 -modulus` == `openssl rsa -modulus` (md5) | device.crt · device.key |
| T23 | Log Output Non-Empty | Any run produces at least one byte of log output | Logger is functional end-to-end | logs/log_nonempty.log |

---

**Total: 23 | Pass: 23 | Fail: 0**
