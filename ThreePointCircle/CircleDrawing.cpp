#include "CircleDrawing.h"

#include <algorithm>
#include <cmath>

namespace circle {

std::optional<Circle> circleThrough(const Points& points) noexcept {
    // 첫 점을 원점으로 옮겨 두 수직이등분선의 교점을 구한다.
    const Point origin = points[0];
    const double bx = static_cast<double>(points[1].x) - origin.x;
    const double by = static_cast<double>(points[1].y) - origin.y;
    const double cx = static_cast<double>(points[2].x) - origin.x;
    const double cy = static_cast<double>(points[2].y) - origin.y;
    const double determinant = 2.0 * (bx * cy - by * cx);
    if (determinant == 0.0) {
        return std::nullopt;
    }

    const double bSquared = bx * bx + by * by;
    const double cSquared = cx * cx + cy * cy;
    const double x = (bSquared * cy - cSquared * by) / determinant;
    const double y = (bx * cSquared - cx * bSquared) / determinant;
    return Circle{origin.x + x, origin.y + y, std::hypot(x, y)};
}

namespace {

int clipIndex(double index, int limit) noexcept {
    return static_cast<int>(std::clamp(index, 0.0, static_cast<double>(limit)));
}

void drawBand(Raster target, double centerX, double centerY, double innerRadius,
              double outerRadius, std::uint32_t color) noexcept {
    const bool isOutline = innerRadius > 0.0;
    const int firstRow = clipIndex(std::ceil(centerY - outerRadius), target.height);
    const int pastRow = clipIndex(std::floor(centerY + outerRadius) + 1, target.height);
    for (int y = firstRow; y < pastRow; ++y) {
        const double dy = std::abs(y - centerY);
        if (dy > outerRadius || (isOutline && dy == outerRadius)) {
            continue;
        }

        // r² - dy²를 인수분해해 원이 클 때도 가까운 두 제곱값을 빼지 않는다.
        const double outerSpan = std::sqrt((outerRadius - dy) * (outerRadius + dy));
        const double first = centerX - outerSpan;
        const double last = centerX + outerSpan;
        const int left = clipIndex(isOutline ? std::floor(first) + 1 : std::ceil(first), target.width);
        const int right = clipIndex(isOutline ? std::ceil(last) : std::floor(last) + 1, target.width);
        if (left >= right) {
            continue;
        }
        auto* row = target.row(y);
        if (dy >= innerRadius) {
            std::fill(row + left, row + right, color);
            continue;
        }

        const double innerSpan = std::sqrt((innerRadius - dy) * (innerRadius + dy));
        const int holeLeft = std::clamp(
            clipIndex(std::floor(centerX - innerSpan) + 1, target.width), left, right);
        const int holeRight = std::clamp(
            clipIndex(std::ceil(centerX + innerSpan), target.width), holeLeft, right);
        std::fill(row + left, row + holeLeft, color);
        std::fill(row + holeRight, row + right, color);
    }
}

} // namespace

void clear(Raster target, std::uint32_t color) noexcept {
    for (int y = 0; y < target.height; ++y) {
        std::fill_n(target.row(y), target.width, color);
    }
}

void drawMarker(Raster target, Point center, int radius, std::uint32_t color) noexcept {
    drawBand(target, center.x, center.y, 0.0, radius, color);
}

void drawOutline(Raster target, const Circle& shape, int thickness, std::uint32_t color) noexcept {
    // 작은 원도 내부가 보이도록 선 두께가 넘치는 부분은 바깥쪽으로 보낸다.
    const double inner = std::max(std::min(1.0, shape.radius), shape.radius - thickness / 2.0);
    drawBand(target, shape.x, shape.y, inner, inner + thickness, color);
}

} // namespace circle
