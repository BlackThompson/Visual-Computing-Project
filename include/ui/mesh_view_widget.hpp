#pragma once

#include <QOpenGLWidget>
#include <QOpenGLFunctions>

#include "core/mesh.hpp"
#include "rendering/camera.hpp"

/**
 * @brief Simple OpenGL widget that visualizes a 3D mesh.
 *
 * The widget uses a basic fixed-function style pipeline (compatible
 * profile) to draw the triangles of the mesh. An orbit camera is used
 * to inspect the generated geometry.
 */
class MeshViewWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit MeshViewWidget(QWidget* parent = nullptr);

    /// Replace the mesh currently being displayed.
    void setMesh(const sketch3d::Mesh3D& mesh);

    /// Adjust orbit camera parameters.
    void setCameraParameters(float distance, float yaw, float pitch);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    sketch3d::Mesh3D mesh_;
    sketch3d::OrbitCamera camera_;

    QPoint lastMousePos_;
};


