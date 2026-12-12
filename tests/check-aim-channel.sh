#!/bin/sh
# Run with a deployed AIM 1.14 / UIExtensions 1.2.0 run directory.
# Reads the PEX, BSA and enabled plugins. Never writes to the source profile.
set -eu
repo=$(cd "$(dirname "$0")/.." && pwd)
profile=$(cd "${1:?pass the deployed run directory}" && pwd)
src=$repo/engine/android/app/src/main/java/com/plum/se64
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
cd "$tmp"
for test in aim_menu_events aim_channel; do
    cc -std=gnu11 -pthread -fsanitize=address,undefined -fno-pie -no-pie \
        "$repo/tests/$test.c" -lm -o "$test"
done
./aim_menu_events
javac -encoding UTF-8 -d classes "$src/Se64HavokPackfile.java" \
    "$src/Se64AimChannel.java" "$repo/tests/AimChannelCheck.java"
java -cp classes com.plum.se64.AimChannelCheck "$profile"
