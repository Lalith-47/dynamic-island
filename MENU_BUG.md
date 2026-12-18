# Context Menu Vanish Bug — Root Cause Analysis

## Summary

Right-clicking the Dynamic Island opens a `QQC2.Menu` (`ctxMenu`) that either vanishes immediately on KWin Wayland or collapses the island out from under the cursor before the user can click an item.

## Exact Root Causes in `qml/Island.qml`

### 1. Separate Wayland popup surface from a `LayerOverlay` window with `KeyboardInteractivityNone`
- **`qml/Island.qml:49`**: `LayerShell.Window.layer: LayerShell.Window.LayerOverlay`
- **`qml/Island.qml:55`**: `LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone`
- **`qml/Island.qml:373-422`**: `QQC2.Menu { id: ctxMenu ... }` (with nested `QQC2.Menu` submenus for Dashboard, Shape Style, and Theme)

`QQC2.Menu` creates a **separate native popup surface** (`xdg_popup`). On Wayland/KWin, an `xdg_popup` grab requires a parent surface with keyboard focus/interactivity and a valid input grab serial from the compositor. Because the island uses `LayerOverlay` with `KeyboardInteractivityNone`, it can never hold focus, and invoking `ctxMenu.popup()` with no explicit position or valid grab serial causes KWin to reject or immediately dismiss the popup surface. Nested submenus compound this by chaining additional `xdg_popup` surfaces.

### 2. `shellHover` / `collapseTimer` treats moving into the popup as hover-out
- **`qml/Island.qml:150-159`**: `collapseTimer` (380 ms) sets `win.expanded = false` whenever `!win.pinnedOpen && !shellHover.hovered`.
- **`qml/Island.qml:196-208`**: `shellHover` (`HoverHandler` on `shellRoot`) restarts `collapseTimer` on `hovered === false` whenever `!win.pinnedOpen`.

Because `QQC2.Menu` lives on a separate Wayland surface outside `shellRoot`, opening the menu or moving the pointer into it triggers a hover-out event on `shellHover`. Within 380 ms, `collapseTimer` fires and shrinks/collapses the island while the menu is open. (Additionally, `Island`'s window height is sized strictly to the pill/card height — lines 45-46 — so a separate popup also had nowhere inside the window to render.)

### 3. Opening press/release timing on `TapHandler`
- **`qml/Island.qml:237-242`**:
  ```qml
  TapHandler {
      acceptedButtons: Qt.RightButton
      onTapped: (eventPoint) => {
          ctxMenu.popup();
      }
  }
  ```

`TapHandler.onTapped` fires on button **release**, after the compositor's button-press serial has aged or been consumed. On Wayland, popup grabs must be tied to the triggering press serial (or replaced entirely with an in-scene overlay). Conversely, if a menu opens on press, the trailing mouse-release event from the same right-click can immediately activate or dismiss an item under the pointer unless guarded by a brief arming delay (`armTimer` / `justOpened`).

## Fix

Replace `QQC2.Menu` with an **in-scene QML overlay** (`qml/IslandContextMenu.qml`):
- Renders entirely inside the existing island scene (no `xdg_popup`, no separate Wayland surface).
- Supports smooth **hover-with-intent submenus** so the parent stays open while the pointer crosses the gap into a submenu.
- Uses a brief `armTimer` / `justOpened` flag so the mouse-release following the opening right-click cannot accidentally activate or dismiss items.
- Dismisses on `Escape`, backdrop click, or selecting an item (which emits/applies immediately).
- Coordinator wiring in `qml/Island.qml` should pause `collapseTimer` / keep `win.expanded` while `menu.visible` is true, and expand the layer-shell surface bounds while the menu is open (plus temporarily allow `KeyboardInteractivityOnDemand` while open if Escape key capture is desired).
