#include "rendering/camera.hpp"

#include <cmath>

namespace sketch3d
{

namespace
{

// Multiply two 4x4 column-major matrices: out = a * b.
void mulMat4(const float a[16], const float b[16], float out[16])
{
    for (int col = 0; col < 4; ++col)
    {
        for (int row = 0; row < 4; ++row)
        {
            out[col * 4 + row] =
                a[0 * 4 + row] * b[col * 4 + 0] +
                a[1 * 4 + row] * b[col * 4 + 1] +
                a[2 * 4 + row] * b[col * 4 + 2] +
                a[3 * 4 + row] * b[col * 4 + 3];
        }
    }
}

} // namespace

Vec3f OrbitCamera::position() const
{
    const float cp = std::cos(pitch);
    const float sp = std::sin(pitch);
    const float cy = std::cos(yaw);
    const float sy = std::sin(yaw);

    // Spherical coordinates around the origin (target at 0,0,0).
    Vec3f pos;
    pos.x = distance * cp * sy;
    pos.y = distance * sp;
    pos.z = distance * cp * cy;
    return pos;
}

void OrbitCamera::getViewMatrix(float out[16]) const
{
    const Vec3f eye = position();
    const Vec3f center{0.0f, 0.0f, 0.0f};
    const Vec3f up{0.0f, 1.0f, 0.0f};

    // Compute forward, right, and up vectors.
    Vec3f f{
        center.x - eye.x,
        center.y - eye.y,
        center.z - eye.z};

    const float fLen = std::sqrt(f.x * f.x + f.y * f.y + f.z * f.z);
    if (fLen > 0.0f)
    {
        f.x /= fLen;
        f.y /= fLen;
        f.z /= fLen;
    }

    Vec3f s{
        f.y * up.z - f.z * up.y,
        f.z * up.x - f.x * up.z,
        f.x * up.y - f.y * up.x};

    const float sLen = std::sqrt(s.x * s.x + s.y * s.y + s.z * s.z);
    if (sLen > 0.0f)
    {
        s.x /= sLen;
        s.y /= sLen;
        s.z /= sLen;
    }

    Vec3f u{
        s.y * f.z - s.z * f.y,
        s.z * f.x - s.x * f.z,
        s.x * f.y - s.y * f.x};

    // Column-major look-at matrix.
    float m[16] = {
        s.x, u.x, -f.x, 0.0f,
        s.y, u.y, -f.y, 0.0f,
        s.z, u.z, -f.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f};

    float t[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        -eye.x, -eye.y, -eye.z, 1.0f};

    mulMat4(t, m, out);
}

void OrbitCamera::getProjectionMatrix(float out[16]) const
{
    const float f = 1.0f / std::tan(fovY / 2.0f);
    const float a = aspect;
    const float zn = zNear;
    const float zf = zFar;

    // Column-major perspective matrix.
    out[0] = f / a;
    out[1] = 0.0f;
    out[2] = 0.0f;
    out[3] = 0.0f;

    out[4] = 0.0f;
    out[5] = f;
    out[6] = 0.0f;
    out[7] = 0.0f;

    out[8] = 0.0f;
    out[9] = 0.0f;
    out[10] = (zf + zn) / (zn - zf);
    out[11] = -1.0f;

    out[12] = 0.0f;
    out[13] = 0.0f;
    out[14] = (2.0f * zf * zn) / (zn - zf);
    out[15] = 0.0f;
}

} // namespace sketch3d


