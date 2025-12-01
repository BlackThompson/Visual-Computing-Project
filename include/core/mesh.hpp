#pragma once

#include <vector>

namespace sketch3d
{

/**
 * @brief Minimal 3D vector used for mesh positions and normals.
 *
 * A custom type is used instead of a third-party math library to keep
 * dependencies lightweight and transparent for educational purposes.
 */
struct Vec3f
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

/**
 * @brief Minimal 2D vector (currently reserved for future texture support).
 */
struct Vec2f
{
    float x = 0.0f;
    float y = 0.0f;
};

/**
 * @brief Simple triangle mesh representation.
 *
 * The mesh stores a list of 3D positions, per-vertex normals, and a
 * triangle index buffer (3 indices per triangle). This is sufficient
 * for rendering in OpenGL and for computing a variety of geometric
 * statistics for the experiments.
 */
struct Mesh3D
{
    /// Vertex positions in model space.
    std::vector<Vec3f> positions;

    /// Vertex normals (same number of elements as positions).
    std::vector<Vec3f> normals;

    /// Triangle indices (every three indices define one triangle).
    std::vector<unsigned int> indices;

    /// @brief Remove all vertices and triangles from the mesh.
    void clear()
    {
        positions.clear();
        normals.clear();
        indices.clear();
    }

    /// @brief True if the mesh has no vertices or indices.
    bool empty() const
    {
        return positions.empty() || indices.empty();
    }
};

/**
 * @brief Compute per-vertex normals by averaging adjacent face normals.
 *
 * The function assumes that indices define triangles with counter-clockwise
 * winding. Degenerate triangles are ignored.
 */
void computeVertexNormals(Mesh3D& mesh);

/**
 * @brief Simple statistics that describe a mesh, used for experiments.
 */
struct MeshStats
{
    std::size_t vertexCount = 0;
    std::size_t triangleCount = 0;
    float bboxMinX = 0.0f;
    float bboxMinY = 0.0f;
    float bboxMinZ = 0.0f;
    float bboxMaxX = 0.0f;
    float bboxMaxY = 0.0f;
    float bboxMaxZ = 0.0f;
};

/**
 * @brief Compute basic statistics (counts and bounding box) for a mesh.
 */
MeshStats computeMeshStats(const Mesh3D& mesh);

} // namespace sketch3d


