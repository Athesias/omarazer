.pragma library

// The 13 colors the mouse shows for a lighting setting, for the drawing.
// Spectrum and wave animate in the drawing instead (rainbow: true).
function preview(lighting, accent) {
    if (!lighting)
        return { colors: [], rainbow: false }
    const mode = lighting.mode
    const all = c => Array(13).fill(c)
    if (mode === "static") return { colors: all(lighting.color), rainbow: false }
    if (mode === "accent") return { colors: all(String(accent)), rainbow: false }
    if (mode === "off") return { colors: all("#1c1c20"), rainbow: false }
    if (mode === "zones") {
        const z = lighting.zones || {}
        const colors = [z.wheel, z.logo]
        for (let i = 0; i < 11; ++i) colors.push(z.underglow)
        return { colors: colors, rainbow: false }
    }
    if (mode === "custom") return { colors: lighting.leds || [], rainbow: false }
    return { colors: [], rainbow: true }
}

function copy(value) {
    return JSON.parse(JSON.stringify(value))
}
