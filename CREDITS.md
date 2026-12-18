# Credits & Acknowledgements (`CREDITS.md`)

## Upstream & Reference Projects

- **Dynamic Island for Windows (Windhawk mod)** — created by **Himanshu** (`devcode90/Dynamic-Island-for-Windows`), licensed under the **MIT License**.
  This Linux/Wayland port uses its public feature set, interaction model, and settings design as a clean-room reference. No Windows code, shaders, or proprietary assets were copied.
- **Dynamic Island (Linux / KDE Plasma 6 base repository)** — created by **PatrickLmbn** (`PatrickLmbn/dynamic-island`), licensed under the **MIT License**.
  Provides the foundational standalone `LayerShellQt` / Qt 6 / KF6 overlay architecture, MPRIS2, PipeWire/PulseAudio, NetworkManager, BlueZ, UPower, and Notification controllers.

## Open-Source Services & Libraries

- **Qt 6** (`Core`, `Gui`, `Qml`, `Quick`, `DBus`, `Network`, `Test`) & **KDE Frameworks 6** (`KF6Config`, `KF6WindowSystem`, `KF6GlobalAccel`, `LayerShellQt`, `Kirigami`).
- **Opt-in online APIs** (all **OFF by default**, zero network requests until enabled by the user):
  - [LRCLIB](https://lrclib.net) — synced lyrics lookup (enabled via Lyrics module).
  - [wttr.in](https://wttr.in) — weather forecast JSON API (enabled via Weather module).
  - [Wiktionary REST API](https://en.wiktionary.org/api/rest_v1/), [Free Dictionary API](https://dictionaryapi.dev), and [Wikipedia REST API](https://en.wikipedia.org/api/rest_v1/) — Quick Lookup fallback chain (triggered only when searching while enabled).

## License

This repository is distributed under the terms of the **MIT License** — see [LICENSE](LICENSE).
