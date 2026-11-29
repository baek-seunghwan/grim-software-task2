#include "CircleDialog.h"

#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

namespace {

class CircleApplication final : public CWinApp {
public:
    BOOL InitInstance() override {
        CWinApp::InitInstance();
        CircleDialog dialog;
        m_pMainWnd = &dialog;
        dialog.DoModal();
        m_pMainWnd = nullptr;
        return FALSE;
    }
};

CircleApplication application;

} // namespace
