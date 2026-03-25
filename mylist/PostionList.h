#pragma once
#include "afxcmn.h"
#include "OptionTraderSpi.h"

class CPostionList : public CListCtrl
{
	  DECLARE_DYNAMIC(CPostionList)
public:
	CPostionList(void);
	~CPostionList(void);

	bool	Init();
	void    QueryPosition();
	void    RefreshPosition(struct CPosition_s *Position);

//	static bool  m_bAsc;
//	static int   m_iSorted ;
	static int CALLBACK SortProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

DECLARE_MESSAGE_MAP()
	afx_msg	void OnColumnClick(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg	void OnItemchanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg	void OnEndlabeledit(NMHDR* pNMHDR, LRESULT* pResult);
};

