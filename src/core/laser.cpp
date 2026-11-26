// laser.cpp - laser beam tracing. Algorithm: PLAN.md section 9.4, extended with beam splitters
// and several sensors (LEVEL2_PLAN.md section 3).
//
// Idea: the beam is a set of 2D rays P + t*d. A beam splitter turns one ray into two, so instead
// of a single loop we keep a STACK of rays still to be traced. For every ray we find the NEAREST
// thing it hits (a mirror or splitter, an obstacle, the room wall, or a sensor), record a segment
// up to that point, and then reflect, split or stop.
#include "laser.h"
#include "collision.h"
#include <limits>

namespace {

enum class HitKind { None, Mirror, Block, Wall, Sensor };

// A beam piece that still has to be traced.
struct Ray {
    Vec2  P;                // where it starts
    Vec2  d;                // unit direction
    int   ignore;           // mirror or splitter it just left (avoids re-hitting it at t ~ 0)
    float intensity;        // 1 = full beam, 0.5 after one split, ...
    int   depth;            // how many reflections / splits led to this ray
};

} // namespace

std::vector<LaserSegment> traceLaser(const Emitter& emitter,
                                     const std::vector<Mirror>& mirrors,
                                     const std::vector<Box>& obstacles,
                                     const Room& room,
                                     std::vector<Sensor>& sensors,
                                     int maxBounces,
                                     std::vector<MirrorHit>* hits) {
    std::vector<LaserSegment> segments;
    for (Sensor& s : sensors) s.hit = false;     // always start "not hit"

    const float beamY = emitter.pos.y;           // the beam stays at this height
    const Vec2 roomMin = toXZ(room.bounds.min);
    const Vec2 roomMax = toXZ(room.bounds.max);

    Vec2 d0 = normalize(toXZ(emitter.dir));
    std::vector<Ray> stack;                      // rays still to trace (last in, first out)
    stack.push_back({ toXZ(emitter.pos) + d0 * emitter.muzzle, d0, -1, 1.0f, 0 });

    while (!stack.empty() && (int)segments.size() < MAX_BEAM_SEGMENTS) {
        Ray ray = stack.back();
        stack.pop_back();
        const Vec2 P = ray.P, d = ray.d;

        float   best = std::numeric_limits<float>::infinity();
        HitKind kind = HitKind::None;
        int     hitIndex = -1;                   // which mirror / splitter / sensor was hit
        float   t = 0.0f;

        // 1) Mirrors and splitters: each one is a segment centre +- tangent * width/2.
        for (int i = 0; i < (int)mirrors.size(); ++i) {
            if (i == ray.ignore) continue;       // avoid re-hitting it at t ~ 0
            const Mirror& m = mirrors[i];
            Vec2 c    = toXZ(m.pos);
            Vec2 half = mirrorTangentXZ(m.yawDeg) * (m.width * 0.5f);
            if (raySegment(P, d, c - half, c + half, t) && t < best) {
                best = t; kind = HitKind::Mirror; hitIndex = i;
            }
        }

        // 2) Obstacles (pillar, alcove walls, closed door): blocked where the ray enters.
        for (const Box& b : obstacles) {
            float tIn, tOut;
            if (raySlab2D(P, d, toXZ(b.min), toXZ(b.max), tIn, tOut) && tIn > 1e-4f && tIn < best) {
                best = tIn; kind = HitKind::Block;
            }
        }

        // 3) Room walls: we are inside the room, so the ray always LEAVES it at tExit.
        {
            float tIn, tOut;
            if (raySlab2D(P, d, roomMin, roomMax, tIn, tOut) && tOut < best) {
                best = tOut; kind = HitKind::Wall;
            }
        }

        // 4) Sensors (circles).
        for (int k = 0; k < (int)sensors.size(); ++k) {
            if (rayCircle(P, d, toXZ(sensors[k].pos), sensors[k].radius, t) && t < best) {
                best = t; kind = HitKind::Sensor; hitIndex = k;
            }
        }

        if (kind == HitKind::None) continue;     // cannot happen inside a closed room

        // Record this straight piece of the beam.
        Vec2 hitPoint = P + d * best;
        segments.push_back({ fromXZ(P, beamY), fromXZ(hitPoint, beamY), ray.intensity });

        if (kind == HitKind::Sensor) {
            sensors[hitIndex].hit = true;        // this ray ends at the sensor
            continue;
        }
        if (kind != HitKind::Mirror) continue;   // obstacle or wall: this ray ends

        const Mirror& m = mirrors[hitIndex];
        const Vec2 n = mirrorNormalXZ(m.yawDeg);                  // unit length
        const bool canContinue = ray.depth + 1 <= maxBounces;     // bounce cap: stops endless loops

        if (m.kind == MirrorKind::Splitter) {
            // A splitter works from both sides: n' is the normal that faces the incoming beam.
            Vec2 nf = dot(d, n) < 0.0f ? n : n * -1.0f;
            Vec2 reflected = normalize(d - nf * (2.0f * dot(d, nf)));   // same formula r = d - 2(d.n')n'
            if (hits) {
                MirrorHit h;
                h.splitter      = true;
                h.mirror        = hitIndex;
                h.point         = fromXZ(hitPoint, beamY);
                h.incoming      = fromXZ(d, 0.0f);
                h.normal        = fromXZ(nf, 0.0f);
                h.incidenceDeg  = degrees(std::acos(clampf(-dot(d, nf), -1.0f, 1.0f)));
                h.reflectionDeg = degrees(std::acos(clampf(dot(reflected, nf), -1.0f, 1.0f)));
                hits->push_back(h);
            }
            if (canContinue) {
                // Two branches, half the intensity each. Both start at the hit point and ignore
                // the splitter itself. The transmitted one is pushed last, so it is traced first.
                stack.push_back({ hitPoint, reflected, hitIndex, ray.intensity * 0.5f, ray.depth + 1 });
                stack.push_back({ hitPoint, d,         hitIndex, ray.intensity * 0.5f, ray.depth + 1 });
            }
            continue;
        }

        // Ordinary mirror: only the front face reflects (the beam must travel against the normal).
        if (dot(d, n) < 0.0f) {
            // Front face: reflect.  r = d - 2 (d.n) n
            Vec2 r = normalize(d - n * (2.0f * dot(d, n)));       // normalize only removes rounding drift
            if (hits) {
                // Angles are measured from the normal (law of reflection: they are equal).
                MirrorHit h;
                h.mirror        = hitIndex;
                h.point         = fromXZ(hitPoint, beamY);
                h.incoming      = fromXZ(d, 0.0f);
                h.normal        = fromXZ(n, 0.0f);
                h.incidenceDeg  = degrees(std::acos(clampf(-dot(d, n), -1.0f, 1.0f)));
                h.reflectionDeg = degrees(std::acos(clampf(dot(r, n), -1.0f, 1.0f)));
                hits->push_back(h);
            }
            if (canContinue) stack.push_back({ hitPoint, r, hitIndex, ray.intensity, ray.depth + 1 });
        }
        // else: the back of the mirror absorbs the beam
    }
    return segments;
}

// One-sensor convenience version: wraps the sensor in a vector and copies the hit flag back.
std::vector<LaserSegment> traceLaser(const Emitter& emitter,
                                     const std::vector<Mirror>& mirrors,
                                     const std::vector<Box>& obstacles,
                                     const Room& room,
                                     Sensor& sensor,
                                     int maxBounces,
                                     std::vector<MirrorHit>* hits) {
    std::vector<Sensor> one = { sensor };
    std::vector<LaserSegment> segments = traceLaser(emitter, mirrors, obstacles, room, one, maxBounces, hits);
    sensor.hit = one[0].hit;
    return segments;
}
