.pragma library

// The mouse's own rainbow, as Cycle::rainbow() in cycle.cpp has it.
const rainbow = ["#ff0000", "#ffff00", "#00ff00", "#00ffff", "#0000ff", "#ff00ff"]

// What the mouse shows for a lighting setting, for the drawing: 13 colors
// in matrix order (the logo, the scroll wheel, then the underglow left to
// right), or for spectrum and wave a cycle the drawing animates with
// cycleColor().
function preview(lighting, theme) {
    if (!lighting)
        return { colors: [], cycle: null }
    const mode = lighting.mode
    const all = c => Array(13).fill(c)
    if (mode === "static") return { colors: all(lighting.color), cycle: null }
    if (mode === "theme") {
        // Reading the palette first makes the drawing follow theme changes.
        void theme.accent, theme.palette, theme.gradient
        return { colors: theme.ledColors(lighting.themeStyle || "accent", lighting.vivid !== false, 13), cycle: null }
    }
    if (mode === "off") return { colors: all(String(theme.darkest)), cycle: null }
    if (mode === "zones") {
        const z = lighting.zones || {}
        const colors = [z.logo, z.wheel]
        for (let i = 0; i < 11; ++i) colors.push(z.underglow)
        return { colors: colors, cycle: null }
    }
    if (mode === "custom") return { colors: lighting.leds || [], cycle: null }
    if (mode === "spectrum" || mode === "wave") {
        const c = lighting[mode] || {}
        const custom = c.source === "custom"
        const cycle = {
            mode: mode,
            colors: custom && c.colors && c.colors.length >= 2 ? c.colors : rainbow,
            seconds: custom ? (c.seconds || 4) : (mode === "wave" ? 4 : 8),
            direction: lighting.waveDirection || 1,
        }
        return { colors: strip(cycle), cycle: cycle }
    }
    return { colors: [], cycle: null }
}


function channels(hex) {
    const s = String(hex)
    return [parseInt(s.substr(1, 2), 16) / 255, parseInt(s.substr(3, 2), 16) / 255, parseInt(s.substr(5, 2), 16) / 255]
}

// The color at a position along the cycle, wrapping around. Matches
// Cycle::at in cycle.cpp.
function at(stops, position) {
    const n = stops.length
    const f = (position - Math.floor(position)) * n
    const k = Math.floor(f) % n
    const t = f - Math.floor(f)
    const a = channels(stops[k]), b = channels(stops[(k + 1) % n])
    return Qt.rgba(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t, 1)
}

// LED i, `seconds` into the cycle. Matches Cycle::frame in cycle.cpp.
function cycleColor(cycle, i, seconds) {
    const phase = seconds / Math.max(0.2, cycle.seconds)
    if (cycle.mode !== "wave")
        return at(cycle.colors, phase)
    const x = i < 2 ? 0.5 : (i - 2) / 10
    return at(cycle.colors, cycle.direction === 2 ? phase + x : phase - x)
}

// The whole cycle spread over 13 LEDs, for a still picture of it.
function strip(cycle) {
    const out = []
    for (let i = 0; i < 13; ++i)
        out.push(at(cycle.colors, i / 13))
    return out
}

// The colors a preset puts on the mouse, for its chip.
function presetPreview(preset, theme) {
    const lighting = copy(preset.values || {})
    lighting.mode = preset.mode
    return preview(lighting, theme)
}

function copy(value) {
    return JSON.parse(JSON.stringify(value))
}
