#include "rendering/renderer3d.hpp"

#include <GL/glew.h>

#include <cstring>

namespace sketch3d
{

namespace
{

// Simple vertex and fragment shaders implementing basic directional lighting.
const char* kVertexShaderSrc = R"(#version 330 core
layout (location = 0) in vec3 aPosition;
layout (location = 1) in vec3 aNormal;

uniform mat4 uView;
uniform mat4 uProj;

out vec3 vNormal;
out vec3 vWorldPos;

void main()
{
    vec4 worldPos = vec4(aPosition, 1.0);
    vWorldPos = worldPos.xyz;
    vNormal = aNormal;
    gl_Position = uProj * uView * worldPos;
}
)";

const char* kFragmentShaderSrc = R"(#version 330 core
in vec3 vNormal;
in vec3 vWorldPos;

out vec4 FragColor;

uniform vec3 uLightDir = normalize(vec3(0.5, 1.0, 0.3));
uniform vec3 uBaseColor = vec3(0.3, 0.7, 0.9);

void main()
{
    vec3 n = normalize(vNormal);
    float ndl = max(dot(n, normalize(-uLightDir)), 0.0);
    float ambient = 0.2;
    float diffuse = ndl * 0.8;
    float intensity = ambient + diffuse;
    FragColor = vec4(uBaseColor * intensity, 1.0);
}
)";

} // namespace

Renderer3D::~Renderer3D()
{
    if (ibo_ != 0)
    {
        glDeleteBuffers(1, &ibo_);
        ibo_ = 0;
    }
    if (vbo_ != 0)
    {
        glDeleteBuffers(1, &vbo_);
        vbo_ = 0;
    }
    if (vao_ != 0)
    {
        glDeleteVertexArrays(1, &vao_);
        vao_ = 0;
    }
}

bool Renderer3D::initialize()
{
    if (!shader_.createFromSource(kVertexShaderSrc, kFragmentShaderSrc))
        return false;

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ibo_);

    return vao_ != 0 && vbo_ != 0 && ibo_ != 0;
}

void Renderer3D::setMesh(const Mesh3D& mesh)
{
    if (vao_ == 0 || vbo_ == 0 || ibo_ == 0)
        return;

    indexCount_ = mesh.indices.size();
    if (indexCount_ == 0 || mesh.positions.empty())
        return;

    // Interleave position and normal into a single VBO for simplicity.
    struct VertexPN
    {
        float px, py, pz;
        float nx, ny, nz;
    };

    std::vector<VertexPN> vertices;
    vertices.resize(mesh.positions.size());

    for (std::size_t i = 0; i < mesh.positions.size(); ++i)
    {
        VertexPN v{};
        v.px = mesh.positions[i].x;
        v.py = mesh.positions[i].y;
        v.pz = mesh.positions[i].z;

        if (i < mesh.normals.size())
        {
            v.nx = mesh.normals[i].x;
            v.ny = mesh.normals[i].y;
            v.nz = mesh.normals[i].z;
        }
        else
        {
            v.nx = v.ny = v.nz = 0.0f;
        }
        vertices[i] = v;
    }

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(VertexPN)),
                 vertices.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(unsigned int)),
                 mesh.indices.data(),
                 GL_STATIC_DRAW);

    // Position attribute.
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          sizeof(VertexPN),
                          reinterpret_cast<const void*>(0));

    // Normal attribute.
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          sizeof(VertexPN),
                          reinterpret_cast<const void*>(3 * sizeof(float)));

    glBindVertexArray(0);
}

void Renderer3D::draw(const OrbitCamera& camera) const
{
    if (vao_ == 0 || indexCount_ == 0 || shader_.id == 0)
        return;

    float view[16];
    float proj[16];
    camera.getViewMatrix(view);
    camera.getProjectionMatrix(proj);

    shader_.bind();

    GLint locView = glGetUniformLocation(shader_.id, "uView");
    GLint locProj = glGetUniformLocation(shader_.id, "uProj");

    if (locView >= 0)
    {
        glUniformMatrix4fv(locView, 1, GL_FALSE, view);
    }
    if (locProj >= 0)
    {
        glUniformMatrix4fv(locProj, 1, GL_FALSE, proj);
    }

    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES,
                   static_cast<GLsizei>(indexCount_),
                   GL_UNSIGNED_INT,
                   nullptr);
    glBindVertexArray(0);

    ShaderProgram::unbind();
}

} // namespace sketch3d


