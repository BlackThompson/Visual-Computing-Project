#include "core/contour_simplification.hpp"

#include <cmath>
#include <limits>

namespace sketch3d
{

namespace
{

// Compute squared distance from point p to segment ab.
float pointToSegmentDistanceSquared(const cv::Point2f& p,
                                    const cv::Point2f& a,
                                    const cv::Point2f& b)
{
    const float vx = b.x - a.x;
    const float vy = b.y - a.y;
    const float wx = p.x - a.x;
    const float wy = p.y - a.y;

    const float c1 = vx * wx + vy * wy;
    if (c1 <= 0.0f)
    {
        const float dx = p.x - a.x;
        const float dy = p.y - a.y;
        return dx * dx + dy * dy;
    }

    const float c2 = vx * vx + vy * vy;
    if (c2 <= c1)
    {
        const float dx = p.x - b.x;
        const float dy = p.y - b.y;
        return dx * dx + dy * dy;
    }

    const float t = c1 / c2;
    const float projX = a.x + t * vx;
    const float projY = a.y + t * vy;
    const float dx = p.x - projX;
    const float dy = p.y - projY;
    return dx * dx + dy * dy;
}

// Recursive Douglas–Peucker simplification on a subsegment [start, end].
void douglasPeuckerRecursive(const std::vector<cv::Point2f>& input,
                             int start,
                             int end,
                             float epsilonSq,
                             std::vector<cv::Point2f>& result)
{
    if (end <= start + 1)
    {
        return;
    }

    float maxDistSq = 0.0f;
    int index = -1;

    const cv::Point2f& a = input[start];
    const cv::Point2f& b = input[end];

    for (int i = start + 1; i < end; ++i)
    {
        float distSq = pointToSegmentDistanceSquared(input[i], a, b);
        if (distSq > maxDistSq)
        {
            maxDistSq = distSq;
            index = i;
        }
    }

    if (maxDistSq > epsilonSq && index >= 0)
    {
        douglasPeuckerRecursive(input, start, index, epsilonSq, result);
        result.push_back(input[index]);
        douglasPeuckerRecursive(input, index, end, epsilonSq, result);
    }
}

// Perform Douglas–Peucker simplification on the full polyline.
std::vector<cv::Point2f> douglasPeucker(
    const std::vector<cv::Point2f>& input,
    float epsilon)
{
    if (input.size() < 3 || epsilon <= 0.0f)
        return input;

    std::vector<cv::Point2f> result;
    result.reserve(input.size());
    result.push_back(input.front());

    const float epsilonSq = epsilon * epsilon;
    douglasPeuckerRecursive(input, 0, static_cast<int>(input.size() - 1), epsilonSq, result);

    result.push_back(input.back());
    return result;
}

// Uniformly resample the contour to targetCount points along arc length.
std::vector<cv::Point2f> uniformResample(
    const std::vector<cv::Point2f>& input,
    int targetCount)
{
    if (input.empty() || targetCount <= 0)
        return {};

    if (static_cast<int>(input.size()) <= targetCount)
        return input; // Nothing to do if already short.

    // Compute cumulative arc length.
    std::vector<float> cumulative(input.size(), 0.0f);
    for (std::size_t i = 1; i < input.size(); ++i)
    {
        const float dx = input[i].x - input[i - 1].x;
        const float dy = input[i].y - input[i - 1].y;
        cumulative[i] = cumulative[i - 1] + std::sqrt(dx * dx + dy * dy);
    }

    const float totalLength = cumulative.back();
    if (totalLength <= 0.0f)
        return input;

    std::vector<cv::Point2f> result;
    result.reserve(static_cast<std::size_t>(targetCount));

    for (int k = 0; k < targetCount; ++k)
    {
        const float targetDist = (totalLength * k) / static_cast<float>(targetCount - 1);

        // Find the segment where targetDist lies.
        std::size_t i = 1;
        while (i < cumulative.size() && cumulative[i] < targetDist)
        {
            ++i;
        }

        if (i >= cumulative.size())
        {
            result.push_back(input.back());
            continue;
        }

        const float prevDist = cumulative[i - 1];
        const float segmentLen = cumulative[i] - prevDist;
        float t = 0.0f;
        if (segmentLen > 0.0f)
        {
            t = (targetDist - prevDist) / segmentLen;
        }

        const cv::Point2f& p0 = input[i - 1];
        const cv::Point2f& p1 = input[i];
        cv::Point2f interpolated(
            p0.x + t * (p1.x - p0.x),
            p0.y + t * (p1.y - p0.y));
        result.push_back(interpolated);
    }

    return result;
}

// Approximate mean squared distance from each original point to
// the nearest segment in the simplified contour.
float computeMeanSquaredError(
    const std::vector<cv::Point2f>& original,
    const std::vector<cv::Point2f>& simplified)
{
    if (original.empty() || simplified.size() < 2)
        return 0.0f;

    double sumSq = 0.0;

    for (const auto& p : original)
    {
        float best = std::numeric_limits<float>::max();

        for (std::size_t i = 1; i < simplified.size(); ++i)
        {
            float d2 = pointToSegmentDistanceSquared(
                p, simplified[i - 1], simplified[i]);
            if (d2 < best)
            {
                best = d2;
            }
        }

        sumSq += static_cast<double>(best);
    }

    return static_cast<float>(sumSq / static_cast<double>(original.size()));
}

} // namespace

SimplificationMetrics simplifyContour(
    const Contour2D& input,
    const SimplificationConfig& config,
    Contour2D& output)
{
    output = Contour2D{};

    SimplificationMetrics metrics;
    metrics.originalPointCount = static_cast<int>(input.points.size());

    if (input.points.empty() ||
        config.method == SimplificationMethod::None)
    {
        output = input;
        metrics.simplifiedPointCount = metrics.originalPointCount;
        metrics.reductionRatio = (metrics.originalPointCount > 0)
                                     ? 1.0f
                                     : 0.0f;
        metrics.meanSquaredError = 0.0f;
        return metrics;
    }

    std::vector<cv::Point2f> simplified;

    if (config.method == SimplificationMethod::DouglasPeucker)
    {
        simplified = douglasPeucker(input.points, config.epsilon);
        output.simplificationEpsilon = config.epsilon;
    }
    else if (config.method == SimplificationMethod::UniformResample)
    {
        simplified = uniformResample(input.points, config.targetPointCount);
        output.simplificationEpsilon = 0.0f;
    }

    output.points = std::move(simplified);
    updateContourStats(output);

    metrics.simplifiedPointCount = static_cast<int>(output.points.size());
    metrics.reductionRatio = (metrics.originalPointCount > 0)
                                 ? static_cast<float>(metrics.simplifiedPointCount) /
                                       static_cast<float>(metrics.originalPointCount)
                                 : 0.0f;

    metrics.meanSquaredError = computeMeanSquaredError(input.points, output.points);

    output.originalPointCount = metrics.originalPointCount;

    return metrics;
}

} // namespace sketch3d


