#pragma once

#include <QWidget>
#include <QImage>

/**
 * @brief Simple drawing widget used as an in-app sketch canvas.
 *
 * The widget stores strokes in a QImage. Whenever the image changes, it
 * emits the sketchUpdated signal so that the main window can convert it
 * to cv::Mat and run contour extraction.
 */
class SketchCanvasWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SketchCanvasWidget(QWidget* parent = nullptr);

    /// Clear the canvas to a white background.
    void clear();

    /// Access the underlying image.
    const QImage& image() const { return image_; }

signals:
    void sketchUpdated(const QImage& image);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    void drawAt(const QPoint& pos);

    QImage image_;
    bool isDrawing_ = false;
    QPoint lastPos_;
};


