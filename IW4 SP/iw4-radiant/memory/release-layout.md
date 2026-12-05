---
name: release-layout
description: build/<config>/ is the release folder: iw4modtools.exe at top, bin/iw4radiant.exe, bin/tools/ (loader DLL, zone tool, tests)
metadata:
  type: project
---

Release layout (user set it up by hand in build/Release on 2026-11-22; CMake now produces it):
- `iw4modtools.exe` at the top (main program, see [[asset-manager]])
- `bin/iw4radiant.exe` (map editor)
- `bin/tools/`: iw4r_mapload.dll ([[devmap-loader-dll]]), iw4r_zone.exe, iw4r_tests.exe, iw4r_structcheck.exe, iw4r_voltest.exe
- static libs go to build/lib/<config> (CMAKE_ARCHIVE_OUTPUT_DIRECTORY), not the release folder.

Lookups: Mod Tools -> bin/iw4radiant.exe (modtools.cpp launchRadiant); Radiant -> ../iw4modtools.exe and
tools/iw4r_mapload.dll (app.cpp releaseFile), each falling back to its own folder for old flat builds.

**Why:** the user organised the release this way; the code used to assume everything sat in one folder.
**How to apply:** new executables or runtime files go into this layout (set RUNTIME_OUTPUT_DIRECTORY in
CMakeLists.txt) and are found relative to it; run tests as build/Release/bin/tools/iw4r_tests.exe from the repo root.
