#pragma once

#include <string>

#include "core/mesh.hpp"

namespace sketch3d
{

/**
 * @brief Export a triangle mesh to a Wavefront OBJ file.
 *
 * The function writes vertex positions, normals, and faces in a simple
 * ASCII OBJ format that can be loaded by most 3D tools. It returns
 * true on success.
 */
bool exportMeshToObj(const Mesh3D& mesh, const std::string& path);

} // namespace sketch3d


