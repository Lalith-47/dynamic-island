pragma Singleton
import QtQuick

QtObject {
    id: theme

    // ---------- user-configured properties (wired from IslandConfig) ----------
    property string themeId: "obsidian"
    property string shapeStyle: "pill"          // "pill" | "notch" | "plasma"
    property real uiScale: 1.0                  // 0.8 .. 1.5
    property real fontScale: 1.0                // 0.8 .. 2.0
    property string fontFamily: ""              // "" -> system default font

    property int clock24Hour: -1                // -1 auto (locale), 0 = 12h, 1 = 24h
    property bool clockShowSeconds: false
    property string datePattern: ""             // "" -> locale short date

    property string animationStyle: "default"   // "smooth" | "default" | "bouncy" | "snappy"
    property real animationSpeed: 1.0           // 0.5 .. 2.0 (0 = instant / reduced motion)

    // Optional #RRGGBBAA / #RRGGBB overrides (empty string = theme default)
    property string customBgTop: ""
    property string customBgBottom: ""
    property string customTextPrimary: ""
    property string customTextSecondary: ""
    property string customAccent: ""

    // ---------- clamped scale factors ----------
    readonly property real effectiveUiScale: Math.max(0.8, Math.min(1.5, uiScale))
    readonly property real effectiveFontScale: Math.max(0.8, Math.min(2.0, fontScale))

    // ---------- built-in themes (DESIGN.md §3, #RRGGBBAA format) ----------
    readonly property var themes: ({
        obsidian: {
            id: "obsidian",
            label: "Obsidian",
            isLight: false,
            bgTop: "#0E0E11F5",
            bgBottom: "#08080AF5",
            surfaceTint: "#FFFFFF12",
            textPrimary: "#FFFFFF",
            textSecondary: "#9B9BA5",
            textMuted: "#7C7C86",
            borderSubtle: "#1E1E22",
            accentDefault: "#4CC9F0",
            danger: "#EF4444",
            warning: "#F59E0B",
            success: "#22C55E",
            shadowColor: "#00000080"
        },
        graphite: {
            id: "graphite",
            label: "Graphite",
            isLight: false,
            bgTop: "#242427F5",
            bgBottom: "#1C1C1EF5",
            surfaceTint: "#FFFFFF12",
            textPrimary: "#FFFFFF",
            textSecondary: "#A8A8AE",
            textMuted: "#86868C",
            borderSubtle: "#323236",
            accentDefault: "#818CF8",
            danger: "#EF4444",
            warning: "#F59E0B",
            success: "#22C55E",
            shadowColor: "#00000080"
        },
        slate: {
            id: "slate",
            label: "Slate",
            isLight: false,
            bgTop: "#171F2CF5",
            bgBottom: "#111721F5",
            surfaceTint: "#FFFFFF12",
            textPrimary: "#E9EEF6",
            textSecondary: "#92A2B8",
            textMuted: "#6E7F96",
            borderSubtle: "#232C3A",
            accentDefault: "#38BDF8",
            danger: "#EF4444",
            warning: "#F59E0B",
            success: "#22C55E",
            shadowColor: "#00000080"
        },
        nord: {
            id: "nord",
            label: "Nord",
            isLight: false,
            bgTop: "#353C4AF5",
            bgBottom: "#2E3440F5",
            surfaceTint: "#FFFFFF12",
            textPrimary: "#ECEFF4",
            textSecondary: "#A7B0C0",
            textMuted: "#8B95A7",
            borderSubtle: "#3B4252",
            accentDefault: "#88C0D0",
            danger: "#EF4444",
            warning: "#F59E0B",
            success: "#22C55E",
            shadowColor: "#00000080"
        },
        evergreen: {
            id: "evergreen",
            label: "Evergreen",
            isLight: false,
            bgTop: "#121E1AF5",
            bgBottom: "#0C1512F5",
            surfaceTint: "#FFFFFF12",
            textPrimary: "#E4F1EA",
            textSecondary: "#8CAE9D",
            textMuted: "#6B8D7D",
            borderSubtle: "#1A2A23",
            accentDefault: "#34D399",
            danger: "#EF4444",
            warning: "#F59E0B",
            success: "#22C55E",
            shadowColor: "#00000080"
        },
        espresso: {
            id: "espresso",
            label: "Espresso",
            isLight: false,
            bgTop: "#221C18F5",
            bgBottom: "#1A1512F5",
            surfaceTint: "#FFFFFF12",
            textPrimary: "#F6EEE7",
            textSecondary: "#B7A395",
            textMuted: "#958173",
            borderSubtle: "#2E2420",
            accentDefault: "#F59E0B",
            danger: "#EF4444",
            warning: "#F59E0B",
            success: "#22C55E",
            shadowColor: "#00000080"
        },
        plum: {
            id: "plum",
            label: "Plum",
            isLight: false,
            bgTop: "#1E1726F5",
            bgBottom: "#16111CF5",
            surfaceTint: "#FFFFFF12",
            textPrimary: "#F1EAF6",
            textSecondary: "#AC9BB9",
            textMuted: "#8B7998",
            borderSubtle: "#281F33",
            accentDefault: "#C084FC",
            danger: "#EF4444",
            warning: "#F59E0B",
            success: "#22C55E",
            shadowColor: "#00000080"
        },
        porcelain: {
            id: "porcelain",
            label: "Porcelain",
            isLight: true,
            bgTop: "#FAFBFDF5",
            bgBottom: "#F5F6F8F5",
            surfaceTint: "#0000000D",
            textPrimary: "#14161A",
            textSecondary: "#5B6270",
            textMuted: "#6F7785",
            borderSubtle: "#D8DBE1",
            accentDefault: "#2563EB",
            danger: "#EF4444",
            warning: "#F59E0B",
            success: "#22C55E",
            shadowColor: "#00000040"
        }
    })

    // ---------- semantic font ramp (base logical px at fontScale = 1.0) ----------
    readonly property var fontRamp: ({
        caption: 11,
        bodySmall: 12,
        body: 13,
        title: 15,
        clockCollapsed: 13,
        display: 28
    })

    // ---------- animation presets (DESIGN.md §6) ----------
    readonly property var animationPresets: ({
        smooth: { type: Easing.OutCubic, overshoot: 0.0, duration: 320 },
        "default": { type: Easing.OutCubic, overshoot: 1.04, duration: 280 },
        bouncy: { type: Easing.OutBack, overshoot: 1.12, duration: 340 },
        snappy: { type: Easing.OutQuint, overshoot: 0.0, duration: 180 }
    })

    // ---------- active resolved palette ----------
    readonly property var activeTheme: themeForId(themeId)
    readonly property bool isLight: activeTheme.isLight
    readonly property color bgTop: resolveColor(customBgTop, resolveColor(activeTheme.bgTop, "#0F0F13"))
    readonly property color bgBottom: resolveColor(customBgBottom, resolveColor(activeTheme.bgBottom, "#070709"))
    readonly property color surfaceTint: resolveColor(activeTheme.surfaceTint, Qt.rgba(1, 1, 1, 0.08))
    readonly property color textPrimary: resolveColor(customTextPrimary, resolveColor(activeTheme.textPrimary, "#F5F5F7"))
    readonly property color textSecondary: resolveColor(customTextSecondary, resolveColor(activeTheme.textSecondary, "#A1A1AA"))
    readonly property color textMuted: resolveColor(activeTheme.textMuted, "#71717A")
    readonly property color accentDefault: resolveColor(customAccent, resolveColor(activeTheme.accentDefault, "#60A5FA"))
    readonly property color danger: resolveColor(activeTheme.danger, "#EF4444")
    readonly property color warning: resolveColor(activeTheme.warning, "#F59E0B")
    readonly property color success: resolveColor(activeTheme.success, "#22C55E")
    readonly property color shadowColor: resolveColor(activeTheme.shadowColor, Qt.rgba(0, 0, 0, 0.5))

    // ---------- theme & color helpers ----------
    function themeForId(id) {
        if (id && themes.hasOwnProperty(id)) {
            return themes[id];
        }
        return themes.obsidian;
    }

    // Accepts #RGB, #RRGGBB, or #RRGGBBAA (CSS order as used in DESIGN.md).
    function resolveColor(hexOrEmpty, fallback) {
        if (typeof hexOrEmpty !== "string") {
            return fallback;
        }
        const trimmed = hexOrEmpty.trim();
        if (trimmed === "" || trimmed[0] !== "#") {
            return fallback;
        }
        const hex = trimmed.slice(1);
        if (!/^[0-9a-fA-F]+$/.test(hex)) {
            return fallback;
        }
        if (hex.length === 3) {
            const r = parseInt(hex[0] + hex[0], 16) / 255.0;
            const g = parseInt(hex[1] + hex[1], 16) / 255.0;
            const b = parseInt(hex[2] + hex[2], 16) / 255.0;
            return Qt.rgba(r, g, b, 1.0);
        }
        if (hex.length === 6) {
            const r = parseInt(hex.slice(0, 2), 16) / 255.0;
            const g = parseInt(hex.slice(2, 4), 16) / 255.0;
            const b = parseInt(hex.slice(4, 6), 16) / 255.0;
            return Qt.rgba(r, g, b, 1.0);
        }
        if (hex.length === 8) {
            const r = parseInt(hex.slice(0, 2), 16) / 255.0;
            const g = parseInt(hex.slice(2, 4), 16) / 255.0;
            const b = parseInt(hex.slice(4, 6), 16) / 255.0;
            const a = parseInt(hex.slice(6, 8), 16) / 255.0;
            return Qt.rgba(r, g, b, a);
        }
        return fallback;
    }

    // ---------- independent scaling helpers ----------
    // Spacing/geometry helper: scaled ONLY by uiScale.
    function s(px) {
        return Math.round(px * effectiveUiScale);
    }

    // Semantic font size helper: scaled ONLY by fontScale.
    function fontSize(role) {
        const base = (role && fontRamp.hasOwnProperty(role)) ? fontRamp[role] : fontRamp.body;
        return Math.round(base * effectiveFontScale);
    }

    // ---------- shape style helpers (DESIGN.md §2) ----------
    function cornerRadiusTop(expanded, itemHeight) {
        const style = shapeStyle || "pill";
        if (style === "notch") {
            return 0;
        }
        if (style === "plasma") {
            return expanded ? s(20) : s(14);
        }
        // pill
        if (expanded) {
            return s(24);
        }
        const h = (itemHeight !== undefined && itemHeight > 0) ? itemHeight : s(34);
        return Math.round(h / 2);
    }

    function cornerRadiusBottom(expanded, itemHeight) {
        const style = shapeStyle || "pill";
        if (style === "notch") {
            return expanded ? s(22) : s(18);
        }
        if (style === "plasma") {
            return expanded ? s(20) : s(14);
        }
        // pill
        if (expanded) {
            return s(24);
        }
        const h = (itemHeight !== undefined && itemHeight > 0) ? itemHeight : s(34);
        return Math.round(h / 2);
    }

    function earRadius(expanded) {
        const style = shapeStyle || "pill";
        if (style === "notch") {
            return s(10);
        }
        return 0;
    }

    function defaultTopGap(style) {
        const st = style !== undefined ? style : (shapeStyle || "pill");
        if (st === "notch") {
            return 0;
        }
        if (st === "plasma") {
            return s(6);
        }
        return s(8);
    }

    // ---------- clock / date helpers ----------
    function formatTime(date) {
        const d = date ? date : new Date();
        const showSec = clockShowSeconds === true;
        if (clock24Hour === 1) {
            return Qt.formatTime(d, showSec ? "HH:mm:ss" : "HH:mm");
        }
        if (clock24Hour === 0) {
            return Qt.formatTime(d, showSec ? "h:mm:ss AP" : "h:mm AP");
        }
        // Auto: follow locale 12h/24h convention
        const loc = Qt.locale();
        const fmt = loc.timeFormat(Locale.ShortFormat);
        const is12h = fmt.indexOf("AP") >= 0 || fmt.indexOf("ap") >= 0 || fmt.indexOf("A") >= 0;
        if (is12h) {
            return Qt.formatTime(d, showSec ? "h:mm:ss AP" : "h:mm AP");
        }
        return Qt.formatTime(d, showSec ? "HH:mm:ss" : "HH:mm");
    }

    function formatDate(date) {
        const d = date ? date : new Date();
        if (datePattern && datePattern.trim() !== "") {
            return Qt.formatDate(d, datePattern.trim());
        }
        return Qt.formatDate(d, Qt.locale(), Locale.ShortFormat);
    }

    // ---------- animation helpers ----------
    function easingFor(style) {
        const key = (style !== undefined && style !== "") ? style : (animationStyle || "default");
        if (animationPresets.hasOwnProperty(key)) {
            return animationPresets[key];
        }
        return animationPresets["default"];
    }

    function durationFor(baseMs) {
        if (animationSpeed <= 0) {
            return 0;
        }
        const clamped = Math.max(0.5, Math.min(2.0, animationSpeed));
        const ms = (baseMs !== undefined && baseMs > 0) ? baseMs : easingFor(animationStyle).duration;
        return Math.max(1, Math.round(ms / clamped));
    }
}
