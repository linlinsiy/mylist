#include "stdafx.h"
#include "mylist.h"
#include "UserMsgs.h"
#include "OptionTraderSpi.h"
#include "OrderList.h"

extern COrder  gInvestorOrder;
extern int     gOrder_num ;

extern CRITICAL_SECTION g_csInvestorOrder;

static bool  bAsc;
static int   iSorted ;

IMPLEMENT_DYNAMIC(COrderList, CListCtrl)
BEGIN_MESSAGE_MAP(COrderList,  CListCtrl)
	ON_NOTIFY_REFLECT(LVN_COLUMNCLICK, OnColumnClick)
END_MESSAGE_MAP()


COrderList::COrderList(void)
{
	bAsc = true;
	iSorted = 0;
}


COrderList::~COrderList(void)
{
}

bool COrderList::Init()
{
	ModifyStyle(0,LVS_SINGLESEL|LVS_REPORT);
	ModifyStyle(LVS_SINGLESEL|LVS_LIST|LVS_ICON|LVS_SMALLICON|LVS_OWNERDRAWFIXED ,LVS_REPORT); //here the CListCtrl is set to report-style

//  SetExtendedStyle(GetExtendedStyle() | LVS_EX_INFOTIP);
	SetExtendedStyle(GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES); 

	InsertColumn(0, _T("报单编号"), LVCFMT_LEFT, 100);   
    InsertColumn(1, _T("合约"), LVCFMT_LEFT, 120);   
    InsertColumn(2, _T("报单价格"), LVCFMT_LEFT, 120);   
    InsertColumn(3, _T("报单数量"), LVCFMT_LEFT, 80);     
	InsertColumn(4, _T("报单时间"), LVCFMT_LEFT, 100);  
	InsertColumn(5, _T("挂单状态"), LVCFMT_LEFT, 150);  
/*
	InsertItem(LVIF_TEXT | LVIF_PARAM, 1, _T("world"), 0, 0, 0, 0);

	SetItemText(0, 0, _T("123"));   
	SetItemText(0, 1, _T("C++"));   
    SetItemText(0, 2, _T("4"));   
    SetItemText(0, 3, _T("3"));
*/
	return true;
}
void COrderList::QueryOrder()
{

	int num;
	char sOrderID[10];
	char sprice[20];
	char svolume[10];

	struct COrder_s *pOrder;
	int item = 0, col = 0, nitem = 0;

	LVFINDINFO find;
	find.flags = LVFI_PARAM;

//	UpdateData(TRUE);
//	DeleteAllItems();

	EnterCriticalSection(&g_csInvestorOrder);
	for( num=0; num<gOrder_num; num++){


			pOrder = &gInvestorOrder[num];
			find.lParam = (LPARAM)pOrder;
			item = FindItem(&find);
			if (item == -1){
				 gInvestorOrder[num].status = NEW_ORDER;
				 continue;
			}
			gInvestorOrder[num].item = item;
	}

	item = 0; nitem = GetItemCount();
    for( num=0; num<gOrder_num; num++){
		if(gInvestorOrder[num].status == OLD_ORDER)
			continue;

		INT olen = MultiByteToWideChar(CP_UTF8, 0, gInvestorOrder[num].OrderSysID, strlen(gInvestorOrder[num].OrderSysID)+1, 0, 0);
		TCHAR *tOrderID = new TCHAR[olen+1];
		MultiByteToWideChar(CP_UTF8, 0, gInvestorOrder[num].OrderSysID,strlen(gInvestorOrder[num].OrderSysID)+1,tOrderID,olen+1);

		
		INT len = MultiByteToWideChar(CP_UTF8, 0, gInvestorOrder[num].InstrumentID, strlen(gInvestorOrder[num].InstrumentID)+1, 0, 0);
		TCHAR *tInstrumentID = new TCHAR[len+1];
		MultiByteToWideChar(CP_UTF8, 0, gInvestorOrder[num].InstrumentID,strlen(gInvestorOrder[num].InstrumentID)+1, tInstrumentID,len+1);

		memset(sprice,0x0, 20);
		sprintf_s(sprice,"%f",gInvestorOrder[num].LimitPrice );

		INT plen = MultiByteToWideChar(CP_UTF8, 0, sprice, strlen(sprice)+1, 0, 0);
		TCHAR *tPrice = new TCHAR[plen+1];
		MultiByteToWideChar(CP_UTF8, 0, sprice,strlen(sprice)+1, tPrice,plen+1);

  		memset(svolume, 0x0, 10);
		sprintf_s(svolume,"%d",gInvestorOrder[num].VolumeTotalOriginal);
	  
		INT slen = MultiByteToWideChar(CP_UTF8, 0, svolume, strlen(svolume)+1, 0, 0);
		TCHAR *tVolumeTotalOriginal = new TCHAR[slen+1];
		MultiByteToWideChar(CP_UTF8, 0, svolume,strlen(svolume)+1, tVolumeTotalOriginal,plen+1);

		INT tlen = MultiByteToWideChar(CP_UTF8, 0, gInvestorOrder[num].ActiveTime, strlen(gInvestorOrder[num].ActiveTime)+1, 0, 0);
		TCHAR *tActiveTime = new TCHAR[tlen+1];
		MultiByteToWideChar(CP_UTF8, 0, gInvestorOrder[num].ActiveTime,strlen(gInvestorOrder[num].ActiveTime)+1, tActiveTime,tlen+1);


		slen = MultiByteToWideChar(CP_ACP, 0, gInvestorOrder[num].StatusMsg, strlen(gInvestorOrder[num].StatusMsg)+1, 0, 0);
		TCHAR *tStatusMsg = new TCHAR[slen+1];
		MultiByteToWideChar(CP_ACP, 0, gInvestorOrder[num].StatusMsg,strlen(gInvestorOrder[num].StatusMsg)+1, tStatusMsg,slen+1);

		if( gInvestorOrder[num].status == UPDATE_ORDER )
			item = gInvestorOrder[num].item;
		else if ( gInvestorOrder[num].status == NEW_ORDER ){
			item = nitem;
			InsertItem(item, tOrderID);
		}

		SetItemText(item, 1, tInstrumentID); 
		SetItemText(item, 2, tPrice); 
		SetItemText(item, 3, tVolumeTotalOriginal); 
		SetItemText(item, 4, tActiveTime ); 
		SetItemText(item, 5, tStatusMsg ); 

		SetItemData(item,(DWORD_PTR)&gInvestorOrder[num]);  
		if ( gInvestorOrder[num].status == NEW_ORDER ){
			 gInvestorOrder[num].status = OLD_ORDER;
			 nitem ++;
		}
		else if  ( gInvestorOrder[num].status == UPDATE_ORDER )
			gInvestorOrder[num].status = OLD_ORDER;

		delete tOrderID;
		delete tInstrumentID; 
		delete tPrice; 
		delete tVolumeTotalOriginal; 
		delete tActiveTime; 
				
	}
	LeaveCriticalSection(&g_csInvestorOrder);
//		UpdateData(FALSE);

}

void COrderList::OnColumnClick(NMHDR *pNMHDR, LRESULT *pResult) 
{ 

	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR; 

	SetRedraw(FALSE);
	if (pNMListView->iSubItem==iSorted){
        bAsc =  !bAsc;
    }
	iSorted=pNMListView->iSubItem; 

	SortItems(SortProc, pNMListView->iSubItem);

	//redraw
	SetRedraw(TRUE);
	Invalidate(FALSE);
	*pResult = 0;

}


int COrderList::SortProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	int iResult=0;
	
	struct COrder_s* pOrder1 = (COrder_s*)lParam1;
	struct COrder_s* pOrder2 = (COrder_s*)lParam2;

	if( iSorted < 0 )return 0 ;
 

	switch (LOWORD(lParamSort)){
	  case 0:
//		  iResult = pInvestorPosition1->InstrumentID.CompareNoCase(pInvestorPosition1->InstrumentID);
		  break;

	  case 1:
//		  iResult = CompareUnsigned( pInvestorPosition1->PositionProfit,pInvestorPosition2->PositionProfit);
		  iResult = pOrder1->InstrumentID > pOrder2->InstrumentID ? 1 : -1 ;
		  break;

	  case 2:
		  iResult = pOrder1->LimitPrice > pOrder2->LimitPrice ? 1 : -1 ;
		  break;

	  case 3:
		  iResult =  pOrder1->VolumeTotalOriginal > pOrder2->VolumeTotalOriginal ? 1 : -1 ;
		  break;

      case 4:
		  iResult =  pOrder1->ActiveTime > pOrder2->ActiveTime ? 1 : -1 ;
		  break;

	  default: 
		  iResult = 0;

	}


	if (HIWORD(lParamSort))
		iResult = -iResult;

    if( bAsc )
		return iResult;
	else
		return -iResult;
}



