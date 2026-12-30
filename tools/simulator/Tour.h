#pragma once
#include "Scene.h"
inline void tour(demo::Scene &g, int i) {
    if (i >= 36 && i < 54)
        g.tilt((i - 36) * .034f, -.2f);
    if (i == 63)
        g.action();
}
