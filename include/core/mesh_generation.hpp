#pragma once

#include "core/contour.hpp"
#include "core/mesh.hpp"

namespace sketch3d
{

/**
 * @brief Parameters controlling the extrusion operation.
 */
struct ExtrusionConfig
{
    float height = 1.0f; ///< Extrusion distance along +Z.
    bool fillCaps = true; ///< Whether to create top and bottom caps.
};

/**
 * @brief Parameters controlling the surface-of-revolution operation.
 */
struct RevolutionConfig
{
    int radialSegments = 48; ///< Number of segments around the rotation axis.
    bool closeSeam = true;   ///< Whether to generate triangles that close the 360° seam.
    bool fillCaps = true;    ///< Whether to create caps at both ends of the profile.
};

/**
 * @brief Metrics for mesh generation, mostly a thin wrapper around MeshStats.
 */
struct MeshGenerationMetrics
{
    MeshStats stats;
    double buildTimeMs = 0.0;
};

/**
 * @brief Generate a 3D mesh by extruding a 2D contour along the +Z axis.
 *
 * The contour is first normalized into a unit square in the XY-plane
 * so that all meshes share a comparable scale across experiments.
 */
MeshGenerationMetrics generateExtrudedMesh(
    const Contour2D& contour,
    const ExtrusionConfig& config,
    Mesh3D& mesh);

/**
 * @brief Generate a surface of revolution from a 2D contour.
 *
 * The contour is interpreted as a profile in the XZ-plane, where X is
 * the radius and Y corresponds to the vertical axis. The profile is
 * revolved around the Y-axis to create a closed surface.
 */
MeshGenerationMetrics generateRevolvedMesh(
    const Contour2D& contour,
    const RevolutionConfig& config,
    Mesh3D& mesh);

} // namespace sketch3d


