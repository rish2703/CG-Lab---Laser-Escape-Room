// test_effects.cpp - the start-up flicker and the spark effect.
#include "core/effects.h"
#include <cstdio>

static int g_failures = 0;
#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("CHECK FAILED (line %d): %s\n", __LINE__, #cond);    \
            ++g_failures;                                                    \
        }                                                                    \
    } while (0)

static bool near(float a, float b, float eps = 1e-4f) { return std::fabs(a - b) < eps; }

int main() {
    // ---- hash: in [0, 1), repeatable, and not constant
    {
        bool inRange = true;
        float lo = 1.0f, hi = 0.0f;
        for (unsigned int i = 0; i < 1000; ++i) {
            float h = hash01(i);
            if (h < 0.0f || h >= 1.0f) inRange = false;
            if (h < lo) lo = h;
            if (h > hi) hi = h;
        }
        CHECK(inRange);
        CHECK(lo < 0.05f && hi > 0.95f);                // covers the range
        CHECK(near(hash01(42), hash01(42)));
        CHECK(!near(hash01(42), hash01(43)));
    }

    // ---- flicker
    {
        // steady before and after the flicker period
        CHECK(near(flickerPower(FLICKER_DURATION), 1.0f));
        CHECK(near(flickerPower(5.0f), 1.0f));
        CHECK(near(flickerPower(-1.0f), 1.0f));

        // always a valid brightness; it really dips at least a few times; and settles at the end
        float minP = 1.0f;
        int dips = 0;
        bool valid = true;
        for (int i = 0; i < 1400; ++i) {
            float t = i * 0.001f;
            float p = flickerPower(t);
            if (p < 0.0f || p > 1.0f) valid = false;
            if (p < minP) minP = p;
            if (p < 0.5f) ++dips;
        }
        CHECK(valid);
        CHECK(minP < 0.4f);
        CHECK(dips > 100);                              // a clearly visible flicker (more than 0.1 s of it)
        CHECK(flickerPower(FLICKER_DURATION - 0.001f) > 0.95f);   // blends back to full at the end

        // repeatable
        CHECK(near(flickerPower(0.37f), flickerPower(0.37f)));
    }

    // ---- sparks
    {
        Vec3 origin = { 1.0f, 1.2f, -2.0f };
        Vec3 normal = { 0.0f, 0.0f, 1.0f };
        bool inBounds = true, alphaOk = true, radiusOk = true;
        float maxDist = 0.0f;
        for (int k = 0; k < SPARKS_PER_HIT; ++k) {
            for (int i = 0; i < 300; ++i) {
                float time = i * 0.01f;
                Spark s = sparkAt(origin, normal, 3, k, time);
                float d = length(s.pos - origin);
                if (d > maxDist) maxDist = d;
                if (d > 1.0f) inBounds = false;                     // sparks stay close to the hit point
                if (s.alpha < 0.0f || s.alpha > 1.0f) alphaOk = false;
                if (s.radius < 0.005f || s.radius > 0.05f) radiusOk = false;
            }
        }
        CHECK(inBounds);
        CHECK(alphaOk);
        CHECK(radiusOk);
        CHECK(maxDist > 0.1f);                                       // they do fly away

        // a freshly born spark starts at the hit point and is brightest
        bool bornAtOrigin = false;
        for (int i = 0; i < 400 && !bornAtOrigin; ++i) {
            Spark s = sparkAt(origin, normal, 0, 0, i * 0.005f);
            if (s.alpha > 0.99f && length(s.pos - origin) < 0.02f) bornAtOrigin = true;
        }
        CHECK(bornAtOrigin);

        // on average the sparks leave on the side the normal points to
        float side = 0.0f;
        for (int k = 0; k < SPARKS_PER_HIT; ++k)
            side += (sparkAt(origin, normal, 1, k, 0.2f).pos - origin).z;
        CHECK(side > 0.0f);

        // repeatable, and different hits look different
        Spark a = sparkAt(origin, normal, 5, 2, 0.7f), b = sparkAt(origin, normal, 5, 2, 0.7f);
        CHECK(near(a.pos.x, b.pos.x) && near(a.pos.y, b.pos.y) && near(a.pos.z, b.pos.z));
        Spark c = sparkAt(origin, normal, 6, 2, 0.7f);
        CHECK(!near(a.pos.x, c.pos.x) || !near(a.pos.y, c.pos.y));

        // a normal pointing straight up must not break the sideways direction (degenerate cross product)
        Spark u = sparkAt(origin, { 0.0f, 1.0f, 0.0f }, 0, 0, 0.3f);
        CHECK(!std::isnan(u.pos.x) && !std::isnan(u.pos.y) && !std::isnan(u.pos.z));
    }

    std::printf(g_failures == 0 ? "ALL EFFECTS TESTS PASSED\n" : "%d CHECK(S) FAILED\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
