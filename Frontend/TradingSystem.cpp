#include "TradingSystem.h"
#include "MainFrm.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

BEGIN_MESSAGE_MAP(CTradingSystemApp, CWinApp)
	ON_COMMAND(ID_APP_ABOUT, &CTradingSystemApp::OnAppAbout)
END_MESSAGE_MAP()

CTradingSystemApp::CTradingSystemApp() noexcept
{
	SetAppID(_T("TradingSystem.AppID.NoVersion"));
}

CTradingSystemApp theApp;

BOOL CTradingSystemApp::InitInstance()
{
	CWinApp::InitInstance();
	EnableTaskbarInteraction(FALSE);

	CMainFrame* pFrame = new CMainFrame;
	if (!pFrame)
		return FALSE;
	m_pMainWnd = pFrame;
	pFrame->LoadFrame(IDR_MAINFRAME, WS_OVERLAPPEDWINDOW | FWS_ADDTOTITLE, nullptr, nullptr);
	pFrame->ShowWindow(SW_SHOW);
	pFrame->UpdateWindow();

	return TRUE;
}

int CTradingSystemApp::ExitInstance()
{
	return CWinApp::ExitInstance();
}

void CTradingSystemApp::OnAppAbout()
{
	// Simple About Dialog
}
