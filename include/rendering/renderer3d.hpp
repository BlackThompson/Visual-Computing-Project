#pragma once

#include "core/mesh.hpp"
#include "rendering/camera.hpp"
#include "rendering/shader_program.hpp"

namespace sketch3d
{

/**
 * @brief Simple renderer that draws a single Mesh3D with basic lighting.
 *
 * The renderer uploads the mesh into GPU buffers (VBO/IBO) and exposes
 * a draw() function that uses an internal shader to render the mesh
 * with one directional light and a solid color.
 */
class Renderer3D
{
public:
    Renderer3D() = default;
    ~Renderer3D();

    Renderer3D(const Renderer3D&) = delete;
    Renderer3D& operator=(const Renderer3D&) = delete;

    /**
     * @brief Initialize OpenGL resources (VAO/VBO/IBO and shader).
     *
     * Must be called after an OpenGL context has been created.
     */
    bool initialize();

    /**
     * @brief Upload a mesh to GPU buffers for rendering.
     */
    void setMesh(const Mesh3D& mesh);

    /**
     * @brief Draw the current mesh from the perspective of the camera.
     */
    void draw(const OrbitCamera& camera) const;

private:
    unsigned int vao_ = 0;
    unsigned int vbo_ = 0;
    unsigned int ibo_ = 0;

    std::size_t indexCount_ = 0;

    ShaderProgram shader_;
};

} // namespace sketch3d


