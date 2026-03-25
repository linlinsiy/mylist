#pragma once
#include "afxcmn.h"
class CAccountList : public CListCtrl
{
	DECLARE_DYNAMIC(CAccountList)
public:
	CAccountList(void);
	~CAccountList(void);
	bool	Init();
	void    QueryAccountInfo();
};

