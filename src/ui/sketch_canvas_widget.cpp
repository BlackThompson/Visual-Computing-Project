#include "ui/sketch_canvas_widget.hpp"

#include <QPainter>
#include <QMouseEvent>

SketchCanvasWidget::SketchCanvasWidget(QWidget* parent)
    : QWidget(parent)
{
    setMinimumSize(256, 256);
    image_ = QImage(512, 512, QImage::Format_RGB888);
    image_.fill(Qt::white);
}

void SketchCanvasWidget::clear()
{
    image_.fill(Qt::white);
    update();
    emit sketchUpdated(image_);
}

void SketchCanvasWidget::paintEvent(QPaintEvent* /*event*/)
{
    QPainter p(this);
    p.fillRect(rect(), Qt::white);
    p.drawImage(rect(), image_);
}

void SketchCanvasWidget::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        isDrawing_ = true;
        lastPos_ = event->pos();
        drawAt(event->pos());
    }
}

void SketchCanvasWidget::mouseMoveEvent(QMouseEvent* event)
{
    if (isDrawing_ && (event->buttons() & Qt::LeftButton))
    {
        drawAt(event->pos());
    }
}

void SketchCanvasWidget::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton)
    {
        isDrawing_ = false;
        // Reset last position so a new stroke does not connect to the previous one.
        lastPos_ = QPoint();
    }
}

void SketchCanvasWidget::drawAt(const QPoint& pos)
{
    // Map widget coordinates to image coordinates.
    const float u = static_cast<float>(pos.x()) / static_cast<float>(width());
    const float v = static_cast<float>(pos.y()) / static_cast<float>(height());

    if (u < 0.0f || u > 1.0f || v < 0.0f || v > 1.0f)
        return;

    const int x = static_cast<int>(u * (image_.width() - 1));
    const int y = static_cast<int>(v * (image_.height() - 1));

    QPainter p(&image_);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setPen(QPen(Qt::black, 7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));

    // Draw a continuous stroke between the last and current positions.
    if (!lastPos_.isNull())
    {
        // Map lastPos_ (stored in widget coordinates) to image coordinates as well.
        const float u0 = static_cast<float>(lastPos_.x()) / static_cast<float>(width());
        const float v0 = static_cast<float>(lastPos_.y()) / static_cast<float>(height());
        const int x0 = static_cast<int>(u0 * (image_.width() - 1));
        const int y0 = static_cast<int>(v0 * (image_.height() - 1));
        p.drawLine(QPoint(x0, y0), QPoint(x, y));
    }
    else
    {
        p.drawPoint(x, y);
    }

    // Keep lastPos_ in widget coordinates so the next segment lines up correctly.
    lastPos_ = pos;

    update();
    emit sketchUpdated(image_);
}


