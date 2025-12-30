#pragma once
#include <afxwin.h>
#include "TradingView.h"

class CMainFrame : public CFrameWnd
{
	
protected: 
	CMainFrame() noexcept;
	DECLARE_DYNCREATE(CMainFrame)

public:
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

protected:
	CTradingView* m_pView;

protected:
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	DECLARE_MESSAGE_MAP()
};
