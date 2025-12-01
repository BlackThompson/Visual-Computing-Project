#pragma once

#include <vector>

#include <opencv2/core.hpp>

#include "core/sketch_image.hpp"
#include "core/contour.hpp"

namespace sketch3d
{

/**
 * @brief Enumeration of the supported contour extraction methods.
 *
 * Each method corresponds to a different pre-processing pipeline before
 * contours are extracted with OpenCV's findContours.
 */
enum class ContourMethod
{
    Canny = 0,          ///< Canny edge detection followed by findContours.
    OtsuThreshold = 1,  ///< Global thresholding (Otsu) followed by findContours.
    AdaptiveThreshold = 2 ///< Adaptive thresholding with simple morphology.
};

/**
 * @brief Configuration parameters for contour extraction.
 *
 * These parameters are intentionally simple so that they can be exposed
 * directly in the GUI as sliders or input fields when running experiments.
 */
struct ContourExtractionConfig
{
    ContourMethod method = ContourMethod::Canny;

    // Common pre-processing
    int blurKernelSize = 5; ///< Gaussian blur kernel size (must be odd, set 0 to disable).

    // Canny-specific parameters
    double cannyThreshold1 = 50.0;
    double cannyThreshold2 = 150.0;

    // Thresholding parameters (used by Otsu and adaptive)
    double binaryThreshold = 128.0; ///< Initial threshold (Otsu will override automatically).
    int adaptiveBlockSize = 11;     ///< Block size for adaptive thresholding (odd number).
    double adaptiveC = 2.0;         ///< Constant subtracted from mean in adaptive threshold.
};

/**
 * @brief Simple metrics collected for each contour extraction run.
 *
 * These values are intended for Experiment 1 to compare different methods.
 */
struct ContourExtractionMetrics
{
    int contourCount = 0;          ///< Number of contours found.
    float averageLength = 0.0f;    ///< Average contour length in pixels.
    double processingTimeMs = 0.0; ///< Measured wall-clock time in milliseconds.
};

/**
 * @brief Extract contours from a sketch image according to the chosen method.
 *
 * @param sketch  Input sketch image (assumed 8-bit, will be converted to grayscale if needed).
 * @param config  Extraction parameters (method, blur size, thresholds).
 * @param outContours Vector that will be filled with extracted contours.
 * @return Metrics summarizing the contour extraction result.
 */
ContourExtractionMetrics extractContours(
    const SketchImage& sketch,
    const ContourExtractionConfig& config,
    std::vector<Contour2D>& outContours);

} // namespace sketch3d


