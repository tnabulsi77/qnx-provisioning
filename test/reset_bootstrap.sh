#!/bin/sh

DEVICE_DIR="/etc/ssl/device"
CAPATH="/usr/ssl/certs"
SRC_CA="/tmp/root_ca.crt"

echo "=============================="
echo "[DEMO] Resetting Provisioning State"
echo "=============================="

# -----------------------------
# 1. Clean device credentials
# -----------------------------
echo "[STEP] Clearing device credentials..."
rm -rf $DEVICE_DIR/*
mkdir -p $DEVICE_DIR

# -----------------------------
# 2. Clean trust store
# -----------------------------
echo "[STEP] Clearing trust store..."
rm -rf $CAPATH/*
mkdir -p $CAPATH

# -----------------------------
# 3. Install root CA
# -----------------------------
echo "[STEP] Installing root CA from /tmp..."
if [ ! -f $SRC_CA ]; then
    echo "[ERROR] root_ca.crt not found in /tmp"
    exit 1
fi

cp $SRC_CA $CAPATH/

# -----------------------------
# 4. Rehash CA directory (CRITICAL)
# -----------------------------
echo "[STEP] Rehashing CApath..."
openssl rehash $CAPATH 2>/dev/null || c_rehash $CAPATH

# -----------------------------
# 5. Verify
# -----------------------------
echo "[STEP] Verifying CA installation..."
ls -l $CAPATH

echo "=============================="
echo "[DEMO] Bootstrap complete ✅"
echo "=============================="