#include "rendering/image_texture.hpp"

#include <GL/glew.h>
#include <opencv2/imgproc.hpp>

namespace sketch3d
{

ImageTexture::~ImageTexture()
{
    if (id_ != 0)
    {
        glDeleteTextures(1, &id_);
        id_ = 0;
    }
}

void ImageTexture::updateFromMat(const cv::Mat& image)
{
    if (image.empty())
        return;

    cv::Mat rgba;

    if (image.channels() == 1)
    {
        cv::cvtColor(image, rgba, cv::COLOR_GRAY2RGBA);
    }
    else if (image.channels() == 3)
    {
        cv::cvtColor(image, rgba, cv::COLOR_BGR2RGBA);
    }
    else if (image.channels() == 4)
    {
        cv::cvtColor(image, rgba, cv::COLOR_BGRA2RGBA);
    }
    else
    {
        return;
    }

    if (id_ == 0)
    {
        glGenTextures(1, &id_);
        glBindTexture(GL_TEXTURE_2D, id_);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    else
    {
        glBindTexture(GL_TEXTURE_2D, id_);
    }

    width_ = rgba.cols;
    height_ = rgba.rows;

    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_RGBA,
                 width_,
                 height_,
                 0,
                 GL_RGBA,
                 GL_UNSIGNED_BYTE,
                 rgba.data);

    glBindTexture(GL_TEXTURE_2D, 0);
}

} // namespace sketch3d


