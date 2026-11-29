#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace circle {

struct Point {
    int x = 0;
    int y = 0;

    bool operator==(const Point& other) const noexcept {
        return x == other.x && y == other.y;
    }
};

using Points = std::array<Point, 3>;

struct Circle {
    double x;
    double y;
    double radius;
};

std::optional<Circle> circleThrough(const Points& points) noexcept;

// 32비트 BGRX 버퍼의 행 간격을 픽셀 단위로 보관한다.
struct Raster {
    std::uint32_t* pixels;
    int width;
    int height;
    int stride;

    std::uint32_t* row(int y) const noexcept {
        return pixels + static_cast<std::ptrdiff_t>(y) * stride;
    }
};

void clear(Raster target, std::uint32_t color) noexcept;
void drawMarker(Raster target, Point center, int radius, std::uint32_t color) noexcept;
void drawOutline(Raster target, const Circle& shape, int thickness, std::uint32_t color) noexcept;

} // namespace circle
