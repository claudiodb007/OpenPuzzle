# OpenPuzzle 1.0.64 — Windows Vanity range sizing

Windows Vanity now targets 60 minutes per new range. The first request uses
the existing CUDA benchmark. Later requests use the speed measured by Vanity
in the same session, with a 3% margin. Reassigned ranges can have different
durations.

The bundled Windows CUDA engine supports longer ranges. The client verifies
the complete interval before reporting completion and preserves validated
progress when resuming an active assignment.

The Windows hardware check completed two fully counted assignments in
43 minutes 27 seconds and 58 minutes 25 seconds. The Linux packages carry the
same release version.

Use Safe Stop and let the active range finish before upgrading. Windows users
can choose the x64 installer or portable ZIP. Ubuntu x86-64 users can use the
DEB or the portable tarball. Verify downloads against the published SHA-256
checksums.

## Downloads

- `OpenPuzzle-1.0.64-Linux-x86_64.deb`
- `OpenPuzzle-1.0.64-Linux-x86_64.tar.gz`
- `OpenPuzzle-1.0.64-portable-XXXXXXXX.deb` for the built-in updater
- `OpenPuzzle-1.0.64-Windows-x86_64-Setup.exe`
- `OpenPuzzle-1.0.64-Windows-x86_64.zip`
- `OpenPuzzle-1.0.64-source.tar.gz` and `SHA256SUMS`
