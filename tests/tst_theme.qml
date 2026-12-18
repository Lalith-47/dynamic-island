import QtQuick
import QtTest
import DynamicIslandTheme 1.0

TestCase {
    name: "ThemeSmokeTest"

    function init() {
        Theme.uiScale = 1.0
        Theme.fontScale = 1.0
    }

    function test_allEightThemesPresent() {
        const expected = [
            "obsidian",
            "graphite",
            "slate",
            "nord",
            "evergreen",
            "espresso",
            "plum",
            "porcelain"
        ]

        for (let i = 0; i < expected.length; ++i) {
            const id = expected[i]
            const t = Theme.themeForId(id)
            verify(t !== null && t !== undefined, "Theme missing: " + id)
            verify(t.bgTop !== undefined, "bgTop missing for " + id)
            verify(t.bgBottom !== undefined, "bgBottom missing for " + id)
            verify(t.textPrimary !== undefined, "textPrimary missing for " + id)
            verify(t.accentDefault !== undefined, "accentDefault missing for " + id)
        }
    }

    function test_porcelainIsLight() {
        const porcelain = Theme.themeForId("porcelain")
        compare(porcelain.isLight, true)
        compare(Theme.themeForId("obsidian").isLight, false)
    }

    function test_uiScaleIndependentFromFontScale() {
        Theme.uiScale = 1.5
        Theme.fontScale = 1.0
        compare(Theme.s(10), 15)

        const baseBody = Theme.fontSize("body")

        Theme.uiScale = 1.0
        Theme.fontScale = 1.5
        compare(Theme.s(10), 10)
        verify(Theme.fontSize("body") > baseBody, "fontSize('body') should scale with fontScale")
    }
}
