#include "core/contour_extraction.hpp"

#include <opencv2/imgproc.hpp>

#include <chrono>

namespace sketch3d
{

namespace
{

// Convert the input image to a single-channel 8-bit grayscale image.
cv::Mat toGrayscale(const cv::Mat& input)
{
    cv::Mat gray;
    if (input.channels() == 3)
    {
        cv::cvtColor(input, gray, cv::COLOR_BGR2GRAY);
    }
    else if (input.channels() == 4)
    {
        cv::cvtColor(input, gray, cv::COLOR_BGRA2GRAY);
    }
    else
    {
        input.copyTo(gray);
    }
    return gray;
}

// Optionally blur the grayscale image to reduce noise before edge detection.
void applyOptionalBlur(const ContourExtractionConfig& config, cv::Mat& gray)
{
    if (config.blurKernelSize > 1 && (config.blurKernelSize % 2) == 1)
    {
        cv::GaussianBlur(gray, gray,
                         cv::Size(config.blurKernelSize, config.blurKernelSize),
                         0.0);
    }
}

} // namespace

ContourExtractionMetrics extractContours(
    const SketchImage& sketch,
    const ContourExtractionConfig& config,
    std::vector<Contour2D>& outContours)
{
    outContours.clear();

    ContourExtractionMetrics metrics;

    if (!sketch.isValid())
        return metrics;

    const auto t0 = std::chrono::high_resolution_clock::now();

    cv::Mat gray = toGrayscale(sketch.image);
    applyOptionalBlur(config, gray);

    cv::Mat binaryOrEdges;

    switch (config.method)
    {
    case ContourMethod::Canny:
        // Canny produces an edge map directly.
        cv::Canny(gray, binaryOrEdges,
                  config.cannyThreshold1,
                  config.cannyThreshold2);
        break;

    case ContourMethod::OtsuThreshold:
    {
        // Global binary threshold with Otsu's automatic threshold selection.
        cv::threshold(gray, binaryOrEdges,
                      config.binaryThreshold,
                      255,
                      cv::THRESH_BINARY_INV | cv::THRESH_OTSU);
        break;
    }

    case ContourMethod::AdaptiveThreshold:
    {
        // Adaptive thresholding is more robust when illumination is uneven.
        int blockSize = config.adaptiveBlockSize;
        if (blockSize % 2 == 0) // Ensure block size is odd.
            blockSize += 1;
        if (blockSize < 3)
            blockSize = 3;

        cv::adaptiveThreshold(
            gray,
            binaryOrEdges,
            255,
            cv::ADAPTIVE_THRESH_MEAN_C,
            cv::THRESH_BINARY_INV,
            blockSize,
            config.adaptiveC);

        // A small morphological opening can clean isolated noise pixels.
        cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(3, 3));
        cv::morphologyEx(binaryOrEdges, binaryOrEdges, cv::MORPH_OPEN, kernel);
        break;
    }
    }

    // Find contours in the binary image (edges or mask).
    std::vector<std::vector<cv::Point>> rawContours;
    cv::findContours(binaryOrEdges,
                     rawContours,
                     cv::RETR_EXTERNAL,
                     cv::CHAIN_APPROX_NONE);

    float totalLength = 0.0f;

    for (const auto& c : rawContours)
    {
        Contour2D contour;
        contour.points.reserve(c.size());
        for (const auto& p : c)
        {
            contour.points.emplace_back(static_cast<float>(p.x),
                                        static_cast<float>(p.y));
        }

        updateContourStats(contour);
        totalLength += contour.length;
        outContours.push_back(std::move(contour));
    }

    const auto t1 = std::chrono::high_resolution_clock::now();
    const std::chrono::duration<double, std::milli> dt = t1 - t0;

    metrics.contourCount = static_cast<int>(outContours.size());
    metrics.averageLength = (metrics.contourCount > 0)
                                ? (totalLength / static_cast<float>(metrics.contourCount))
                                : 0.0f;
    metrics.processingTimeMs = dt.count();

    return metrics;
}

} // namespace sketch3d


