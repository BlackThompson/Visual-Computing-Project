#include "core/contour.hpp"

#include <limits>
#include <cmath>

namespace sketch3d
{

float computeContourLength(const std::vector<cv::Point2f>& pts)
{
    if (pts.size() < 2)
        return 0.0f;

    float length = 0.0f;
    for (std::size_t i = 1; i < pts.size(); ++i)
    {
        const cv::Point2f& p0 = pts[i - 1];
        const cv::Point2f& p1 = pts[i];
        const float dx = p1.x - p0.x;
        const float dy = p1.y - p0.y;
        length += std::sqrt(dx * dx + dy * dy);
    }
    return length;
}

cv::Rect2f computeBoundingBox(const std::vector<cv::Point2f>& pts)
{
    if (pts.empty())
        return cv::Rect2f();

    float minX = std::numeric_limits<float>::max();
    float minY = std::numeric_limits<float>::max();
    float maxX = std::numeric_limits<float>::lowest();
    float maxY = std::numeric_limits<float>::lowest();

    for (const auto& p : pts)
    {
        if (p.x < minX) minX = p.x;
        if (p.y < minY) minY = p.y;
        if (p.x > maxX) maxX = p.x;
        if (p.y > maxY) maxY = p.y;
    }

    return cv::Rect2f(minX, minY, maxX - minX, maxY - minY);
}

void updateContourStats(Contour2D& contour)
{
    contour.length = computeContourLength(contour.points);
    contour.bbox = computeBoundingBox(contour.points);
    if (contour.originalPointCount == 0)
        contour.originalPointCount = static_cast<int>(contour.points.size());
}

} // namespace sketch3d


