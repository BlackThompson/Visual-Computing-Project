#include "core/mesh.hpp"

#include <limits>
#include <cmath>

namespace sketch3d
{

namespace
{

// Compute the cross product of two 3D vectors (a x b).
Vec3f cross(const Vec3f& a, const Vec3f& b)
{
    return Vec3f{
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

// Normalize a 3D vector; if the length is very small, returns (0,0,0).
Vec3f normalize(const Vec3f& v)
{
    const float lenSq = v.x * v.x + v.y * v.y + v.z * v.z;
    if (lenSq <= 1e-12f)
        return Vec3f{0.0f, 0.0f, 0.0f};
    const float invLen = 1.0f / std::sqrt(lenSq);
    return Vec3f{v.x * invLen, v.y * invLen, v.z * invLen};
}

} // namespace

void computeVertexNormals(Mesh3D& mesh)
{
    mesh.normals.assign(mesh.positions.size(), Vec3f{0.0f, 0.0f, 0.0f});

    if (mesh.indices.size() % 3 != 0)
        return; // Not a triangle list.

    for (std::size_t i = 0; i < mesh.indices.size(); i += 3)
    {
        const unsigned int i0 = mesh.indices[i + 0];
        const unsigned int i1 = mesh.indices[i + 1];
        const unsigned int i2 = mesh.indices[i + 2];

        if (i0 >= mesh.positions.size() ||
            i1 >= mesh.positions.size() ||
            i2 >= mesh.positions.size())
        {
            continue; // Skip invalid triangles.
        }

        const Vec3f& p0 = mesh.positions[i0];
        const Vec3f& p1 = mesh.positions[i1];
        const Vec3f& p2 = mesh.positions[i2];

        const Vec3f e1{p1.x - p0.x, p1.y - p0.y, p1.z - p0.z};
        const Vec3f e2{p2.x - p0.x, p2.y - p0.y, p2.z - p0.z};
        Vec3f faceNormal = cross(e1, e2);
        faceNormal = normalize(faceNormal);

        mesh.normals[i0].x += faceNormal.x;
        mesh.normals[i0].y += faceNormal.y;
        mesh.normals[i0].z += faceNormal.z;

        mesh.normals[i1].x += faceNormal.x;
        mesh.normals[i1].y += faceNormal.y;
        mesh.normals[i1].z += faceNormal.z;

        mesh.normals[i2].x += faceNormal.x;
        mesh.normals[i2].y += faceNormal.y;
        mesh.normals[i2].z += faceNormal.z;
    }

    for (auto& n : mesh.normals)
    {
        n = normalize(n);
    }
}

MeshStats computeMeshStats(const Mesh3D& mesh)
{
    MeshStats stats;
    stats.vertexCount = mesh.positions.size();
    stats.triangleCount = mesh.indices.size() / 3;

    if (mesh.positions.empty())
        return stats;

    float minX = std::numeric_limits<float>::max();
    float minY = std::numeric_limits<float>::max();
    float minZ = std::numeric_limits<float>::max();
    float maxX = std::numeric_limits<float>::lowest();
    float maxY = std::numeric_limits<float>::lowest();
    float maxZ = std::numeric_limits<float>::lowest();

    for (const auto& p : mesh.positions)
    {
        if (p.x < minX) minX = p.x;
        if (p.y < minY) minY = p.y;
        if (p.z < minZ) minZ = p.z;
        if (p.x > maxX) maxX = p.x;
        if (p.y > maxY) maxY = p.y;
        if (p.z > maxZ) maxZ = p.z;
    }

    stats.bboxMinX = minX;
    stats.bboxMinY = minY;
    stats.bboxMinZ = minZ;
    stats.bboxMaxX = maxX;
    stats.bboxMaxY = maxY;
    stats.bboxMaxZ = maxZ;

    return stats;
}

} // namespace sketch3d


