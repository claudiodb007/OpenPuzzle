# OpenPuzzle 1.0.65 — desktop maintenance

The Linux and Windows desktop now displays free space on the application data
volume. It warns at 2 GiB or less and reports when the reading is unavailable.
At startup it may compress a previous boot's default desktop log when that
file is at least 8 MiB. It keeps the three newest archives. This does not
remove engine logs or assignment data.

Windows now has an application icon in the executable, installer, Start menu
and installed apps list. The uninstaller detects files that could not be
removed, explains that the application using them must be closed, and allows
a retry. User files in the installation directory remain untouched.

Use Safe Stop and let active work finish before upgrading. Windows users can
choose the x64 installer or portable ZIP. Ubuntu x86-64 users can use the DEB
or portable tarball. Verify downloads against the published SHA-256 checksums.

## Downloads

- `OpenPuzzle-1.0.65-Linux-x86_64.deb`
- `OpenPuzzle-1.0.65-Linux-x86_64.tar.gz`
- `OpenPuzzle-1.0.65-portable-XXXXXXXX.deb` for the built-in updater
- `OpenPuzzle-1.0.65-Windows-x86_64-Setup.exe`
- `OpenPuzzle-1.0.65-Windows-x86_64.zip`
- `OpenPuzzle-1.0.65-source.tar.gz` and `SHA256SUMS`
