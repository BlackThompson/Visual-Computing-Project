#include "io/obj_export.hpp"

#include <fstream>

namespace sketch3d
{

bool exportMeshToObj(const Mesh3D& mesh, const std::string& path)
{
    if (mesh.positions.empty() || mesh.indices.empty())
        return false;

    std::ofstream out(path);
    if (!out)
        return false;

    out << "# Sketch-based 3D mesh export\n";

    for (const auto& v : mesh.positions)
    {
        out << "v " << v.x << " " << v.y << " " << v.z << "\n";
    }

    for (const auto& n : mesh.normals)
    {
        out << "vn " << n.x << " " << n.y << " " << n.z << "\n";
    }

    // Faces reference vertices and normals by 1-based index.
    for (std::size_t i = 0; i + 2 < mesh.indices.size(); i += 3)
    {
        const unsigned int i0 = mesh.indices[i + 0] + 1;
        const unsigned int i1 = mesh.indices[i + 1] + 1;
        const unsigned int i2 = mesh.indices[i + 2] + 1;
        out << "f "
            << i0 << "//" << i0 << " "
            << i1 << "//" << i1 << " "
            << i2 << "//" << i2 << "\n";
    }

    return true;
}

} // namespace sketch3d


