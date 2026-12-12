# Private AIM import fixture

This directory is outside the application source set. Use only with a disposable copy already packaged as `com.plum.se64.aimqa`, fully qualified activity names and resources generated in the original Java namespace. Do not distribute a test APK, manifest, chunks or game data.

From a private work directory containing that copy as `repo` and locally prepared `parts/index`, run `overlay.py` once before compiling the copy. The overlay pins the exact index digest, selects the separate aim26 player profile and adds the import activity and localized progress strings. It leaves gameplay and the AIM adapter unchanged.

The UTF-8 index contains SHA-256, decimal size and relative destination separated by tabs, one file per line. Concatenate the files in that order into 64 MiB parts numbered from 0000.bin. Append one line starting with @ followed by the SHA-256 of each part. Only the local GOG input files for the builder go under source/. Place the approved English base under run/Game/Data/ and the fresh mod fixture under run/. Exclude existing player profiles, settings and saves.

Compile AimImport and CheckImport against the app's host builder classes. Run com.plum.se64.CheckImport with the parts directory and a nonexistent scratch directory. Run tests/check-aim-channel.sh against the resulting run directory.

On device the QA UID receives the index in files/aim-in before activity startup. Supply only the requested part by atomic rename in that directory. The activity verifies each part, checkpoints it, then removes the consumed part. On interruption restart the activity and follow the new request. The builder runs in app-owned staging and the validated run directory is activated by rename. A completed import refuses replacement. Host results cannot establish Android storage access or in-game behavior.
