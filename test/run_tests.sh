#!/bin/sh

APP="./mfg_qnx+"
TEST_APP="./mfg_qnx+ --mode=test"

LOG_DIR="./logs"
DEVICE_DIR="/etc/ssl/device"
CAPATH="/usr/ssl/certs"

PASS=0
FAIL=0

mkdir -p $LOG_DIR

########################################
# Helpers
########################################

pass() {
    echo "[PASS] $1"
    PASS=`expr $PASS + 1`
}

fail() {
    echo "[FAIL] $1"
    FAIL=`expr $FAIL + 1`
}

bootstrap_ca() {
    rm -rf $CAPATH/*
    mkdir -p $CAPATH

    cp root_ca.crt $CAPATH/

    openssl rehash $CAPATH 2>/dev/null || c_rehash $CAPATH
}

########################################
# Start
########################################

echo "=============================="
echo "Running PKI Tests"
echo "=============================="

########################################
# T1 - Enroll
########################################

echo "Test 1: Enroll"

rm -rf $DEVICE_DIR/*
bootstrap_ca

$TEST_APP > $LOG_DIR/enroll.log 2>&1

grep "Device certificate installed" \
    $LOG_DIR/enroll.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "Enroll"
else
    fail "Enroll"
fi

########################################
# T2 - ReEnroll
########################################

echo "Test 2: ReEnroll"

$TEST_APP > $LOG_DIR/reenroll.log 2>&1

grep "Re-enroll successful" \
    $LOG_DIR/reenroll.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "ReEnroll"
else
    fail "ReEnroll"
fi

########################################
# T3 - Corrupt Cert
########################################

echo "Test 3: Corrupt Cert"

echo "garbage" > $DEVICE_DIR/device.crt

$TEST_APP > $LOG_DIR/corrupt.log 2>&1

grep "FULL ENROLL" \
    $LOG_DIR/corrupt.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "Corrupt Cert handled"
else
    fail "Corrupt Cert"
fi

########################################
# T4 - Missing Key
########################################

echo "Test 4: Missing Key"

rm -f $DEVICE_DIR/device.key

$TEST_APP > $LOG_DIR/missing_key.log 2>&1

grep "FULL ENROLL" \
    $LOG_DIR/missing_key.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "Missing Key handled"
else
    fail "Missing Key"
fi

########################################
# T5 - Missing Cert
########################################

echo "Test 5: Missing Cert"

rm -f $DEVICE_DIR/device.crt

$TEST_APP > $LOG_DIR/missing_cert.log 2>&1

grep "FULL ENROLL" \
    $LOG_DIR/missing_cert.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "Missing Cert handled"
else
    fail "Missing Cert"
fi

########################################
# T6 - Idempotency
# Production mode by design
########################################

echo "Test 6: Idempotency"

$APP > $LOG_DIR/idempotent.log 2>&1

grep "Device state VALID" \
    $LOG_DIR/idempotent.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "Idempotent behavior"
else
    fail "Idempotency"
fi

########################################
# T7 - CA Path Empty
########################################

echo "Test 7: CA Path Empty"

rm -rf $CAPATH/*
rm -rf $DEVICE_DIR/*

$TEST_APP > $LOG_DIR/no_ca.log 2>&1
RET=$?

if [ $RET -ne 0 ]; then
    pass "CA failure handled (TLS blocked as expected)"
else
    fail "CA Path handling"
fi

########################################
# Restore CA
########################################

bootstrap_ca

########################################
# T8 - ReEnroll Fallback
########################################

echo "Test 8: ReEnroll fallback"

echo "bad cert" > $DEVICE_DIR/device.crt

$TEST_APP > $LOG_DIR/reenroll_fail.log 2>&1

grep "FULL ENROLL" \
    $LOG_DIR/reenroll_fail.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "ReEnroll fallback"
else
    fail "ReEnroll fallback"
fi

########################################
# T9 - Invalid System Time
########################################

echo "Test 9: Invalid System Time"

date 031120002000 > /dev/null 2>&1

rm -rf $DEVICE_DIR/*
bootstrap_ca

$TEST_APP > $LOG_DIR/time_invalid.log 2>&1

grep "not yet valid" \
    $LOG_DIR/time_invalid.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "Invalid system time detected"
else
    fail "Invalid system time"
fi

# Restore valid demo time
date 061716002026 > /dev/null 2>&1

########################################
# T10 - Trust Store Rehash Validation
########################################

echo "Test 10: Trust Store Rehash"

bootstrap_ca

HASH_COUNT=`ls $CAPATH/*.0 2>/dev/null | wc -l`

if [ "$HASH_COUNT" -gt 0 ]; then
    pass "Trust Store Rehash"
else
    fail "Trust Store Rehash"
fi

########################################
# T11 - Certificate Metadata Validation
########################################

echo "Test 11: Certificate Metadata"

rm -rf $DEVICE_DIR/*
bootstrap_ca

$TEST_APP > /dev/null 2>&1

openssl x509 \
    -in $DEVICE_DIR/device.crt \
    -noout \
    -dates \
    > $LOG_DIR/cert_metadata.log 2>&1

if [ $? -eq 0 ]; then
    pass "Certificate Metadata"
else
    fail "Certificate Metadata"
fi

########################################
# T12 - Credential Persistence
########################################

echo "Test 12: Credential Persistence"

if [ -f $DEVICE_DIR/device.key ] &&
   [ -f $DEVICE_DIR/device.crt ]; then
    pass "Credential Persistence"
else
    fail "Credential Persistence"
fi

########################################
# T13 - Missing Bootstrap CA
########################################

echo "Test 13: Missing Bootstrap CA"

rm -rf $CAPATH/*
rm -rf $DEVICE_DIR/*

$TEST_APP > $LOG_DIR/missing_bootstrap_ca.log 2>&1
RET=$?

if [ $RET -ne 0 ]; then
    pass "Missing Bootstrap CA"
else
    fail "Missing Bootstrap CA"
fi

########################################
# Restore environment after T13
########################################
cp root_ca.crt /tmp/root_ca.crt
bootstrap_ca

$APP > /dev/null 2>&1

########################################
# T14 - CertKeyMismatch
########################################

echo "Test 14: Cert/Key Mismatch"

rm -rf $DEVICE_DIR/*
bootstrap_ca

# Enroll to get a valid cert
$TEST_APP > /dev/null 2>&1

# Overwrite key with a freshly generated one (wrong key for cert)
openssl genrsa -out $DEVICE_DIR/device.key 2048 > /dev/null 2>&1

$APP > $LOG_DIR/cert_key_mismatch.log 2>&1

grep "FULL ENROLL" \
    $LOG_DIR/cert_key_mismatch.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "Cert/Key Mismatch handled"
else
    fail "Cert/Key Mismatch"
fi

########################################
# T15 - CorruptKey
########################################

echo "Test 15: Corrupt Key"

rm -rf $DEVICE_DIR/*
bootstrap_ca

$TEST_APP > /dev/null 2>&1

echo "not-a-key" > $DEVICE_DIR/device.key

$APP > $LOG_DIR/corrupt_key.log 2>&1

grep "FULL ENROLL" \
    $LOG_DIR/corrupt_key.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "Corrupt Key handled"
else
    fail "Corrupt Key"
fi

########################################
# T16 - ReEnroll triggers on expiry threshold
# Use a cert that expires within 5 days
########################################

echo "Test 16: ReEnroll on Expiry Threshold"

rm -rf $DEVICE_DIR/*
bootstrap_ca

# Enroll to get a valid cert/key pair
$TEST_APP > /dev/null 2>&1

# Replace cert with one expiring in 2 days
openssl x509 \
    -in $DEVICE_DIR/device.crt \
    -noout -text > /dev/null 2>&1

openssl req -new -key $DEVICE_DIR/device.key \
    -subj "/CN=expiring-soon" \
    -out /tmp/expiring.csr > /dev/null 2>&1

openssl x509 -req \
    -in /tmp/expiring.csr \
    -signkey $DEVICE_DIR/device.key \
    -days 2 \
    -out $DEVICE_DIR/device.crt > /dev/null 2>&1

$APP > $LOG_DIR/expiry_reenroll.log 2>&1

grep "Re-enroll successful" \
    $LOG_DIR/expiry_reenroll.log > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "ReEnroll on Expiry Threshold"
else
    fail "ReEnroll on Expiry Threshold"
fi

########################################
# T17 - ReEnroll fallback writes new cert
# Verify device.crt exists and is valid after fallback
########################################

echo "Test 17: ReEnroll Fallback Cert Written"

rm -rf $DEVICE_DIR/*
bootstrap_ca

# Plant a cert with mismatched key so reenroll POST will fail
$TEST_APP > /dev/null 2>&1
openssl genrsa -out $DEVICE_DIR/device.key 2048 > /dev/null 2>&1

$TEST_APP > $LOG_DIR/reenroll_fallback_cert.log 2>&1

openssl x509 \
    -in $DEVICE_DIR/device.crt \
    -noout > /dev/null 2>&1

if [ $? -eq 0 ]; then
    pass "ReEnroll Fallback Cert Written"
else
    fail "ReEnroll Fallback Cert Written"
fi

########################################
# T18 - Enroll exit code 0 on success
########################################

echo "Test 18: Enroll Exit Code"

rm -rf $DEVICE_DIR/*
bootstrap_ca

$TEST_APP > $LOG_DIR/enroll_exit.log 2>&1
RET=$?

if [ $RET -eq 0 ]; then
    pass "Enroll Exit Code"
else
    fail "Enroll Exit Code (got $RET)"
fi

########################################
# T19 - ReEnroll exit code 0 on success
########################################

echo "Test 19: ReEnroll Exit Code"

$TEST_APP > $LOG_DIR/reenroll_exit.log 2>&1
RET=$?

if [ $RET -eq 0 ]; then
    pass "ReEnroll Exit Code"
else
    fail "ReEnroll Exit Code (got $RET)"
fi

########################################
# T20 - Device Serial persisted after enroll
########################################

echo "Test 20: Device Serial Persisted"

rm -rf $DEVICE_DIR/*
bootstrap_ca

$TEST_APP > /dev/null 2>&1

if [ -f $DEVICE_DIR/device.serial ]; then
    pass "Device Serial Persisted"
else
    fail "Device Serial Persisted"
fi

########################################
# T21 - Valid state: no re-enroll in production mode
# Cert freshly issued, not near expiry
########################################

echo "Test 21: No Unnecessary ReEnroll"

$APP > $LOG_DIR/no_reenroll.log 2>&1

grep "Re-enroll successful\|FULL ENROLL" \
    $LOG_DIR/no_reenroll.log > /dev/null 2>&1

if [ $? -ne 0 ]; then
    pass "No Unnecessary ReEnroll"
else
    fail "No Unnecessary ReEnroll"
fi

########################################
# T22 - Cert key pair consistent after reenroll
########################################

echo "Test 22: Cert/Key Consistency After ReEnroll"

$TEST_APP > /dev/null 2>&1

CERT_MODULUS=$(openssl x509 -noout -modulus \
    -in $DEVICE_DIR/device.crt 2>/dev/null | md5sum)

KEY_MODULUS=$(openssl rsa -noout -modulus \
    -in $DEVICE_DIR/device.key 2>/dev/null | md5sum)

if [ "$CERT_MODULUS" = "$KEY_MODULUS" ]; then
    pass "Cert/Key Consistency After ReEnroll"
else
    fail "Cert/Key Consistency After ReEnroll"
fi

########################################
# T23 - Log output is not empty on any run
########################################

echo "Test 23: Log Output Non-Empty"

rm -rf $DEVICE_DIR/*
bootstrap_ca

$TEST_APP > $LOG_DIR/log_nonempty.log 2>&1

if [ -s $LOG_DIR/log_nonempty.log ]; then
    pass "Log Output Non-Empty"
else
    fail "Log Output Non-Empty"
fi

########################################
# Final restore
########################################
bootstrap_ca
$APP > /dev/null 2>&1

########################################
# Results
########################################

echo "=============================="
echo "RESULTS"
echo "=============================="

echo "PASS: $PASS"
echo "FAIL: $FAIL"

if [ $FAIL -eq 0 ]; then
    echo "ALL TESTS PASSED ✅"
else
    echo "SOME TESTS FAILED ❌"
fi