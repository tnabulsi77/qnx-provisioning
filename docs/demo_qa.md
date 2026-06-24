# mfg_qnx+ Demo Q&A

## PKI / EST Protocol

**Q: What protocol does this use to enroll and renew device certificates?**
A: EST (Enrollment over Secure Transport, RFC 7030) over HTTPS/mTLS. Endpoints used are `/cacerts`, `/simpleenroll`, and `/reenroll`.

**Q: Why does the initial enrollment not use mTLS?**
A: On first boot the device has no certificate yet. `/cacerts` and `/simpleenroll` are server-authenticated only. mTLS is only activated once a valid, matching cert/key pair is confirmed on disk.

**Q: How does the device prove its identity during enrollment?**
A: Via a CSR (Certificate Signing Request) containing the device UID as the CN, signed with a freshly generated RSA-2048 private key. The EST server issues the cert against it.

**Q: How is the device UID obtained?**
A: Via `DeviceIdentity::GetUid()` which reads the SoC hardware UID (e.g. `SOC_UID`). It's embedded as the CN in the CSR so every cert is tied to that specific device.

---

## State Machine

**Q: How does the device know what action to take on startup?**
A: `DeviceStateManager::detect()` inspects the cert and key using OpenSSL — checking for existence, PEM parseability, and public key match via `EVP_PKEY_eq()`. `determineAction()` maps the result to `FullEnroll`, `ReEnroll`, `Abort`, or `None`.

**Q: What states can trigger a full re-enrollment?**
A: `MissingKey`, `MissingCert`, `MissingKeyAndCert`, `CorruptCert`, `CorruptKey`, and `CertKeyMismatch`.

**Q: What happens if the system clock is wrong?**
A: `InvalidSystemTime` is detected and maps to `Abort` — the device exits with code `1` and logs a fatal state. No network calls are made.

**Q: What is the reenroll expiry threshold?**
A: 5 days. If the device cert expires within 5 days, `needsReenroll()` returns true and reenroll is triggered automatically in production mode — no `--mode=test` needed.

---

## ReEnroll Flow

**Q: Why does reenroll reuse the existing private key instead of generating a new one?**
A: The existing cert/key pair must remain intact for the mTLS handshake on POST `/reenroll`. Generating a new key would invalidate the pair and cause curl to reject it. `generateCSRFromExistingKey()` builds the CSR against the current key — the server issues a new cert for the same public key.

**Q: What happens if reenroll fails?**
A: It falls back to full enrollment — the stale cert and key are wiped, mTLS is cleared on the HTTP client, a new key pair is generated, and `/simpleenroll` is called. The device recovers automatically.

**Q: How is the cert replaced atomically?**
A: `writeCertAtomic()` writes the new cert to a `.tmp` file first, then calls `rename()` — a POSIX atomic operation — to replace the live cert. This prevents a partial write from leaving the device in a broken state.

---

## Testing

**Q: How many test cases are there and what do they cover?**
A: 23 tests covering: fresh enroll, reenroll, corrupt/missing credentials, cert/key mismatch, expiry threshold, fallback recovery, CA trust store, exit codes, device serial persistence, idempotency, and log output.

**Q: How is reenroll tested without waiting for a cert to actually expire?**
A: The `--mode=test` flag forces `forceReenroll = true`, bypassing the expiry check and triggering reenroll on any valid device state. T16 separately tests the expiry path by planting a cert with a 2-day validity.

**Q: How do you verify the cert and key are consistent after reenroll?**
A: T22 compares the RSA modulus of `device.crt` and `device.key` using `openssl x509 -modulus` and `openssl rsa -modulus` — an md5 mismatch would catch any key rotation inconsistency.

---

## Architecture

**Q: How are services wired together?**
A: By dependency injection via constructor references — `CurlHttpClient`, `PKCS7Decoder`, and `TrustStoreManager` are constructed in `main()` and passed into each service. No singletons or globals.

**Q: How is the device serial number tracked?**
A: The EST server returns an `X-Device-Serial` response header. A curl header callback captures it and `post()` writes it to `/etc/ssl/device/device.serial` after every successful POST.

**Q: What happens if any network call throws?**
A: All service calls propagate `std::exception`. The top-level `catch` in `main()` logs the fatal error via both `std::cerr` (last-resort) and `logEvent()`, then exits with code `1`.
