#pragma once
#include "afxcmn.h"
#include "OptionTraderSpi.h"

class CStockMKListView : 	public CListCtrl
{
	DECLARE_DYNAMIC(CStockMKListView)
public:
	CStockMKListView(void);
	~CStockMKListView(void);

	void    QueryMarketData();

	static int CALLBACK SortProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

DECLARE_MESSAGE_MAP()
	afx_msg	void OnColumnClick(NMHDR *pNMHDR, LRESULT *pResult);
};

