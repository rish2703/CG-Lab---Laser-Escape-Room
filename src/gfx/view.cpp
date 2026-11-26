// view.cpp - projection and view matrices. PLAN.md section 9.1.
#include "gfx/view.h"
#include "gfx/gl.h"
#include <cmath>

// glFrustum(left, right, bottom, top, near, far) defines a viewing pyramid
// whose front face is the rectangle [left,right] x [bottom,top] at distance near.
// For a vertical field of view fovY, the half-height of that rectangle is
//     top = near * tan(fovY / 2)          (right-angled triangle)
// and the half-width is top * aspect (so the image is not stretched).
void applyPerspective(float fovYDeg, float aspect, float zNear, float zFar) {
    float top   = zNear * std::tan(radians(fovYDeg) * 0.5f);
    float right = top * aspect;
    glFrustum(-right, right, -top, top, zNear, zFar);   // zNear must be > 0
}

// The view matrix is the INVERSE of the camera's placement in the world:
// instead of moving the camera, we move the whole world the opposite way.
//   f = direction the camera looks (forward)
//   s = camera's right   = f x up
//   u = camera's true up = s x f
// OpenGL's camera looks down its own -Z axis, so the rotation's rows are
// s, u and -f (a rotation's inverse is its transpose). Then we translate by -eye.
void applyLookAt(Vec3 eye, Vec3 center, Vec3 up) {
    Vec3 f = normalize(center - eye);
    Vec3 s = normalize(cross(f, up));
    Vec3 u = cross(s, f);
    // OpenGL stores matrices COLUMN by column: each line below is one column.
    float m[16] = {
        s.x, u.x, -f.x, 0.0f,
        s.y, u.y, -f.y, 0.0f,
        s.z, u.z, -f.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f };
    glMultMatrixf(m);
    glTranslatef(-eye.x, -eye.y, -eye.z);   // applied to points FIRST (matrices act right-to-left)
}
