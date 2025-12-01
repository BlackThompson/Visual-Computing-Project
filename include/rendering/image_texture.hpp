#pragma once

#include <opencv2/core.hpp>

namespace sketch3d
{

/**
 * @brief Small helper that wraps an OpenGL texture used to display images in ImGui.
 *
 * The texture stores an 8-bit RGBA image. The updateFromMat function accepts
 * an OpenCV Mat (grayscale or BGR) and converts it into RGBA automatically.
 */
class ImageTexture
{
public:
    ImageTexture() = default;
    ~ImageTexture();

    ImageTexture(const ImageTexture&) = delete;
    ImageTexture& operator=(const ImageTexture&) = delete;

    /// OpenGL texture handle (0 if uninitialized).
    unsigned int id() const { return id_; }

    /// Width and height of the current texture in pixels.
    int width() const { return width_; }
    int height() const { return height_; }

    /**
     * @brief Upload an OpenCV image to this texture.
     *
     * The input can be grayscale, BGR, or BGRA. Internally it is converted
     * to 8-bit RGBA to keep the rendering code simple.
     */
    void updateFromMat(const cv::Mat& image);

private:
    unsigned int id_ = 0;
    int width_ = 0;
    int height_ = 0;
};

} // namespace sketch3d


