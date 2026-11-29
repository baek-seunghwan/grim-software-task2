#include "CircleCanvas.h"

#include <algorithm>

BEGIN_MESSAGE_MAP(CircleCanvas, CWnd)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_WM_CAPTURECHANGED()
    ON_WM_CANCELMODE()
END_MESSAGE_MAP()

std::optional<circle::Circle> CircleCanvas::currentCircle() const noexcept {
    if (m_pointCount == m_points.size()) {
        return circle::circleThrough(m_points);
    }
    return std::nullopt;
}

void CircleCanvas::setStyle(int radius, int thickness) {
    m_markerRadius = radius;
    m_thickness = thickness;
    Invalidate(FALSE);
}

void CircleCanvas::setInteractionEnabled(bool enabled) {
    m_interactionEnabled = enabled;
    if (!enabled) {
        finishDrag();
    }
}

void CircleCanvas::setPoints(const circle::Points& points) {
    m_points = points;
    m_pointCount = points.size();
    notifySceneChanged();
}

void CircleCanvas::reset() {
    finishDrag();
    m_pointCount = 0;
    notifySceneChanged();
}

void CircleCanvas::notifySceneChanged() {
    Invalidate(FALSE);
    GetParent()->SendMessage(kSceneChanged);
}

void CircleCanvas::OnPaint() {
    CPaintDC dc(this);
    CRect client;
    GetClientRect(&client);
    const int width = client.Width();
    const int height = client.Height();
    if (width <= 0 || height <= 0) {
        return;
    }

    if (m_bitmap.IsNull() || m_bitmap.GetWidth() != width || m_bitmap.GetHeight() != height) {
        m_bitmap.Destroy();
        if (!m_bitmap.Create(width, -height, 32)) {
            return;
        }
    }

    constexpr int bytesPerPixel = 4;
    const circle::Raster target{
        static_cast<std::uint32_t*>(m_bitmap.GetBits()),
        width, height, m_bitmap.GetPitch() / bytesPerPixel,
    };
    circle::clear(target, 0x00F8FAFD);
    if (const auto shape = currentCircle()) {
        circle::drawOutline(target, *shape, m_thickness, 0x00203351);
    }
    for (std::size_t i = 0; i < m_pointCount; ++i) {
        circle::drawMarker(target, m_points[i], m_markerRadius, kPointColors[i]);
    }
    m_bitmap.Draw(dc.GetSafeHdc(), 0, 0);
}

BOOL CircleCanvas::OnEraseBkgnd(CDC*) {
    return TRUE;
}

void CircleCanvas::OnLButtonDown(UINT, CPoint cursor) {
    CRect client;
    GetClientRect(&client);
    if (!m_interactionEnabled || !client.PtInRect(cursor)) {
        return;
    }

    const int x = static_cast<int>(cursor.x);
    const int y = static_cast<int>(cursor.y);
    if (m_pointCount < m_points.size()) {
        m_points[m_pointCount++] = {x, y};
        notifySceneChanged();
        return;
    }

    std::int64_t nearestDistance = m_markerRadius * m_markerRadius;
    std::optional<std::size_t> nearest;
    for (std::size_t i = 0; i < m_pointCount; ++i) {
        const std::int64_t dx = static_cast<std::int64_t>(x) - m_points[i].x;
        const std::int64_t dy = static_cast<std::int64_t>(y) - m_points[i].y;
        const auto distance = dx * dx + dy * dy;
        if (distance <= nearestDistance) {
            nearest = i;
            nearestDistance = distance;
        }
    }
    if (nearest) {
        m_draggedPoint = nearest;
        const auto& center = m_points[*nearest];
        m_dragOffset = {x - center.x, y - center.y};
        SetCapture();
    }
}

void CircleCanvas::OnMouseMove(UINT flags, CPoint cursor) {
    if (!m_draggedPoint) {
        return;
    }
    if ((flags & MK_LBUTTON) != 0) {
        moveDraggedPoint(cursor);
    } else {
        finishDrag();
    }
}

void CircleCanvas::OnLButtonUp(UINT, CPoint cursor) {
    if (m_draggedPoint) {
        moveDraggedPoint(cursor);
        finishDrag();
    }
}

void CircleCanvas::moveDraggedPoint(CPoint cursor) {
    CRect client;
    GetClientRect(&client);
    if (client.IsRectEmpty()) {
        return;
    }

    const circle::Point next{
        std::clamp(static_cast<int>(cursor.x) - m_dragOffset.x, 0, client.Width() - 1),
        std::clamp(static_cast<int>(cursor.y) - m_dragOffset.y, 0, client.Height() - 1),
    };
    auto& center = m_points[*m_draggedPoint];
    if (!(next == center)) {
        center = next;
        notifySceneChanged();
    }
}

void CircleCanvas::finishDrag() {
    m_draggedPoint.reset();
    const HWND window = GetSafeHwnd();
    if (window && ::GetCapture() == window) {
        ::ReleaseCapture();
    }
}

void CircleCanvas::OnCaptureChanged(CWnd* window) {
    m_draggedPoint.reset();
    CWnd::OnCaptureChanged(window);
}

void CircleCanvas::OnCancelMode() {
    finishDrag();
    CWnd::OnCancelMode();
}
