# Security Policy

## Threat Model

Dynamic Island is a single-user desktop overlay running inside a KDE Plasma 6 Wayland session. It interacts with:

- **Session D-Bus services**: MPRIS media players, `org.freedesktop.Notifications` (passive monitoring by default), `org.kde.StatusNotifierWatcher`, `org.kde.KWin /Scripting`, `org.kde.PlasmaShell`, `org.kde.Solid.PowerManagement`, and `org.kde.LogoutPrompt`.
- **System D-Bus services**: `org.freedesktop.UPower`, `org.bluez`, and `org.freedesktop.NetworkManager` (via `nmcli`).
- **Untrusted external inputs**: notification titles/bodies/icons, MPRIS metadata/artwork URLs, StatusNotifier titles/icons, Wi-Fi SSIDs, and Bluetooth device names/addresses.

Our key security boundaries are:

1. **No silent privilege escalation.**
   - `./install.sh` performs a pure user-level build and install into `~/.local` and `~/.config` without running `sudo`.
   - System package installation (`--install-deps`) and the optional polkit Wi-Fi scan rule (`--install-polkit`) are strictly opt-in.
   - The optional polkit rule (`packaging/polkit/50-dynamic-island-wifi-scan.rules`) restricts passwordless `org.freedesktop.NetworkManager.wifi.scan` to `wheel` members who are both `subject.local` and `subject.active`.
2. **Safe IPC & helper scripts.**
   - KWin scripts are written using `QStandardPaths::RuntimeLocation` and `QTemporaryFile` (`0600`) with strict key sanitization via `KWinFocusHelper`, never predictable world-writable `/tmp` paths or raw JS interpolation.
   - Subprocess invocations validate arguments (e.g., Bluetooth MAC regex, avoiding flag injection) and handle errors cleanly.
3. **Safe rendering of untrusted text & media.**
   - External strings in QML (`summary`, `body`, `appName`, MPRIS metadata, SNI titles) render with `textFormat: Text.PlainText`.
   - Password-manager and transient notifications are excluded from history.
4. **Privacy by default & zero hidden network calls.**
   - Core Dynamic Island makes **no outbound network requests**.
   - Any future online modules (e.g., weather, lyrics) will be strictly opt-in and disabled by default.
   - Owning `org.freedesktop.Notifications` as a fallback server is strictly opt-in; passive `BecomeMonitor` observation is the default.

See [AUDIT.md](AUDIT.md) for the full Phase 0 security audit.

## Reporting a Vulnerability

If you discover a security vulnerability, please **do not** open a public issue with exploit details.

Instead, report it privately to the repository maintainers via GitHub Security Advisories (or direct contact listed on the repository profile) with:

- A description of the issue and affected component/file.
- Steps to reproduce or a minimal proof of concept.
- Your Plasma 6, KWin, and Qt versions.

We will acknowledge reports and work on a fix promptly.
