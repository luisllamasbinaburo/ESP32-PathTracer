// Copyright 2026 Luis Llamas. SPDX-License-Identifier: Apache-2.0
#pragma once
#include "Engine.h"
namespace demo {
struct Scene : Controls {
    struct Sum {
        uint16_t r, g, b;
    };
    Buffer<Sum, 120 * 68> history;
    int pass = 0, style = 0, lamp = 0;
    float cx = 0, cy = 0;
    bool moving = false;
    uint32_t frame = 0;
    bool begin() { return history.alloc(); }
    void action() {
        lamp = (lamp + 1) % 3;
        pass = 0;
    }
    void mode() {
        style = (style + 1) % 3;
        pass = 0;
    }
    void step(int) {
        ++frame;
        moving = fabsf(lean - cx) > .04f || fabsf(pitch - cy) > .04f;
        if (moving) {
            cx = lean;
            cy = pitch;
            pass = 0;
        } else
            pass = min(1024, pass + 1);
    }
    struct Ray {
        Vec o, d;
    };
    struct Hit {
        float t = 1000;
        Vec n, color;
        int material = 0;
        bool inside = false;
        void plane(float dist, float speed, Vec normal, Vec tint) {
            if (speed < -.00001f) {
                float a = dist / speed;
                if (a > .0001f && a < t) {
                    t = a;
                    n = normal;
                    color = tint;
                }
            }
        }
    };
    static bool ball(const Ray &r, Vec center, float radius, float &t) {
        Vec oc = r.o - center;
        float b = oc.dot(r.d), d = b * b - oc.dot(oc) + radius * radius;
        if (d <= 0)
            return false;
        float root = sqrtf(d), q = -b - root;
        if (q < .001f)
            q = -b + root;
        if (q < .001f || q >= t)
            return false;
        t = q;
        return true;
    }
    static constexpr Vec leftBall{-.63f, .51f, 1.14f}, rightBall{.55f, .42f, .57f};
    static constexpr Vec white{.76f, .76f, .74f};
    Hit hit(Ray r) const {
        Hit h;
        h.plane(-1.48f - r.o.x, r.d.x, {1, 0, 0}, {.04f, .6f, .68f});
        h.plane(r.o.x - 1.48f, -r.d.x, {-1, 0, 0}, {.86f, .09f, .046f});
        h.plane(r.o.z - 2.4f, -r.d.z, {0, 0, -1}, white);
        h.plane(-r.o.y, r.d.y, {0, 1, 0}, white);
        h.plane(r.o.y - 2, -r.d.y, {0, -1, 0}, white);
        if (h.n.y > 0) {
            Vec p = r.o + r.d * h.t;
            if ((int(floorf(p.x * 3)) + int(floorf(p.z * 3))) & 1)
                h.color = {.33f, .34f, .39f};
        }
        if (ball(r, leftBall, .51f, h.t)) {
            h.n = (r.o + r.d * h.t - leftBall) * (1 / .51f);
            h.material = style == 2 ? 0 : 1;
            h.color = {.99f, .72f, .28f};
        }
        if (ball(r, rightBall, .42f, h.t)) {
            h.n = (r.o + r.d * h.t - rightBall) * (1 / .42f);
            h.material = style == 1 ? 1 : 2;
            h.color = {.89f, .96f, .99f};
        }
        if (h.n.dot(r.d) > 0) {
            h.n = h.n * (-1);
            h.inside = true;
        }
        return h;
    }
    Vec trace(Ray r, Rng &rng, int depth) const {
        Vec light{lamp == 0 ? 0.f : lamp == 1 ? -.82f : .82f, 1.992f, 1.08f};
        Vec result{}, weight{1, 1, 1};
        bool specular = true;
        for (int j = 0; j < depth; j++) {
            Hit h = hit(r);
            Vec p = r.o + r.d * h.t;
            if (h.t >= 999 || p.z < -.4f) {
                return result + weight * Vec{.055f, .082f, .15f};
            }
            if (p.y > 1.999f && fabsf(p.x - light.x) < .49f && fabsf(p.z - light.z) < .35f && specular)
                return result + weight * 12;
            weight = weight * h.color;
            float cosine = -r.d.dot(h.n);
            Vec reflection = r.d + h.n * (2 * cosine);
            specular = h.material != 0;
            if (h.material == 0) {
                // Next-event estimation samples the rectangular emitter once per diffuse bounce.
                Vec l = light + Vec{(rng.unit() - .5f) * .98f, 0, (rng.unit() - .5f) * .7f} - p;
                float d2 = l.dot(l), len = sqrtf(d2);
                l = l * (1 / max(.0001f, len));
                float flux = h.n.dot(l) * l.y;
                Ray shadow{p + h.n * .002f, l};
                if (flux > 0 && !ball(shadow, leftBall, .51f, len) && !ball(shadow, rightBall, .42f, len))
                    result = result + weight * (flux * 2.62f / max(.05f, d2));
                float a = rng.unit() * tau, v = rng.unit() * 2 - 1, w = sqrtf(max(0.f, 1 - v * v));
                r.d = (h.n + Vec{w * cosf(a), v, w * sinf(a)}).norm();
            } else if (h.material == 1)
                r.d = reflection;
            else {
                // Snell refraction, total internal reflection and Schlick reflectance.
                float eta = h.inside ? 1.5f : 1 / 1.5f;
                float k = 1 - eta * eta * (1 - cosine * cosine), u = 1 - cosine;
                if (k <= 0 || rng.unit() < .04f + .96f * u * u * u * u * u)
                    r.d = reflection;
                else
                    r.d = r.d * eta + h.n * (eta * cosine - sqrtf(k));
            }
            r.o = p + r.d * .002f;
        }
        return result;
    }
    void draw(Canvas c) {
        Vec eye{cx * .95f, 1.02f + cy * .58f, -2.36f};
        Vec dir = (Vec{0, .86f, 1} - eye).norm();
        Vec side = Vec{0, 1, 0}.cross(dir).norm(), up = dir.cross(side);
        int stride = moving ? 4 : 2;
        for (int y = 0; y < 135; y += stride)
            for (int x = c.lo; x < c.hi; x += stride) {
                int id = (y / 2) * 120 + x / 2;
                Rng rng{hash32(frame * 24123u + id) | 1u};
                float dx = (x + stride * rng.unit() - 120) / 203, dy = (67 - y - stride * rng.unit()) / 203;
                Vec sample = trace({eye, (dir + side * dx + up * dy).norm()}, rng, moving ? 3 : 6);
                auto &sum = history[id];
                if (pass <= 1)
                    sum = {};
                if (pass < 1024) {
                    sum.r += uint16_t(clip(sample.x * 26, 0, 63) + .5f);
                    sum.g += uint16_t(clip(sample.y * 26, 0, 63) + .5f);
                    sum.b += uint16_t(clip(sample.z * 26, 0, 63) + .5f);
                }
                float scale = 1.f / (26 * limit(pass, 1, 1023));
                auto encode = [scale](int q) {
                    float a = q * scale;
                    return int(301 * sqrtf(a / (a + .57f)));
                };
                c.box(x, y, stride, stride, rgb(encode(sum.r), encode(sum.g), encode(sum.b)));
            }
        char msg[32];
        snprintf(msg, sizeof msg, "%04d SPP", min(pass, 1023));
        c.tag(4, 4, moving ? "PREVIEW" : msg, rgb(126, 255, 220));
    }
    bool valid() const { return pass >= 0 && pass <= 1024; }
};
} // namespace demo
