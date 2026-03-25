#include "stdafx.h"
#include "mylist.h"
#include "AccountList.h"
#include "OptionTraderSpi.h"

extern struct AccountInfo_s gAccountInfo;
extern CRITICAL_SECTION g_csAccountInfo;

IMPLEMENT_DYNAMIC(CAccountList, CListCtrl)

CAccountList::CAccountList(void)
{
}


CAccountList::~CAccountList(void)
{
}


bool CAccountList::Init()
{
	CRect rc;   

	GetClientRect(&rc);  

	ModifyStyle(0,LVS_SINGLESEL|LVS_REPORT);
	ModifyStyle(LVS_SINGLESEL|LVS_LIST|LVS_ICON|LVS_SMALLICON|LVS_OWNERDRAWFIXED ,LVS_REPORT); //here the CListCtrl is set to report-style
	SetExtendedStyle(GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES); 
//	SetExtendedStyle(GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES |LVS_EX_CHECKBOXES |LVS_EDITLABELS ); 

	InsertColumn(0, _T("项目"),LVCFMT_CENTER, rc.Width()/2, 0);
	InsertColumn(1, _T("值"),LVCFMT_CENTER, rc.Width()/2, 1);

	InsertItem(0, _T("可用资金"));
	InsertItem(1, _T("静态权益"));
	InsertItem(2, _T("动态权益"));
	InsertItem(3, _T("持仓盈亏"));
	InsertItem(4, _T("当前保证金"));


	return true;
}

void CAccountList::QueryAccountInfo()
{
	char str[20];
	int i;

	EnterCriticalSection(&g_csAccountInfo);

	for(i = 0; i < 5 ; i ++ ){
	    memset(str,0x0, 20);
		switch ( i ){
		   case 0: sprintf_s(str,"%f",gAccountInfo.Available ); break;
		   case 1: sprintf_s(str,"%f",gAccountInfo.PreBalance ); break;
		   case 2: sprintf_s(str,"%f",gAccountInfo.Balance ); break;
		   case 3: sprintf_s(str,"%f",gAccountInfo.PositionProfit ); break;
		   case 4: sprintf_s(str,"%f",gAccountInfo.CurrMargin ); break;
		}

	    INT len = MultiByteToWideChar(CP_UTF8, 0, str, strlen(str)+1, 0, 0);
	    TCHAR *tstr = new TCHAR[len+1];
	    MultiByteToWideChar(CP_UTF8, 0, str,strlen(str)+1, tstr,len+1);

	    SetItemText(i, 1, tstr ); 
	    delete tstr;
	}
	LeaveCriticalSection(&g_csAccountInfo);
}