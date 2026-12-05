# DF Native Probe

Step 1 of the in-camera JPEG development plan: checks that a native library (NDK, libjpeg-turbo) loads on the
a7R and measures decode / encode times on the newest JPEG of the card. Results in `DARKFRAME/NATIVE.TXT`
(or `DFNATIVE.TXT` at the root of the card).

Build: `bash build.sh` (downloads NDK r15c, about 1 GB, unless `NDK=/path/to/android-ndk-r15c`), then install
`DFNativeProbe.apk` like DarkFrame. On the camera: centre runs the tests (2-5 min), trash quits.

`native/jpeg-config/` comes from Film Drawer (MIT, Copyright (c) 2026 The Film Drawer authors);
libjpeg-turbo is under the IJG / BSD-3-Clause / zlib licences.
