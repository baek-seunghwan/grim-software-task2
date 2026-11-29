#pragma once

#include <afxwin.h>
#include <atlimage.h>

#include "CircleDrawing.h"

class CircleCanvas final : public CWnd {
public:
    static constexpr UINT kSceneChanged = WM_APP + 1;
    static constexpr int kDefaultRadius = 8;
    static constexpr int kDefaultThickness = 3;
    static constexpr std::array<std::uint32_t, 3> kPointColors{
        0x002559B3, 0x000B7169, 0x00A64819,
    };

    const circle::Points& points() const noexcept { return m_points; }
    std::size_t pointCount() const noexcept { return m_pointCount; }
    int markerRadius() const noexcept { return m_markerRadius; }
    std::optional<circle::Circle> currentCircle() const noexcept;

    void setStyle(int radius, int thickness);
    void setInteractionEnabled(bool enabled);
    void setPoints(const circle::Points& points);
    void reset();

protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* dc);
    afx_msg void OnLButtonDown(UINT flags, CPoint cursor);
    afx_msg void OnLButtonUp(UINT flags, CPoint cursor);
    afx_msg void OnMouseMove(UINT flags, CPoint cursor);
    afx_msg void OnCaptureChanged(CWnd* window);
    afx_msg void OnCancelMode();
    DECLARE_MESSAGE_MAP()

private:
    void notifySceneChanged();
    void moveDraggedPoint(CPoint cursor);
    void finishDrag();

    ATL::CImage m_bitmap;
    circle::Points m_points{};
    std::size_t m_pointCount = 0;
    std::optional<std::size_t> m_draggedPoint;
    circle::Point m_dragOffset;
    int m_markerRadius = kDefaultRadius;
    int m_thickness = kDefaultThickness;
    bool m_interactionEnabled = true;
};
