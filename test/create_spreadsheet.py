#!/usr/bin/env python3
"""Create test cases spreadsheet using openpyxl"""

import sys
import os

# Try to import openpyxl, install if not available
try:
    from openpyxl import Workbook
    from openpyxl.styles import Font, PatternFill, Alignment
except ImportError:
    print("openpyxl not found, installing...")
    os.system(f"{sys.executable} -m pip install openpyxl -q")
    from openpyxl import Workbook
    from openpyxl.styles import Font, PatternFill, Alignment

# Test cases data
test_cases = [
    [1, "Enroll", "Fresh device with no cert/key — full enrollment from scratch", "MissingKeyAndCert → FullEnroll path", "logs/enroll.log · device.crt written"],
    [2, "ReEnroll", "Valid cert/key present — reenroll forced via --mode=test", "Valid → ReEnroll test-mode path", "logs/reenroll.log"],
    [3, "Corrupt Cert", "Cert file contains garbage — recovery via full enroll", "CorruptCert → FullEnroll", "logs/corrupt.log"],
    [4, "Missing Key", "Key file deleted cert present", "MissingKey → FullEnroll", "logs/missing_key.log"],
    [5, "Missing Cert", "Cert file deleted key present", "MissingCert → FullEnroll", "logs/missing_cert.log"],
    [6, "Idempotency", "Valid cert/key production mode — no action taken", "Valid → None exits 0", "logs/idempotent.log"],
    [7, "CA Path Empty", "No CA certs in trust store — TLS handshake blocked", "No CA → curl SSL error → exit 1", "logs/no_ca.log"],
    [8, "ReEnroll Fallback", "Corrupt cert planted after enroll — reenroll fails falls back to full enroll", "ReEnroll failure → FullEnroll fallback", "logs/reenroll_fail.log"],
    [9, "Invalid System Time", "System clock set to year 2000 — cert not yet valid", "InvalidSystemTime → Abort → exit 1", "logs/time_invalid.log"],
    [10, "Trust Store Rehash", "CA installed — verify openssl rehash created symlinks", "Hash symlinks (*.0) present in CAPATH", "$CAPATH/*.0"],
    [11, "Certificate Metadata", "Enrolled cert is valid PEM parseable by OpenSSL", "openssl x509 -dates exits 0", "logs/cert_metadata.log"],
    [12, "Credential Persistence", "Both device.crt and device.key exist after enroll", "File presence after enroll", "$DEVICE_DIR/device.crt and device.key"],
    [13, "Missing Bootstrap CA", "No CA at all — full enrollment attempt must fail", "No CA → exit 1", "logs/missing_bootstrap_ca.log"],
    [14, "Cert/Key Mismatch", "New key generated and planted — mismatches existing cert", "CertKeyMismatch → FullEnroll (EVP_PKEY_eq)", "logs/cert_key_mismatch.log"],
    [15, "Corrupt Key", "Key file overwritten with plaintext garbage", "CorruptKey → FullEnroll (PEM_read_PrivateKey)", "logs/corrupt_key.log"],
    [16, "ReEnroll on Expiry Threshold", "Cert replaced with one expiring in 2 days — auto-reenroll without test flag", "needsReenroll(5 days) → reenroll in production mode", "logs/expiry_reenroll.log"],
    [17, "ReEnroll Fallback Cert Written", "Mismatched key planted — reenroll fails fallback enroll writes valid cert", "Post-fallback device.crt is valid PEM", "logs/reenroll_fallback_cert.log · device.crt"],
    [18, "Enroll Exit Code", "Successful fresh enroll returns exit code 0", "Exit code correctness on enroll", "logs/enroll_exit.log"],
    [19, "ReEnroll Exit Code", "Successful reenroll returns exit code 0", "Exit code correctness on reenroll", "logs/reenroll_exit.log"],
    [20, "Device Serial Persisted", "Server returns X-Device-Serial header — file written to disk", "Serial header → device.serial file written", "$DEVICE_DIR/device.serial"],
    [21, "No Unnecessary ReEnroll", "Fresh valid cert in production mode — no reenroll or enroll triggered", "Idempotency guard (no Re-enroll/FULL ENROLL in log)", "logs/no_reenroll.log"],
    [22, "Cert/Key Consistency After ReEnroll", "After reenroll cert public key modulus matches private key", "openssl x509 -modulus == openssl rsa -modulus (md5)", "device.crt and device.key"],
    [23, "Log Output Non-Empty", "Any run produces at least one byte of log output", "Logger is functional end-to-end", "logs/log_nonempty.log"],
]

# Create workbook
wb = Workbook()
ws = wb.active
ws.title = "Test Cases"

# Define colors and styles
header_fill = PatternFill(start_color="1F3864", end_color="1F3864", fill_type="solid")
header_font = Font(bold=True, color="FFFFFF")
light_blue_fill = PatternFill(start_color="DCE6F1", end_color="DCE6F1", fill_type="solid")
center_alignment = Alignment(vertical="center", horizontal="center", wrap_text=True)

# Set column widths
ws.column_dimensions['A'].width = 6
ws.column_dimensions['B'].width = 28
ws.column_dimensions['C'].width = 52
ws.column_dimensions['D'].width = 42
ws.column_dimensions['E'].width = 42

# Add header row
headers = ["#", "Name", "Description", "Coverage", "Key Artifact / Log"]
for col, header in enumerate(headers, 1):
    cell = ws.cell(row=1, column=col, value=header)
    cell.font = header_font
    cell.fill = header_fill
    cell.alignment = center_alignment

# Set header row height
ws.row_dimensions[1].height = 20

# Add data rows
for row_num, row_data in enumerate(test_cases, 2):
    for col_num, value in enumerate(row_data, 1):
        cell = ws.cell(row=row_num, column=col_num, value=value)
        cell.alignment = center_alignment
        
        # Alternate row shading: even rows get light blue
        if row_num % 2 == 0:
            cell.fill = light_blue_fill

# Freeze header row
ws.freeze_panes = "A2"

# Create Summary sheet
summary_sheet = wb.create_sheet("Summary")
summary_data = [
    ["Metric", "Value"],
    ["Total", 23],
    ["Pass", 23],
    ["Fail", 0],
]

for row_num, row_data in enumerate(summary_data, 1):
    for col_num, value in enumerate(row_data, 1):
        cell = summary_sheet.cell(row=row_num, column=col_num, value=value)
        cell.alignment = center_alignment
        
        # Bold header row
        if row_num == 1:
            cell.font = Font(bold=True)
            cell.fill = header_fill
            cell.font = Font(bold=True, color="FFFFFF")

summary_sheet.column_dimensions['A'].width = 15
summary_sheet.column_dimensions['B'].width = 15

# Save the file
output_path = r"c:\Users\11066678\ide-8.0-workspace\mfg_qnx+\test\test_cases.xlsx"
wb.save(output_path)
print(f"✓ Spreadsheet created successfully: {output_path}")
print(f"✓ Test Cases sheet: 23 test cases with formatting")
print(f"✓ Summary sheet: Total=23, Pass=23, Fail=0")
