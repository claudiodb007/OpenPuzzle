# OpenPuzzle desktop roadmap

The latest release recorded in this checkout is **1.0.65**. See the
[changelog](CHANGELOG.md) for release history.

## 1.0.65 · Desktop maintenance

| Area | Included changes | Follow-up verification |
| --- | --- | --- |
| Windows branding | Seven icon sizes, installer and Start menu integration | Check the taskbar and Installed apps for the full installer. The isolated Windows installer passed the Start menu check. |
| Disk space | Status bar indicator, a text warning and four translations | The isolated Windows test passed in both themes and all four languages. Check the full window at different display scales. |
| Desktop logs | Rotation of older logs, gzip compression and three retained archives | The isolated Windows test passed the permission, gzip and retention checks. |
| Windows uninstall | Keep the uninstaller available when an installed file is locked | The isolated Windows test passed removal after releasing the lock and verified that a sample personal file was preserved. |

The Windows storage, file privacy, directory junction and child exit code
tests passed on native Windows with temporary data.

## Follow-up

- Check the desktop layout and telemetry on additional AMD hardware.
- Review [storage and privacy](docs/DESKTOP_UI.md#storage-and-privacy) with
  the test results from additional Windows computers.

## Earlier plans

The 0.x milestones are historical. The source history retains the previous
roadmap. Current follow-up checks are tracked above.
