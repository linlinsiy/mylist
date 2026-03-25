#pragma once
#include "afxcmn.h"

class COrderList : 	public CListCtrl
{
    DECLARE_DYNAMIC(COrderList)
public:
	COrderList(void);
	virtual ~COrderList(void);

	bool	Init();
	void    QueryOrder();

	static int CALLBACK SortProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

DECLARE_MESSAGE_MAP()
	afx_msg	void OnColumnClick(NMHDR *pNMHDR, LRESULT *pResult);
};

