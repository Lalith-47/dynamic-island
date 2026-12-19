import QtQuick
import QtTest
import "../qml"

Item {
    id: host
    width: 640
    height: 480

    IslandContextMenu {
        id: menu
        lyricsCacheCount: 12
        lyricsCacheMb: 1.5
    }

    SignalSpy { id: themeSpy; target: menu; signalName: "themeSelected" }
    SignalSpy { id: transparencySpy; target: menu; signalName: "transparencySelected" }
    SignalSpy { id: dashboardSpy; target: menu; signalName: "dashboardSelected" }
    SignalSpy { id: shapeSpy; target: menu; signalName: "shapeStyleSelected" }
    SignalSpy { id: closedSpy; target: menu; signalName: "closed" }

    TestCase {
        name: "IslandContextMenuSmokeTest"
        when: windowShown

        function init() {
            menu.closeMenu();
            menu.themeId = "obsidian";
            menu.bgOpacity = 0.96;
            menu.shapeStyle = "pill";
            menu.activePage = 0;
            menu.pinnedOpen = false;
            menu.showCollapsedLyrics = false;
            themeSpy.clear();
            transparencySpy.clear();
            dashboardSpy.clear();
            shapeSpy.clear();
            closedSpy.clear();
        }

        function test_openPersistsAndJustOpenedArms() {
            menu.openMenu(20, 20);
            compare(menu.visible, true);
            compare(menu.justOpened, true);

            // Wait past armTimer (160 ms); menu must remain visible (no popup vanish).
            wait(250);
            compare(menu.visible, true);
            compare(menu.justOpened, false);
        }

        function test_allSectionLabelsPresent() {
            menu.openMenu(20, 20);
            wait(200);

            const requiredNames = [
                "itemHideIsland",
                "itemPinToggle",
                "itemDashboard",
                "itemShapeStyle",
                "itemTheme",
                "itemTransparency",
                "itemCollapsedLyrics",
                "itemFocusTimer",
                "itemClearLyricsCache",
                "itemSettings"
            ];
            for (let i = 0; i < requiredNames.length; ++i) {
                const item = findChild(menu, requiredNames[i]);
                verify(item !== null, "Missing menu item: " + requiredNames[i]);
            }

            // Verify lyrics cache label includes count and MB.
            const cacheItem = findChild(menu, "itemClearLyricsCache");
            verify(cacheItem.label.indexOf("12") !== -1, "Cache count missing");
            verify(cacheItem.label.indexOf("1.5 MB") !== -1, "Cache MB missing");

            // Verify submenu counts & labels (AI Services hidden when inactive, Performance Strip removed).
            compare(menu.dashboardItems.length, 4);
            compare(menu.shapeItems.length, 3);
            compare(menu.themeItems.length, 8);
            compare(menu.transparencyItems.length, 5);
            compare(menu.focusItems.length, 4);

            const dashLabels = menu.dashboardItems.map(i => i.label);
            verify(dashLabels.indexOf("Media") !== -1);
            verify(dashLabels.indexOf("Calendar") !== -1);
            verify(dashLabels.indexOf("Weather") !== -1);
            verify(dashLabels.indexOf("Hardware") !== -1);
            verify(dashLabels.indexOf("Performance Strip") === -1);
            verify(dashLabels.indexOf("AI Services") === -1);

            menu.aiSectionVisible = true;
            compare(menu.dashboardItems.length, 5);
            verify(menu.dashboardItems.map(i => i.label).indexOf("AI Services") !== -1);
            menu.aiSectionVisible = false;

            const shapeLabels = menu.shapeItems.map(i => i.label);
            verify(shapeLabels.indexOf("Pill") !== -1);
            verify(shapeLabels.indexOf("Notch") !== -1);
            verify(shapeLabels.indexOf("Plasma") !== -1);

            const transLabels = menu.transparencyItems.map(i => i.label);
            verify(transLabels.indexOf("100%") !== -1);
            verify(transLabels.indexOf("96%") !== -1);
            verify(transLabels.indexOf("85%") !== -1);
            verify(transLabels.indexOf("72%") !== -1);
            verify(transLabels.indexOf("60%") !== -1);

            const focusLabels = menu.focusItems.map(i => i.label);
            verify(focusLabels.indexOf("Pomodoro 25m") !== -1);
            verify(focusLabels.indexOf("50m") !== -1);
            verify(focusLabels.indexOf("5m") !== -1);
            verify(focusLabels.indexOf("Stop") !== -1);
        }

        function test_switchThemeAndTransparency() {
            // Switch theme to Nord via submenu.
            menu.openMenu(20, 20);
            wait(200);
            menu.openSubmenuNow("theme", 100);
            wait(50);
            const nordItem = findChild(menu, "subItem_theme_nord");
            verify(nordItem !== null, "Missing nord submenu item");
            menu.activateSubmenuItem("nord");

            compare(menu.themeId, "nord");
            compare(themeSpy.count, 1);
            compare(themeSpy.signalArguments[0][0], "nord");
            compare(menu.visible, false);
            compare(closedSpy.count, 1);

            // Switch transparency to 72% via submenu.
            menu.openMenu(20, 20);
            wait(200);
            menu.openSubmenuNow("transparency", 130);
            wait(50);
            const transItem = findChild(menu, "subItem_transparency_0.72");
            verify(transItem !== null, "Missing 72% transparency submenu item");
            menu.activateSubmenuItem(0.72);

            fuzzyCompare(menu.bgOpacity, 0.72, 0.001);
            compare(transparencySpy.count, 1);
            fuzzyCompare(transparencySpy.signalArguments[0][0], 0.72, 0.001);
            compare(menu.visible, false);
        }

        function test_escapeClosesMenu() {
            menu.openMenu(20, 20);
            wait(200);
            verify(menu.visible);

            keyClick(Qt.Key_Escape);
            compare(menu.visible, false);
            compare(closedSpy.count, 1);
        }

        function test_backdropClickClosesMenu() {
            menu.openMenu(20, 20);
            wait(200);
            verify(menu.visible);

            mouseClick(menu, host.width - 10, host.height - 10, Qt.LeftButton);
            compare(menu.visible, false);
            compare(closedSpy.count, 1);
        }
    }
}
