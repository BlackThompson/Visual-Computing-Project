#include "rendering/shader_program.hpp"

#include <GL/glew.h>

#include <iostream>
#include <vector>

namespace sketch3d
{

namespace
{

// Compile a single shader of the given type from source.
GLuint compileShader(GLenum type, const std::string& source)
{
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint status = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
    if (status != GL_TRUE)
    {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> log(static_cast<std::size_t>(logLength));
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        std::cerr << "Shader compilation failed:\n" << log.data() << std::endl;
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

} // namespace

ShaderProgram::~ShaderProgram()
{
    if (id != 0)
    {
        glDeleteProgram(id);
        id = 0;
    }
}

ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept
{
    id = other.id;
    other.id = 0;
}

ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept
{
    if (this != &other)
    {
        if (id != 0)
        {
            glDeleteProgram(id);
        }
        id = other.id;
        other.id = 0;
    }
    return *this;
}

bool ShaderProgram::createFromSource(const std::string& vsSource,
                                     const std::string& fsSource)
{
    GLuint vs = compileShader(GL_VERTEX_SHADER, vsSource);
    if (!vs)
        return false;

    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsSource);
    if (!fs)
    {
        glDeleteShader(vs);
        return false;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint status = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &status);
    if (status != GL_TRUE)
    {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::vector<char> log(static_cast<std::size_t>(logLength));
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        std::cerr << "Program link failed:\n" << log.data() << std::endl;
        glDeleteProgram(program);
        return false;
    }

    id = program;
    return true;
}

void ShaderProgram::bind() const
{
    glUseProgram(id);
}

void ShaderProgram::unbind()
{
    glUseProgram(0);
}

} // namespace sketch3d


