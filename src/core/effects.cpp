// effects.cpp - flicker and sparks. See effects.h.
#include "effects.h"

float hash01(unsigned int n) {
    // Mixes the bits of n so that neighbouring integers give unrelated results.
    n ^= n >> 16;  n *= 0x7feb352dU;
    n ^= n >> 15;  n *= 0x846ca68bU;
    n ^= n >> 16;
    return (float)(n & 0xFFFFFFu) / 16777216.0f;       // 24 bits -> [0, 1)
}

float flickerPower(float t) {
    if (t < 0.0f || t >= FLICKER_DURATION) return 1.0f;

    // Time is cut into 1/16 s slots. In each slot the light is either steady or dipping,
    // decided by a hash of the slot number (so it looks random but is repeatable).
    unsigned int slot = (unsigned int)(t * 16.0f);
    float chanceOfDip = 0.65f * (1.0f - t / FLICKER_DURATION);     // fewer and fewer dips
    float p = 1.0f;
    if (hash01(slot * 2654435761u + 17u) < chanceOfDip)
        p = 0.05f + 0.30f * hash01(slot + 991u);                   // dip to 5..35 % brightness

    // Blend smoothly back to full brightness during the last 0.25 s.
    float tail = (FLICKER_DURATION - t) / 0.25f;                   // 1 or more until the last 0.25 s
    if (tail < 1.0f) p = p + (1.0f - p) * (1.0f - tail);
    return p;
}

Spark sparkAt(Vec3 origin, Vec3 normal, int seed, int k, float time) {
    unsigned int id = (unsigned int)seed * 64u + (unsigned int)k * 7u + 1u;
    float h1 = hash01(id), h2 = hash01(id + 101u), h3 = hash01(id + 202u), h4 = hash01(id + 303u);

    // Age of the spark: 0 = just born, 1 = gone. The random start offset (h1) spreads
    // the sparks out in time; 1.6 cycles per second gives a lifetime of about 0.6 s.
    float cycles = time * 1.6f + h1;
    float life = cycles - std::floor(cycles);

    // Direction: mostly away from the mirror face, spread sideways and a little upwards.
    Vec3 up = { 0.0f, 1.0f, 0.0f };
    Vec3 side = cross(up, normal);
    side = (length(side) < 1e-3f) ? Vec3{ 1.0f, 0.0f, 0.0f } : normalize(side);
    Vec3 dir = normalize(normal * 0.7f + side * ((h2 - 0.5f) * 1.6f) + up * (h3 * 0.9f - 0.2f));

    float reach = 0.25f + 0.35f * h4;                              // how far (metres) it flies over its whole life
    Spark s;
    s.pos    = origin + dir * (reach * life) + Vec3{ 0.0f, -0.35f * life * life, 0.0f };  // pulled down a little by gravity
    s.radius = 0.012f + 0.030f * (1.0f - life);                    // shrinks as it ages
    s.alpha  = 1.0f - life;                                        // fades out
    return s;
}
