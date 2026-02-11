import QtQuick

QtObject {
    property string themeName: "ember"

    readonly property bool isMonoDark: themeName === "mono-dark"
    readonly property bool isMonoLight: themeName === "mono-light"

    property color bgStart: isMonoDark ? "#070707" : isMonoLight ? "#f5f5f5" : themeName === "ocean" ? "#0a1926" : themeName === "forest" ? "#0d1a14" : themeName === "sunset" ? "#1b1016" : themeName === "slate" ? "#111722" : themeName === "midnight" ? "#090f1d" : themeName === "sand" ? "#1a1712" : themeName === "orchard" ? "#151016" : themeName === "cobalt" ? "#0b1227" : "#0f131a"
    property color bgEnd: isMonoDark ? "#0d0d0d" : isMonoLight ? "#ffffff" : themeName === "ocean" ? "#122537" : themeName === "forest" ? "#16261e" : themeName === "sunset" ? "#2a1824" : themeName === "slate" ? "#1d2536" : themeName === "midnight" ? "#131d33" : themeName === "sand" ? "#2a241a" : themeName === "orchard" ? "#251928" : themeName === "cobalt" ? "#172042" : "#192436"
    property color panel: isMonoDark ? "#131313" : isMonoLight ? "#ffffff" : themeName === "ocean" ? "#152a3d" : themeName === "forest" ? "#1a2b23" : themeName === "sunset" ? "#2a1f2e" : themeName === "slate" ? "#1e2739" : themeName === "midnight" ? "#161f35" : themeName === "sand" ? "#2b261e" : themeName === "orchard" ? "#241b2a" : themeName === "cobalt" ? "#1b244b" : "#202b3d"
    property color panelAlt: isMonoDark ? "#1a1a1a" : isMonoLight ? "#f3f3f3" : themeName === "ocean" ? "#1a3349" : themeName === "forest" ? "#1f3529" : themeName === "sunset" ? "#312434" : themeName === "slate" ? "#263149" : themeName === "midnight" ? "#1c2942" : themeName === "sand" ? "#332d24" : themeName === "orchard" ? "#2d2233" : themeName === "cobalt" ? "#222e58" : "#253247"
    property color panelBorder: isMonoDark ? "#2b2b2b" : isMonoLight ? "#dbdbdb" : themeName === "ocean" ? "#274862" : themeName === "forest" ? "#2a4333" : themeName === "sunset" ? "#3d2b3d" : themeName === "slate" ? "#33415a" : themeName === "midnight" ? "#263652" : themeName === "sand" ? "#3f382d" : themeName === "orchard" ? "#3a2a3d" : themeName === "cobalt" ? "#2d3d70" : "#324159"

    property color textPrimary: isMonoLight ? "#101114" : "#f5f7fc"
    property color textSecondary: isMonoDark ? "#dddddd" : isMonoLight ? "#2f3138" : "#d7e0f3"
    property color textMuted: isMonoDark ? "#bdbdbd" : isMonoLight ? "#636670" : "#aeb9cd"
    property color textOnAccent: isMonoLight ? "#ffffff" : "#11131a"

    property color accent: isMonoDark ? "#f1f1f1" : isMonoLight ? "#101114" : themeName === "ocean" ? "#43bbff" : themeName === "forest" ? "#69d998" : themeName === "sunset" ? "#ff7d66" : themeName === "slate" ? "#84a3ff" : themeName === "midnight" ? "#7f95ff" : themeName === "sand" ? "#e4ac57" : themeName === "orchard" ? "#ff74b0" : themeName === "cobalt" ? "#6281ff" : "#eea44c"
    property color accentSoft: isMonoDark ? "#2e2e2e" : isMonoLight ? "#e9eaee" : themeName === "ocean" ? "#163f5c" : themeName === "forest" ? "#1f4731" : themeName === "sunset" ? "#4b2b3a" : themeName === "slate" ? "#324168" : themeName === "midnight" ? "#2b3d68" : themeName === "sand" ? "#4b3924" : themeName === "orchard" ? "#4f2a43" : themeName === "cobalt" ? "#2f3d73" : "#3a3f50"

    property color success: isMonoDark ? "#d8d8d8" : isMonoLight ? "#2a2d33" : themeName === "ocean" ? "#4fd4bc" : themeName === "forest" ? "#63cf7f" : themeName === "sunset" ? "#ffa07d" : themeName === "slate" ? "#7fc8ff" : themeName === "midnight" ? "#76d0ff" : themeName === "sand" ? "#7dc49c" : themeName === "orchard" ? "#8ad7b3" : themeName === "cobalt" ? "#8abcff" : "#5ac789"
    property color warning: isMonoDark ? "#ededed" : isMonoLight ? "#32343a" : themeName === "ocean" ? "#ffc06a" : themeName === "forest" ? "#f6c983" : themeName === "sunset" ? "#ffc77d" : themeName === "slate" ? "#ffc972" : themeName === "midnight" ? "#ffc07a" : themeName === "sand" ? "#f2c887" : themeName === "orchard" ? "#ffba88" : themeName === "cobalt" ? "#ffc684" : "#ffc06a"
    property color danger: isMonoDark ? "#f1c2c2" : isMonoLight ? "#b73030" : "#ff8d8d"

    property color overlaySoft: isMonoLight ? "#22081017" : "#33151c2a"
    property color divider: isMonoLight ? "#dde1ea" : "#3a465f"
}
