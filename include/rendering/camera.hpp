#pragma once

#include "core/mesh.hpp"

namespace sketch3d
{

/**
 * @brief Simple orbit camera used to inspect 3D meshes.
 *
 * The camera is defined by spherical coordinates around the origin
 * (distance, yaw, pitch). It can produce column-major 4x4 matrices
 * suitable for passing directly to OpenGL shaders.
 */
class OrbitCamera
{
public:
    /// Distance from the origin (must stay positive).
    float distance = 3.0f;

    /// Rotation around the vertical axis in radians.
    float yaw = 0.0f;

    /// Rotation around the horizontal axis in radians.
    float pitch = 0.3f;

    /// Vertical field of view in radians.
    float fovY = 45.0f * 3.14159265f / 180.0f;

    /// Aspect ratio (width / height).
    float aspect = 4.0f / 3.0f;

    /// Near and far clipping planes.
    float zNear = 0.1f;
    float zFar = 100.0f;

    /**
     * @brief Compute the camera position in world space.
     */
    Vec3f position() const;

    /**
     * @brief Fill a 4x4 column-major view matrix (look-at) into out[16].
     */
    void getViewMatrix(float out[16]) const;

    /**
     * @brief Fill a 4x4 column-major perspective projection matrix into out[16].
     */
    void getProjectionMatrix(float out[16]) const;
};

} // namespace sketch3d


