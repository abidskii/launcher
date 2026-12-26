# Windows packaging

Launcher is experimental. Interactive setup requires acknowledgment of the warning in Experimental.txt. A copy is installed alongside Privacy.txt. For unattended testing, read Experimental.txt first. Silent setup requires explicit acknowledgment with /AcceptExperimental=1.

Build from the repository root with CMake, the MSVC x64 tools and Inno Setup 7. The setup script reads only the packaged executable, privacy notice and two dependency notices. Keep the normal development build separate. The package profile enables a static MSVC runtime and requires opt-in before reading or writing local ranking history.

Use a clean dependency checkout. The first configure populates the raylib source used for notices. Check that the source has no local edits and matches the pinned commit before compiling.

~~~powershell
cmake -S . -B build -A x64
$lib = (Resolve-Path build/_deps/raylib-src).Path
git -C $lib status --short
git -C $lib rev-parse HEAD
cmake -S . -B build/package -A x64 -DLAUNCHER_PACKAGE=ON "-DFETCHCONTENT_SOURCE_DIR_RAYLIB=$lib"
cmake --build build/package --config Release
ctest --test-dir build/package -C Release --output-on-failure
ISCC.exe /Q installer/Launcher.iss
Get-FileHash build/dist/*.exe,build/package/Release/launcher.exe -Algorithm SHA256
~~~

Stop on any failure. The tested dependency revision is c1ab645ca298a2801097931d1079b10ff7eb9df8. The tested compiler was the signed Inno Setup 7.1.1 x64 portable build. Use the full path to ISCC.exe if it is outside PATH.

Before distribution, review the exact files to ship. Check the privacy defaults, install and uninstall on a clean account, and test normal and startup launches. Use a trusted code-signing certificate for a signed release. Sign the launcher before packaging and the installer before generating final hashes. Scan the final files again after any change. Never ask users to disable Windows protections.
