#include "core/mesh_generation.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace sketch3d
{

namespace
{

// Normalize a 2D point from image space into [0,1]x[0,1] using the contour bbox.
cv::Point2f normalizePoint(const cv::Point2f& p, const cv::Rect2f& bbox)
{
    if (bbox.width <= 0.0f || bbox.height <= 0.0f)
        return cv::Point2f(0.0f, 0.0f);

    const float nx = (p.x - bbox.x) / bbox.width;
    const float ny = (p.y - bbox.y) / bbox.height;
    return cv::Point2f(nx, ny);
}

// Helper to add a vertex to the mesh and return its index.
unsigned int addVertex(Mesh3D& mesh, float x, float y, float z)
{
    const unsigned int idx = static_cast<unsigned int>(mesh.positions.size());
    mesh.positions.push_back(Vec3f{x, y, z});
    // Normal will be filled later by computeVertexNormals.
    mesh.normals.push_back(Vec3f{0.0f, 0.0f, 0.0f});
    return idx;
}

} // namespace

MeshGenerationMetrics generateExtrudedMesh(
    const Contour2D& contour,
    const ExtrusionConfig& config,
    Mesh3D& mesh)
{
    mesh.clear();
    MeshGenerationMetrics metrics;

    if (contour.points.size() < 3)
    {
        // At least 3 points are needed to form a meaningful 2D polygon.
        return metrics;
    }

    const auto t0 = std::chrono::high_resolution_clock::now();

    const cv::Rect2f bbox = contour.bbox;

    // Create bottom and top rings of vertices by normalizing the contour
    // into the XY-plane and extruding along +Z.
    const std::size_t n = contour.points.size();
    mesh.positions.reserve(n * 2);
    mesh.normals.reserve(n * 2);

    std::vector<unsigned int> bottomIndices(n);
    std::vector<unsigned int> topIndices(n);

    for (std::size_t i = 0; i < n; ++i)
    {
        const cv::Point2f pNorm = normalizePoint(contour.points[i], bbox);
        // Center the contour around the origin in XY.
        const float x = pNorm.x - 0.5f;
        const float y = 0.5f - pNorm.y; // Flip Y so that image-space up becomes +Y.

        bottomIndices[i] = addVertex(mesh, x, y, 0.0f);
        topIndices[i] = addVertex(mesh, x, y, config.height);
    }

    // Create side faces as quads split into two triangles.
    for (std::size_t i = 0; i < n; ++i)
    {
        const std::size_t next = (i + 1) % n;

        const unsigned int b0 = bottomIndices[i];
        const unsigned int b1 = bottomIndices[next];
        const unsigned int t0 = topIndices[i];
        const unsigned int t1 = topIndices[next];

        // First triangle (b0, b1, t1)
        mesh.indices.push_back(b0);
        mesh.indices.push_back(b1);
        mesh.indices.push_back(t1);

        // Second triangle (b0, t1, t0)
        mesh.indices.push_back(b0);
        mesh.indices.push_back(t1);
        mesh.indices.push_back(t0);
    }

    // Create top and bottom caps using naive fan triangulation around the centroid.
    auto triangulateCap = [&mesh](const std::vector<unsigned int>& ring, bool topCap)
    {
        if (ring.size() < 3)
            return;

        // Compute centroid for the fan center.
        Vec3f center{0.0f, 0.0f, 0.0f};
        for (unsigned int idx : ring)
        {
            const Vec3f& p = mesh.positions[idx];
            center.x += p.x;
            center.y += p.y;
            center.z += p.z;
        }
        const float invN = 1.0f / static_cast<float>(ring.size());
        center.x *= invN;
        center.y *= invN;
        center.z *= invN;

        const unsigned int cIdx = addVertex(mesh, center.x, center.y, center.z);

        // Fan: (c, ring[i], ring[i+1])
        const std::size_t nRing = ring.size();
        for (std::size_t i = 0; i < nRing; ++i)
        {
            const std::size_t next = (i + 1) % nRing;
            const unsigned int i0 = ring[i];
            const unsigned int i1 = ring[next];

            if (topCap)
            {
                // Winding is chosen to keep normals pointing outward.
                mesh.indices.push_back(cIdx);
                mesh.indices.push_back(i0);
                mesh.indices.push_back(i1);
            }
            else
            {
                mesh.indices.push_back(cIdx);
                mesh.indices.push_back(i1);
                mesh.indices.push_back(i0);
            }
        }
    };

    if (config.fillCaps)
    {
        triangulateCap(bottomIndices, /*topCap=*/false);
        triangulateCap(topIndices, /*topCap=*/true);
    }

    computeVertexNormals(mesh);
    metrics.stats = computeMeshStats(mesh);

    const auto t1 = std::chrono::high_resolution_clock::now();
    const std::chrono::duration<double, std::milli> dt = t1 - t0;
    metrics.buildTimeMs = dt.count();

    return metrics;
}

MeshGenerationMetrics generateRevolvedMesh(
    const Contour2D& contour,
    const RevolutionConfig& config,
    Mesh3D& mesh)
{
    mesh.clear();
    MeshGenerationMetrics metrics;

    if (contour.points.size() < 2 || config.radialSegments < 3)
    {
        return metrics;
    }

    const auto t0 = std::chrono::high_resolution_clock::now();

    const cv::Rect2f bbox = contour.bbox;
    const std::size_t profileCount = contour.points.size();
    const int segments = config.radialSegments;

    // Precompute normalized profile in the XZ-plane: x = radius, y = vertical axis.
    std::vector<cv::Point2f> profile(profileCount);
    for (std::size_t i = 0; i < profileCount; ++i)
    {
        const cv::Point2f pNorm = normalizePoint(contour.points[i], bbox);
        const float radius = pNorm.x;      // In [0,1]
        const float y = 0.5f - pNorm.y;    // Center vertically and flip
        profile[i] = cv::Point2f(radius, y);
    }

    const float twoPi = 6.28318530718f;

    // Generate vertex grid: radialSegments x profileCount
    mesh.positions.reserve(static_cast<std::size_t>(segments) * profileCount);
    mesh.normals.reserve(static_cast<std::size_t>(segments) * profileCount);

    auto indexAt = [profileCount](int seg, std::size_t i) -> unsigned int
    {
        return static_cast<unsigned int>(seg) * static_cast<unsigned int>(profileCount) +
               static_cast<unsigned int>(i);
    };

    for (int s = 0; s < segments; ++s)
    {
        const float t = static_cast<float>(s) / static_cast<float>(segments);
        const float angle = t * twoPi;
        const float cosA = std::cos(angle);
        const float sinA = std::sin(angle);

        for (std::size_t i = 0; i < profileCount; ++i)
        {
            const float r = profile[i].x;
            const float y = profile[i].y;

            const float x = r * cosA;
            const float z = r * sinA;

            addVertex(mesh, x, y, z);
        }
    }

    // Create quads between radial and profile segments, split into triangles.
    const int maxSeg = config.closeSeam ? segments : (segments - 1);

    for (int s = 0; s < maxSeg; ++s)
    {
        const int nextSeg = (s + 1) % segments;

        for (std::size_t i = 0; i + 1 < profileCount; ++i)
        {
            const unsigned int i00 = indexAt(s, i);
            const unsigned int i01 = indexAt(s, i + 1);
            const unsigned int i10 = indexAt(nextSeg, i);
            const unsigned int i11 = indexAt(nextSeg, i + 1);

            // Triangle (i00, i10, i11)
            mesh.indices.push_back(i00);
            mesh.indices.push_back(i10);
            mesh.indices.push_back(i11);

            // Triangle (i00, i11, i01)
            mesh.indices.push_back(i00);
            mesh.indices.push_back(i11);
            mesh.indices.push_back(i01);
        }
    }

    // Optionally create caps at both ends of the profile (bottom / top discs).
    if (config.fillCaps && profileCount >= 2)
    {
        auto triangulateRingCap = [&mesh, &indexAt, segments, profileCount](
                                      bool topCap)
        {
            std::vector<unsigned int> ring;
            ring.reserve(static_cast<std::size_t>(segments));

            const std::size_t profileIndex = topCap ? (profileCount - 1) : 0;

            for (int s = 0; s < segments; ++s)
            {
                ring.push_back(indexAt(s, profileIndex));
            }

            if (ring.size() < 3)
                return;

            // Compute centroid for the fan center.
            Vec3f center{0.0f, 0.0f, 0.0f};
            for (unsigned int idx : ring)
            {
                const Vec3f& p = mesh.positions[idx];
                center.x += p.x;
                center.y += p.y;
                center.z += p.z;
            }
            const float invN = 1.0f / static_cast<float>(ring.size());
            center.x *= invN;
            center.y *= invN;
            center.z *= invN;

            const unsigned int cIdx = addVertex(mesh, center.x, center.y, center.z);

            const std::size_t nRing = ring.size();
            for (std::size_t i = 0; i < nRing; ++i)
            {
                const std::size_t next = (i + 1) % nRing;
                const unsigned int i0 = ring[i];
                const unsigned int i1 = ring[next];

                if (topCap)
                {
                    mesh.indices.push_back(cIdx);
                    mesh.indices.push_back(i0);
                    mesh.indices.push_back(i1);
                }
                else
                {
                    mesh.indices.push_back(cIdx);
                    mesh.indices.push_back(i1);
                    mesh.indices.push_back(i0);
                }
            }
        };

        triangulateRingCap(/*topCap=*/false);
        triangulateRingCap(/*topCap=*/true);
    }

    computeVertexNormals(mesh);
    metrics.stats = computeMeshStats(mesh);

    const auto t1 = std::chrono::high_resolution_clock::now();
    const std::chrono::duration<double, std::milli> dt = t1 - t0;
    metrics.buildTimeMs = dt.count();

    return metrics;
}

} // namespace sketch3d


