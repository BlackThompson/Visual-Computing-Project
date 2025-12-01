#pragma once

#include <string>

#include <opencv2/core.hpp>

namespace sketch3d
{

/**
 * @brief Options that describe how the sketch image has been preprocessed.
 *
 * These flags are useful when comparing experiments, because they record
 * what operations were applied before contour extraction.
 */
struct PreprocessOptions
{
    bool convertedToGray = false;   ///< True if the source was converted to grayscale.
    bool normalized = false;        ///< True if intensity was normalized or equalized.
    bool blurred = false;           ///< True if a blur filter was applied.
    int blurKernelSize = 0;         ///< Kernel size used for blurring (if any).
};

/**
 * @brief Lightweight wrapper around an OpenCV image plus some metadata.
 *
 * The system can load sketches either from disk (PNG/JPG) or from an
 * interactive drawing canvas. This class records where the image came
 * from and how it was preprocessed, which is important for experiments.
 */
class SketchImage
{
public:
    SketchImage() = default;

    /**
     * @brief Construct a sketch image from an existing cv::Mat.
     *
     * The constructor does not perform any preprocessing; it simply
     * keeps a shallow copy of the OpenCV image.
     */
    SketchImage(const cv::Mat& img,
                const std::string& sourcePath,
                bool fromCanvas,
                const PreprocessOptions& opts)
        : image(img.clone())
        , path(sourcePath)
        , createdFromCanvas(fromCanvas)
        , preprocess(opts)
    {
    }

    /// @brief Return true if the image data is not empty.
    bool isValid() const { return !image.empty(); }

    /// @brief Width of the sketch in pixels (0 if empty).
    int width() const { return image.cols; }

    /// @brief Height of the sketch in pixels (0 if empty).
    int height() const { return image.rows; }

    cv::Mat image;               ///< Underlying OpenCV image (8-bit or float).
    std::string path;            ///< File path on disk, or a logical name for canvas images.
    bool createdFromCanvas = false; ///< True if this image came from the interactive canvas.
    PreprocessOptions preprocess;   ///< Description of preprocessing steps.
};

} // namespace sketch3d


