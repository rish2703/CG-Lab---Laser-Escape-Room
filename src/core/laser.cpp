// laser.cpp - laser beam tracing. Algorithm: PLAN.md section 9.4.
//
// Idea: the beam is a 2D ray P + t*d. Each loop finds the NEAREST thing the
// ray hits (a mirror, an obstacle, the room wall, or the sensor), records a
// segment up to that point, and then either reflects (front of a mirror)
// or stops (everything else).
#include "laser.h"
#include "collision.h"
#include <limits>

namespace {
enum class HitKind { None, Mirror, Block, Wall, Sensor };
}

std::vector<LaserSegment> traceLaser(const Emitter& emitter,
                                     const std::vector<Mirror>& mirrors,
                                     const std::vector<Box>& obstacles,
                                     const Room& room,
                                     Sensor& sensor,
                                     int maxBounces,
                                     std::vector<MirrorHit>* hits) {
    std::vector<LaserSegment> segments;
    sensor.hit = false;                          // always start "not hit"

    const float beamY = emitter.pos.y;           // the beam stays at this height
    Vec2 d = normalize(toXZ(emitter.dir));
    Vec2 P = toXZ(emitter.pos) + d * 0.05f;      // start just in front of the lens
    int ignore = -1;                             // mirror we just reflected from

    const Vec2 sensorC = toXZ(sensor.pos);
    const Vec2 roomMin = toXZ(room.bounds.min);
    const Vec2 roomMax = toXZ(room.bounds.max);

    for (int bounce = 0; bounce <= maxBounces; ++bounce) {
        float   best = std::numeric_limits<float>::infinity();
        HitKind kind = HitKind::None;
        int     hitMirror = -1;
        float   t = 0.0f;

        // 1) Mirrors: each one is a segment centre +- tangent * width/2.
        for (int i = 0; i < (int)mirrors.size(); ++i) {
            if (i == ignore) continue;           // avoid re-hitting it at t ~ 0
            const Mirror& m = mirrors[i];
            Vec2 c    = toXZ(m.pos);
            Vec2 half = mirrorTangentXZ(m.yawDeg) * (m.width * 0.5f);
            if (raySegment(P, d, c - half, c + half, t) && t < best) {
                best = t; kind = HitKind::Mirror; hitMirror = i;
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

        // 4) Sensor (a circle).
        if (rayCircle(P, d, sensorC, sensor.radius, t) && t < best) {
            best = t; kind = HitKind::Sensor;
        }

        if (kind == HitKind::None) break;        // cannot happen inside a closed room

        // Record this straight piece of the beam.
        Vec2 hitPoint = P + d * best;
        segments.push_back({ fromXZ(P, beamY), fromXZ(hitPoint, beamY) });

        if (kind == HitKind::Mirror) {
            Vec2 n = mirrorNormalXZ(mirrors[hitMirror].yawDeg);   // unit length
            if (dot(d, n) < 0.0f) {
                // Front face: reflect.  r = d - 2 (d.n) n
                Vec2 incoming = d;
                d = normalize(d - n * (2.0f * dot(d, n)));         // normalize only removes rounding drift
                P = hitPoint;
                if (hits) {
                    // Angles are measured from the normal (law of reflection: they are equal).
                    MirrorHit h;
                    h.mirror        = hitMirror;
                    h.point         = fromXZ(hitPoint, beamY);
                    h.incoming      = fromXZ(incoming, 0.0f);
                    h.normal        = fromXZ(n, 0.0f);
                    h.incidenceDeg  = degrees(std::acos(clampf(-dot(incoming, n), -1.0f, 1.0f)));
                    h.reflectionDeg = degrees(std::acos(clampf(dot(d, n), -1.0f, 1.0f)));
                    hits->push_back(h);
                }
                ignore = hitMirror;
                continue;
            }
            break;                               // back of the mirror absorbs the beam
        }
        if (kind == HitKind::Sensor) sensor.hit = true;
        break;                                   // sensor, obstacle or wall: the beam ends
    }
    return segments;
}
