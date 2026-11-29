#include "CircleDialog.h"
#include "resource.h"

#include <exception>

namespace {

constexpr std::array<int, 3> kCoordinateLabels{IDC_POINT_1, IDC_POINT_2, IDC_POINT_3};
constexpr int kMaximumStyleValue = 999;
constexpr UINT kStyleDigits = 3;

std::optional<int> readStyleValue(const CWnd& dialog, int control) {
    CString text;
    dialog.GetDlgItemText(control, text);
    text.Trim();

    int value = 0;
    for (int i = 0; i < text.GetLength(); ++i) {
        const auto digit = text[i];
        if (digit < L'0' || digit > L'9') {
            return std::nullopt;
        }
        value = value * 10 + digit - L'0';
        if (value > kMaximumStyleValue) {
            return std::nullopt;
        }
    }
    if (value == 0) {
        return std::nullopt;
    }
    return value;
}

} // namespace

BEGIN_MESSAGE_MAP(CircleDialog, CDialogEx)
    ON_WM_DESTROY()
    ON_WM_CTLCOLOR()
    ON_EN_CHANGE(IDC_MARKER_RADIUS, &CircleDialog::OnStyleChanged)
    ON_EN_CHANGE(IDC_OUTLINE_THICKNESS, &CircleDialog::OnStyleChanged)
    ON_BN_CLICKED(IDC_RESET, &CircleDialog::OnReset)
    ON_BN_CLICKED(IDC_RANDOM_MOVE, &CircleDialog::OnRandomMove)
    ON_MESSAGE(CircleCanvas::kSceneChanged, &CircleDialog::OnCanvasChanged)
    ON_MESSAGE(RandomMove::kFrameReady, &CircleDialog::OnRandomFrame)
END_MESSAGE_MAP()

CircleDialog::CircleDialog() : CDialogEx(IDD_CIRCLE_DIALOG) {}

BOOL CircleDialog::OnInitDialog() {
    CDialogEx::OnInitDialog();
    if (!m_canvas.SubclassDlgItem(IDC_CANVAS, this)) {
        EndDialog(IDCANCEL);
        return FALSE;
    }

    SendDlgItemMessage(IDC_MARKER_RADIUS, EM_SETLIMITTEXT, kStyleDigits);
    SendDlgItemMessage(IDC_OUTLINE_THICKNESS, EM_SETLIMITTEXT, kStyleDigits);
    SetDlgItemInt(IDC_MARKER_RADIUS, CircleCanvas::kDefaultRadius, FALSE);
    SetDlgItemInt(IDC_OUTLINE_THICKNESS, CircleCanvas::kDefaultThickness, FALSE);
    m_initialized = true;
    refreshControls();
    return TRUE;
}

void CircleDialog::OnOK() {
    // 입력칸의 Enter로 모달 대화 상자가 닫히지 않도록 한다.
    OnStyleChanged();
}

void CircleDialog::OnDestroy() {
    ++m_generation;
    m_random.stop();
    m_initialized = false;
    CDialogEx::OnDestroy();
}

void CircleDialog::OnStyleChanged() {
    if (!m_initialized) {
        return;
    }

    const auto radius = readStyleValue(*this, IDC_MARKER_RADIUS);
    const auto thickness = readStyleValue(*this, IDC_OUTLINE_THICKNESS);
    m_styleValid = radius.has_value() && thickness.has_value();
    if (m_styleValid) {
        m_canvas.setStyle(*radius, *thickness);
    }
    refreshControls();
}

void CircleDialog::OnReset() {
    ++m_generation;
    m_random.stop();
    m_moving = false;
    m_displayedFrames = 0;
    m_canvas.reset();
}

void CircleDialog::OnRandomMove() {
    if (m_moving || !m_styleValid || !m_canvas.currentCircle()) {
        return;
    }

    CRect client;
    m_canvas.GetClientRect(&client);
    const RandomMove::Area area{client.Width(), client.Height(), m_canvas.markerRadius()};
    try {
        m_random.start(GetSafeHwnd(), ++m_generation, area, m_canvas.points());
    } catch (const std::exception&) {
        SetDlgItemText(IDC_STATUS, L"랜덤 이동을 시작하지 못했습니다. 다시 시도해 주세요.");
        return;
    }
    m_displayedFrames = 0;
    m_moving = true;
    refreshControls();
}

LRESULT CircleDialog::OnCanvasChanged(WPARAM, LPARAM) {
    if (!m_moving) {
        m_displayedFrames = 0;
    }
    refreshControls();
    return 0;
}

LRESULT CircleDialog::OnRandomFrame(WPARAM generation, LPARAM index) {
    if (!m_moving || generation != m_generation || index != static_cast<LPARAM>(m_displayedFrames)) {
        return 0;
    }

    const auto points = m_random.frame(m_displayedFrames);
    ++m_displayedFrames;
    m_canvas.setPoints(points);
    if (m_displayedFrames == RandomMove::kFrameCount) {
        m_random.stop();
        m_moving = false;
        refreshControls();
    }
    return 0;
}

void CircleDialog::refreshControls() {
    const auto& points = m_canvas.points();
    const auto count = m_canvas.pointCount();
    for (std::size_t i = 0; i < kCoordinateLabels.size(); ++i) {
        CString label;
        const int number = static_cast<int>(i + 1);
        if (i < count) {
            label.Format(L"점 %d   (%d, %d)", number, points[i].x, points[i].y);
        } else {
            label.Format(L"점 %d   —", number);
        }
        SetDlgItemText(kCoordinateLabels[i], label);
    }

    const bool hasCircle = m_canvas.currentCircle().has_value();
    m_canvas.setInteractionEnabled(m_styleValid && !m_moving);
    GetDlgItem(IDC_RANDOM_MOVE)->EnableWindow(hasCircle && m_styleValid && !m_moving);

    const int frameCount = static_cast<int>(RandomMove::kFrameCount);
    CString status;
    if (!m_styleValid) {
        status = L"점 반지름과 원 두께에 1~999 사이의 정수를 입력하세요.";
    } else if (m_moving) {
        status.Format(L"랜덤 이동 중 (%d/%d)", static_cast<int>(m_displayedFrames), frameCount);
    } else if (m_displayedFrames == RandomMove::kFrameCount) {
        status.Format(L"랜덤 이동 완료 (%d/%d)", frameCount, frameCount);
    } else if (count < points.size()) {
        status.Format(L"그리기 영역을 클릭해 점을 찍으세요. (%d/3)", static_cast<int>(count));
    } else if (!hasCircle) {
        status = L"세 점이 겹쳤거나 일직선입니다. 점 하나를 드래그해 주세요.";
    } else {
        status = L"점 안쪽을 누른 채 드래그하면 원이 따라 움직입니다.";
    }
    SetDlgItemText(IDC_STATUS, status);
}

HBRUSH CircleDialog::OnCtlColor(CDC* dc, CWnd* window, UINT type) {
    const HBRUSH brush = CDialogEx::OnCtlColor(dc, window, type);
    if (type == CTLCOLOR_STATIC) {
        for (std::size_t i = 0; i < kCoordinateLabels.size(); ++i) {
            if (window->GetDlgCtrlID() == kCoordinateLabels[i]) {
                const auto color = CircleCanvas::kPointColors[i];
                dc->SetTextColor(RGB((color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF));
                break;
            }
        }
    }
    return brush;
}
