#pragma once

#include <vector>

#include "core/contour.hpp"

namespace sketch3d
{

/**
 * @brief Configuration for contour simplification.
 *
 * Two basic strategies are provided:
 *  - Douglas–Peucker (epsilon in pixels)
 *  - Uniform resampling to a fixed number of points
 */
enum class SimplificationMethod
{
    None = 0,
    DouglasPeucker,
    UniformResample
};

struct SimplificationConfig
{
    SimplificationMethod method = SimplificationMethod::DouglasPeucker;

    /// Epsilon distance in pixels for the Douglas–Peucker algorithm.
    float epsilon = 2.0f;

    /// Target number of points for uniform resampling (ignored for other methods).
    int targetPointCount = 64;
};

/**
 * @brief Metrics used to evaluate simplification quality.
 *
 * The error is computed as the mean squared distance from original
 * contour points to the closest point on the simplified contour.
 */
struct SimplificationMetrics
{
    int originalPointCount = 0;
    int simplifiedPointCount = 0;
    float reductionRatio = 0.0f;   ///< simplified / original (0..1, or 0 if original is empty)
    float meanSquaredError = 0.0f; ///< Approximate geometric error in pixel^2.
};

/**
 * @brief Simplify a 2D contour according to the chosen strategy.
 *
 * The function always returns a valid polyline (possibly empty if the
 * input is empty). For the None strategy, the output is simply a copy.
 */
SimplificationMetrics simplifyContour(
    const Contour2D& input,
    const SimplificationConfig& config,
    Contour2D& output);

} // namespace sketch3d


