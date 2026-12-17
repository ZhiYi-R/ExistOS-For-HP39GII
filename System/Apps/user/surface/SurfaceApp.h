#pragma once

class UI_Display;

#define SURFACE_HOME      0
#define SURFACE_CALC      1
#define SURFACE_SHUTDOWN  2

/* Temporary M2 placeholder — replaced by full Standalone SurfaceApp in Milestone 3. */
static inline int RunSurfaceApp(UI_Display *disp) {
    (void)disp;
    return SURFACE_HOME;
}
