#pragma once

#include <vector>

#include <opencv2/core.hpp>

namespace sketch3d
{

/**
 * @brief 2D contour represented as a polyline in image coordinates.
 *
 * The contour stores basic geometric statistics that are reused by
 * different experiments (length, bounding box, and simplification
 * parameters).
 */
struct Contour2D
{
    /// Polyline points in image coordinates (pixels).
    std::vector<cv::Point2f> points;

    /// Cached contour length in pixels (sum of segment lengths).
    float length = 0.0f;

    /// Axis-aligned bounding box of the contour.
    cv::Rect2f bbox;

    /// Number of points before simplification (0 if this is the original).
    int originalPointCount = 0;

    /// Epsilon used by the simplification algorithm (Douglas–Peucker).
    float simplificationEpsilon = 0.0f;
};

/**
 * @brief Compute the total polyline length in pixels.
 */
float computeContourLength(const std::vector<cv::Point2f>& pts);

/**
 * @brief Compute the axis-aligned bounding box of a contour.
 *
 * If the input is empty, an empty rectangle is returned.
 */
cv::Rect2f computeBoundingBox(const std::vector<cv::Point2f>& pts);

/**
 * @brief Initialize contour statistics (length, bounding box, etc.).
 *
 * This helper fills the derived fields inside the Contour2D structure.
 */
void updateContourStats(Contour2D& contour);

} // namespace sketch3d


