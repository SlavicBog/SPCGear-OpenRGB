# Automated Preview 7 builds

The workflow runs on pushes to main, pull requests to main, and manual dispatch.
It runs the portable C++ and planner tests on Linux, then tests and compiles
the Windows x64 plugin using Visual Studio 2022 and Qt 6.8.3.

The OpenRGB SDK is fetched from the revision documented in BUILD.md; the six
required files are checked against SHA-256 hashes from the original build.
No firmware images, personal captures or secrets are used. CI does not flash
hardware, build the experimental versions, or publish a release automatically.

On GitHub, use Actions > Build and test. Open the latest main-branch run.
A successful Windows job produces a downloadable ZIP artifact with the DLL,
license and build instructions, the corresponding commit URL and its SHA-256.
Artifacts expire after 30 days; attach a reviewed distribution ZIP to a GitHub
release for long-term availability.

Passing CI means the source compiled and tests ran, not that the DLL is
hardware-certified or guaranteed compatible with every OpenRGB release.
Review the ABI, source/license obligations, and device functionality before
promoting it. No requirement to distribute the manufacturer firmware.

## Local verification performed during workflow preparation

- YAML parsed and job dependencies, triggers and permissions checked.
- The six SDK files were extracted and hash-checked from the actual original
  OpenRGB source archive.
- All ten Preview 7 portable C++ tests passed using only those extracted files.
- The 20,000-case offline RGB planner check passed.

GitHub Actions execution, remote SDK archive accessibility, Qt installation,
and Windows Qt/MSVC build are not yet verified by this preparation. If the
first run fails, save the failed step's log and investigate before publishing.
