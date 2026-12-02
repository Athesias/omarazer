#pragma once

// Commands that need no window: omarazer status, apply, profile, dpi,
// lighting, theme-sync, skill install. Returns -1 when the arguments ask for
// the window instead.
int runCli(int argc, char *argv[]);
