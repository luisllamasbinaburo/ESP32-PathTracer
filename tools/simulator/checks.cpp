// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <iostream>
using namespace demo;
#define CHECK(test)                                                                                          \
    do {                                                                                                     \
        if (!(test)) {                                                                                       \
            std::cerr << "Failed at " << __LINE__ << ": " << #test << "\n";                                  \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)
int main() {
    Scene g;
    CHECK(g.begin());
    static Color pixels[W * H];
    float t = 100;
    CHECK(Scene::ball({{0, 0, -3}, {0, 0, 1}}, {0, 0, 0}, 1, t));
    CHECK(fabsf(t - 2) < .0001f);
    for (int k = 0; k < 10; k++) {
        g.step(25);
        g.draw({pixels, 0, W});
    }
    CHECK(g.pass == 10);
    g.tilt(.6f, .2f);
    g.step(25);
    CHECK(g.moving && g.pass == 0);
    g.step(25);
    CHECK(g.pass == 1);
    g.action();
    CHECK(g.pass == 0);
    g.mode();
    CHECK(g.style == 1);
    std::cout << "PathTracer checks passed\n";
}
