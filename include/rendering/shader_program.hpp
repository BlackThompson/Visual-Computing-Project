#pragma once

#include <string>

namespace sketch3d
{

/**
 * @brief Minimal wrapper around an OpenGL shader program.
 *
 * This helper compiles a vertex and fragment shader from GLSL source
 * strings and exposes a program ID that can be bound for rendering.
 */
class ShaderProgram
{
public:
    /// OpenGL handle for the linked program (0 if creation failed).
    unsigned int id = 0;

    ShaderProgram() = default;
    ~ShaderProgram();

    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    ShaderProgram(ShaderProgram&& other) noexcept;
    ShaderProgram& operator=(ShaderProgram&& other) noexcept;

    /**
     * @brief Create a program from vertex and fragment shader sources.
     *
     * On failure, the function prints a message to stderr and returns false.
     */
    bool createFromSource(const std::string& vsSource,
                          const std::string& fsSource);

    /// @brief Bind this program for subsequent draw calls.
    void bind() const;

    /// @brief Unbind any current shader program.
    static void unbind();
};

} // namespace sketch3d


