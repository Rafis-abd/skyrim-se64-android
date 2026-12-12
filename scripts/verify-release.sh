#!/usr/bin/env bash
# Reviewed release identity. Update together with both wrapper defaults.
set -euo pipefail
[[ $1 == v0.2.7-lazy && $2 == 0.2.7-se64 && $3 == 30 ]] || {
  echo "Unexpected official tag, versionName or versionCode" >&2
  exit 1
}
if [[ $# == 3 ]]; then exit 0; fi
apk=$4
bt=$5
badging=$("$bt/aapt2" dump badging "$apk")
[[ $badging == "package: name='com.plum.se64' versionCode='$3' versionName='$2' "* ]] || {
  echo "Unexpected APK identity" >&2
  exit 1
}
# Include API 24 in verification so apksigner checks v2 as well as v3.
report=$("$bt/apksigner" verify --min-sdk-version 24 --verbose --print-certs "$apk")
for line in 'Number of signers: 1' \
  'Signer #1 certificate SHA-256 digest: 65a05d989cb07769f0c202f6629ec3bb1fdff9311eb507917531417e8fd19a70' \
  'Verified using v2 scheme (APK Signature Scheme v2): true' \
  'Verified using v3 scheme (APK Signature Scheme v3): true' \
  'Verified using v4 scheme (APK Signature Scheme v4): false'; do
  grep -Fxq "$line" <<<"$report" || { echo "Missing $line" >&2; exit 1; }
done
printf '%s\n' "$report"
