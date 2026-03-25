#pragma once
#include "afxcmn.h"
#include "OptionTraderSpi.h"

class CMKListView : public CListCtrl
{
	DECLARE_DYNAMIC(CMKListView)
public:
	CMKListView(void);
	~CMKListView(void);
	
	void    QueryMarketData();

	TThostFtdcInstrumentIDType	m_InstrumentGroup;
	TThostFtdcInstrumentIDType	m_YearMonth;


	static int CALLBACK SortProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

DECLARE_MESSAGE_MAP()
	afx_msg	void OnColumnClick(NMHDR *pNMHDR, LRESULT *pResult);
};

