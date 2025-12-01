#include "ui/mesh_view_widget.hpp"

#include <QtMath>
#include <QMouseEvent>
#include <QWheelEvent>

MeshViewWidget::MeshViewWidget(QWidget* parent)
    : QOpenGLWidget(parent)
{
    camera_.distance = 3.0f;
    camera_.yaw = 0.0f;
    camera_.pitch = 0.3f;
}

void MeshViewWidget::setMesh(const sketch3d::Mesh3D& mesh)
{
    mesh_ = mesh;
    update();
}

void MeshViewWidget::setCameraParameters(float distance, float yaw, float pitch)
{
    camera_.distance = distance;
    camera_.yaw = yaw;
    camera_.pitch = pitch;
    update();
}

void MeshViewWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
}

void MeshViewWidget::resizeGL(int w, int h)
{
    glViewport(0, 0, w, h);
    camera_.aspect = (h > 0) ? static_cast<float>(w) / static_cast<float>(h)
                             : 4.0f / 3.0f;
}

void MeshViewWidget::paintGL()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (mesh_.indices.empty() || mesh_.positions.empty())
        return;

    // Use simple fixed-function matrices built from the orbit camera.
    float view[16];
    float proj[16];
    camera_.getViewMatrix(view);
    camera_.getProjectionMatrix(proj);

    glMatrixMode(GL_PROJECTION);
    glLoadMatrixf(proj);

    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(view);

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glColor3f(0.3f, 0.7f, 0.9f);

    glBegin(GL_TRIANGLES);
    for (std::size_t i = 0; i + 2 < mesh_.indices.size(); i += 3)
    {
        const unsigned int i0 = mesh_.indices[i + 0];
        const unsigned int i1 = mesh_.indices[i + 1];
        const unsigned int i2 = mesh_.indices[i + 2];

        if (i0 >= mesh_.positions.size() ||
            i1 >= mesh_.positions.size() ||
            i2 >= mesh_.positions.size())
        {
            continue;
        }

        const auto& p0 = mesh_.positions[i0];
        const auto& p1 = mesh_.positions[i1];
        const auto& p2 = mesh_.positions[i2];

        glVertex3f(p0.x, p0.y, p0.z);
        glVertex3f(p1.x, p1.y, p1.z);
        glVertex3f(p2.x, p2.y, p2.z);
    }
    glEnd();
}

void MeshViewWidget::mousePressEvent(QMouseEvent* event)
{
    // Prefer Blender-style middle mouse for orbiting, but also allow left
    // button as a fallback so users without a middle button can still rotate.
    if (event->button() == Qt::MiddleButton || event->button() == Qt::LeftButton)
    {
        lastMousePos_ = event->pos();
    }
}

void MeshViewWidget::mouseMoveEvent(QMouseEvent* event)
{
    // Rotate while the middle mouse button is held down, or (as a fallback)
    // while the left button is held down.
    if (event->buttons() & (Qt::MiddleButton | Qt::LeftButton))
    {
        const QPoint delta = event->pos() - lastMousePos_;
        lastMousePos_ = event->pos();

        // Simple orbit control: horizontal drag rotates around Y (yaw),
        // vertical drag rotates around X (pitch).
        // Use a relatively low sensitivity so small mouse motions don't
        // cause large jumps in the camera. Match Blender-like feel:
        //  - Middle mouse drag to orbit
        //  - Drag up: look up (invert vertical delta)
        // Lower sensitivity so rotation is slower and easier to control.
        const float sensitivity = 0.0015f;
        // Make the model move in the same direction as the mouse:
        //  - drag right  => look right
        //  - drag left   => look left
        //  - drag up     => look up
        //  - drag down   => look down
        camera_.yaw   -= delta.x() * sensitivity;
        camera_.pitch += delta.y() * sensitivity;

        // Clamp pitch to avoid flipping.
        const float maxPitch = 1.4f;
        if (camera_.pitch > maxPitch) camera_.pitch = maxPitch;
        if (camera_.pitch < -maxPitch) camera_.pitch = -maxPitch;

        update();
    }
}

void MeshViewWidget::wheelEvent(QWheelEvent* event)
{
    // Zoom in/out by adjusting camera distance.
    const float delta = static_cast<float>(event->angleDelta().y()) / 120.0f;
    // Make zooming gentler so the model does not jump in and out too quickly.
    camera_.distance *= (1.0f - delta * 0.05f);
    if (camera_.distance < 1.0f) camera_.distance = 1.0f;
    if (camera_.distance > 20.0f) camera_.distance = 20.0f;
    update();
}


