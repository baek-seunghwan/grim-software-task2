#pragma once

#include <afxwin.h>
#include <afxdialogex.h>

#include "CircleCanvas.h"
#include "RandomMove.h"

class CircleDialog final : public CDialogEx {
public:
    CircleDialog();

protected:
    BOOL OnInitDialog() override;
    void OnOK() override;
    afx_msg void OnDestroy();
    afx_msg void OnStyleChanged();
    afx_msg void OnReset();
    afx_msg void OnRandomMove();
    afx_msg LRESULT OnCanvasChanged(WPARAM, LPARAM);
    afx_msg LRESULT OnRandomFrame(WPARAM generation, LPARAM index);
    afx_msg HBRUSH OnCtlColor(CDC* dc, CWnd* window, UINT type);
    DECLARE_MESSAGE_MAP()

private:
    void refreshControls();

    CircleCanvas m_canvas;
    RandomMove m_random;
    WPARAM m_generation = 0;
    std::size_t m_displayedFrames = 0;
    bool m_initialized = false;
    bool m_styleValid = true;
    bool m_moving = false;
};
