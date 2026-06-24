# mfg_qnx+ Demo Prep Guide

---

## Demo Flow

### 1. Problem Statement *(~30 sec)*

> "This is a manufacturing PKI provisioning agent for QNX embedded devices. On boot,
> it detects the device credential state and automatically enrolls, re-enrolls, or aborts
> — no human intervention."

---

### 2. State Machine Diagram *(~1 min)*

- Open `docs/architecture.md` in VS Code (`Ctrl+Shift+V`)
- Walk through the state machine — 9 states, 4 actions
- Highlight `CertKeyMismatch` and `CorruptKey` — detected via OpenSSL, not string matching

---

### 3. Live Run — Fresh Enroll *(~2 min)*

```sh
rm -rf /etc/ssl/device/*
./mfg_qnx+
```

**Talk track:**
- State detected → CA fetched via GET `/cacerts`
- RSA-2048 key generated → CSR built with device UID as CN
- Cert issued via POST `/simpleenroll`
- Device serial saved to `/etc/ssl/device/device.serial`

---

### 4. Live Run — ReEnroll *(~1 min)*

```sh
./mfg_qnx+ --mode=test
```

**Talk track:**
- Existing key reused (`generateCSRFromExistingKey`) — cert/key pair stays valid for mTLS
- POST `/reenroll` authenticated with current client cert
- New cert atomically replaces old one via `rename()`

---

### 5. Live Run — Idempotency *(~30 sec)*

```sh
./mfg_qnx+
```

**Talk track:**
- Certificate is healthy, not near expiry
- Logs `[System] Device state VALID` — no network calls made
- Exits `0` cleanly

---

### 6. Full Test Suite *(~1 min)*

```sh
cd test && ./run_tests.sh
```

**Talk track:**
- 23 tests across enroll, reenroll, corrupt credentials, expiry, fallback, exit codes,
  serial persistence, and idempotency
- All pass — `PASS: 23  FAIL: 0`

---

### 7. Architecture Diagram *(~1 min)*

- **Component dependency map** — pure dependency injection, no singletons or globals
- **TLS lifecycle sequence** — mTLS toggled based on verified state, never blindly loaded

---

## Pre-Demo Checklist

| # | Check | Command |
|---|-------|---------|
| 1 | EST server is reachable | `curl -k https://provisioning.local:8443/cacerts` |
| 2 | Bootstrap CA installed and rehashed | `ls /usr/ssl/certs/*.0` |
| 3 | Binary is built | `ls -l mfg_qnx+` |
| 4 | Device directory is writable | `touch /etc/ssl/device/.test && rm /etc/ssl/device/.test` |
| 5 | System time is correct | `date` |
| 6 | Test log directory exists | `mkdir -p test/logs` |

---

## Key Talking Points

### 1. Self-Healing
Any corrupt, missing, or mismatched credential state recovers automatically without
operator input. The state machine maps 9 device states to the correct recovery action
and executes it in a single run.

### 2. mTLS Lifecycle
The HTTP client starts with no client certificate. mTLS is only activated after
`DeviceStateManager::detect()` cryptographically confirms the cert and key match
via `EVP_PKEY_eq()`. Enrollment endpoints (`/cacerts`, `/simpleenroll`) are
server-authenticated only — no client cert needed or used.

### 3. Atomic Cert Rotation
During reenroll, the new certificate is written to a `.tmp` file first, then
atomically promoted via POSIX `rename()`. This prevents any partial write from
leaving the device with a corrupt or missing credential mid-rotation.

---

## Reference Documents

| Document | Location | Contents |
|----------|----------|----------|
| Architecture Diagrams | `docs/architecture.md` | System overview, component map, state machine, TLS lifecycle |
| Demo Q&A | `docs/demo_qa.md` | 16 Q&A pairs for anticipated audience questions |
| Test Cases | `docs/test_cases.md` | Full 23-test coverage table |
| Test Cases (spreadsheet) | `test/test_cases.csv` | CSV for handout or import |
| Test Script | `test/run_tests.sh` | Executable test suite |
