#include "stdafx.h"
#include "mylist.h"
#include "PostionList.h"


extern CPosition gInvestorPosition;
extern int gPosition_num ;
extern int gNextOrderRef ;

extern CRITICAL_SECTION g_csInvestorPosition;


static bool  m_bAsc;
static int   m_iSorted ;

IMPLEMENT_DYNAMIC(CPostionList, CListCtrl)

BEGIN_MESSAGE_MAP(CPostionList,  CListCtrl)
	ON_NOTIFY_REFLECT(LVN_COLUMNCLICK, OnColumnClick)
	ON_NOTIFY_REFLECT(LVN_ITEMCHANGED,  OnItemchanged) 
	ON_NOTIFY_REFLECT(LVN_ENDLABELEDIT,  OnEndlabeledit) 
END_MESSAGE_MAP()

CPostionList::CPostionList(void)
{
	 m_bAsc = true;
	 m_iSorted = 0;
}



CPostionList::~CPostionList(void)
{
}

bool CPostionList::Init()
{
	ModifyStyle(0,LVS_SINGLESEL|LVS_REPORT);
	ModifyStyle(LVS_SINGLESEL|LVS_LIST|LVS_ICON|LVS_SMALLICON|LVS_OWNERDRAWFIXED ,LVS_REPORT); //here the CListCtrl is set to report-style
///	SetExtendedStyle(GetExtendedStyle() | LVS_EX_INFOTIP);
///	SetExtendedStyle(GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES); 
	SetExtendedStyle(GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES |LVS_EX_CHECKBOXES |LVS_EDITLABELS ); 


	InsertColumn(0, _T("合约"),LVCFMT_LEFT, 200);
	InsertColumn(1, _T("买卖"),LVCFMT_LEFT, 200);
	InsertColumn(2, _T("持仓均价"),LVCFMT_LEFT, 200);
	InsertColumn(3, _T("最新价"),LVCFMT_LEFT, 200);
	InsertColumn(4, _T("数量"),	LVCFMT_LEFT, 200);
	InsertColumn(5, _T("持仓盈亏"),	LVCFMT_LEFT, 200);
	/*
	InsertItem(LVIF_TEXT | LVIF_PARAM, 1, _T("world"), 0, 0, 0, 0);
	SetItemText(0, 0, _T("C++"));   
    SetItemText(0, 1, _T("4"));   
    SetItemText(0, 2, _T("3"));

	InsertItem(0, _T("Java"));   
    SetItemText(0, 1, _T("1"));   
    SetItemText(0, 2, _T("1")); 
		*/

	return true;
}

void CPostionList::QueryPosition()
{

	int pos_num;
	char sPostCostPrice[20];
	char sLastPrice[20];
	char sposition[10];
	char sPostProfit[20];

	int iItems = GetItemCount();

//	UpdateData(TRUE);
	
//	DeleteAllItems();

	if( iItems == 0){

	    EnterCriticalSection(&g_csInvestorPosition);

	    for( pos_num=0; pos_num<gPosition_num; pos_num++){
			 INT len = MultiByteToWideChar(CP_UTF8, 0, gInvestorPosition[pos_num].InstrumentID, strlen(gInvestorPosition[pos_num].InstrumentID)+1, 0, 0);
			 TCHAR *tInstrumentID = new TCHAR[len+1];
		     MultiByteToWideChar(CP_UTF8, 0, gInvestorPosition[pos_num].InstrumentID,strlen(gInvestorPosition[pos_num].InstrumentID)+1, tInstrumentID,len+1);

			memset(sPostCostPrice,0x0, 20);
			sprintf_s(sPostCostPrice,"%f",gInvestorPosition[pos_num].PostCostPrice);
			len = MultiByteToWideChar(CP_UTF8, 0, sPostCostPrice, strlen(sPostCostPrice)+1, 0, 0);
			TCHAR *tPostCostPrice = new TCHAR[len+1];
			MultiByteToWideChar(CP_UTF8, 0, sPostCostPrice,strlen(sPostCostPrice)+1, tPostCostPrice,len+1);

			memset(sLastPrice,0x0, 20);
			sprintf_s(sLastPrice,"%f",gInvestorPosition[pos_num].LastPrice);
			len = MultiByteToWideChar(CP_UTF8, 0, sLastPrice, strlen(sLastPrice)+1, 0, 0);
			TCHAR *tLastPrice = new TCHAR[len+1];
			MultiByteToWideChar(CP_UTF8, 0, sLastPrice,strlen(sLastPrice)+1, tLastPrice,len+1);

  			memset(sposition, 0x0, 10);
			sprintf_s(sposition,"%d",gInvestorPosition[pos_num].Position);
			INT slen = MultiByteToWideChar(CP_UTF8, 0, sposition, strlen(sposition)+1, 0, 0);
			TCHAR *tPosition = new TCHAR[slen+1];
			MultiByteToWideChar(CP_UTF8, 0, sposition,strlen(sposition)+1, tPosition,slen+1);

            if(gInvestorPosition[pos_num].PosiDirection == THOST_FTDC_PD_Long )
				gInvestorPosition[pos_num].PositionProfit = 
				( gInvestorPosition[pos_num].LastPrice - gInvestorPosition[pos_num].PostCostPrice ) * gInvestorPosition[pos_num].Position  * 10;
			else if (gInvestorPosition[pos_num].PosiDirection == THOST_FTDC_PD_Short )
				gInvestorPosition[pos_num].PositionProfit = 
				( gInvestorPosition[pos_num].PostCostPrice - gInvestorPosition[pos_num].LastPrice ) * gInvestorPosition[pos_num].Position * 10;

			memset(sPostProfit,0x0, 20);
			sprintf_s(sPostProfit,"%f",gInvestorPosition[pos_num].PositionProfit);
			len = MultiByteToWideChar(CP_UTF8, 0, sPostProfit, strlen(sPostProfit)+1, 0, 0);
			TCHAR *tPostProfit = new TCHAR[len+1];
			MultiByteToWideChar(CP_UTF8, 0, sPostProfit,strlen(sPostProfit)+1, tPostProfit,len+1);

			InsertItem(pos_num, tInstrumentID);
			if(gInvestorPosition[pos_num].PosiDirection == THOST_FTDC_PD_Long )
				SetItemText(pos_num, 1, _T("买"));
			else if (gInvestorPosition[pos_num].PosiDirection == THOST_FTDC_PD_Short )
				SetItemText(pos_num, 1, _T("    卖"));
			SetItemText(pos_num, 2, tPostCostPrice); 
			SetItemText(pos_num, 3, tLastPrice); 
			SetItemText(pos_num, 4, tPosition); 
			SetItemText(pos_num, 5, tPostProfit); 

			SetItemData(pos_num,(DWORD_PTR)&gInvestorPosition[pos_num]);  

			delete tInstrumentID;
			delete tPostCostPrice;
			delete tLastPrice;
			delete tPosition;
			delete tPostProfit;
		}

		LeaveCriticalSection(&g_csInvestorPosition);	
	}


//		UpdateData(FALSE);

}

void CPostionList::RefreshPosition(struct CPosition_s *Position)
{


	int pos_num;
	char sPostCostPrice[20];
	char sLastPrice[20];
	char sposition[10];
	int iItems = GetItemCount();

	LVFINDINFO find;
	find.flags = LVFI_PARAM;
	find.lParam = (LPARAM)Position;
	int Item = FindItem(&find);

	INT len;
	char sPostProfit[20];

	EnterCriticalSection(&g_csInvestorPosition);

    if(Position->PosiDirection == THOST_FTDC_PD_Long )
	    Position->PositionProfit = 
		   ( Position->LastPrice - Position->PostCostPrice ) * Position->Position * 10;
	else if (Position->PosiDirection == THOST_FTDC_PD_Short )
		Position->PositionProfit = 
		   ( Position->PostCostPrice - Position->LastPrice ) * Position->Position * 10;

	memset(sPostProfit,0x0, 20);
	sprintf_s(sPostProfit,"%f",Position->PositionProfit);
	len = MultiByteToWideChar(CP_UTF8, 0, sPostProfit, strlen(sPostProfit)+1, 0, 0);
	TCHAR *tPostProfit = new TCHAR[len+1];
	MultiByteToWideChar(CP_UTF8, 0, sPostProfit,strlen(sPostProfit)+1, tPostProfit,len+1);

	if( Position->query_status == NEW_POSITION){

			len = MultiByteToWideChar(CP_UTF8, 0, Position->InstrumentID, strlen(Position->InstrumentID)+1, 0, 0);
			TCHAR *tInstrumentID = new TCHAR[len+1];
		    MultiByteToWideChar(CP_UTF8, 0,Position->InstrumentID,strlen(Position->InstrumentID)+1, tInstrumentID,len+1);

			memset(sPostCostPrice,0x0, 20);
			sprintf_s(sPostCostPrice,"%f",Position->PostCostPrice);
			len = MultiByteToWideChar(CP_UTF8, 0, sPostCostPrice, strlen(sPostCostPrice)+1, 0, 0);
			TCHAR *tPostCostPrice = new TCHAR[len+1];
			MultiByteToWideChar(CP_UTF8, 0, sPostCostPrice,strlen(sPostCostPrice)+1, tPostCostPrice,len+1);

			memset(sLastPrice,0x0, 20);
			sprintf_s(sLastPrice,"%f",Position->LastPrice);
			len = MultiByteToWideChar(CP_UTF8, 0, sLastPrice, strlen(sLastPrice)+1, 0, 0);
			TCHAR *tLastPrice = new TCHAR[len+1];
			MultiByteToWideChar(CP_UTF8, 0, sLastPrice,strlen(sLastPrice)+1, tLastPrice,len+1);

  			memset(sposition, 0x0, 10);
			sprintf_s(sposition,"%d",Position->Position);
			INT slen = MultiByteToWideChar(CP_UTF8, 0, sposition, strlen(sposition)+1, 0, 0);
			TCHAR *tPosition = new TCHAR[slen+1];
			MultiByteToWideChar(CP_UTF8, 0, sposition,strlen(sposition)+1, tPosition,slen+1);

			InsertItem(iItems, tInstrumentID);
			if(Position->PosiDirection == THOST_FTDC_PD_Long )
				SetItemText(iItems, 1, _T("买"));
			else if (Position->PosiDirection == THOST_FTDC_PD_Short )
				SetItemText(iItems, 1, _T("    卖"));
			SetItemText(iItems, 2, tPostCostPrice); 
			SetItemText(iItems, 3, tLastPrice); 
			SetItemText(iItems, 4, tPosition); 
			SetItemText(iItems, 5, tPostProfit); 

			SetItemData(iItems,(DWORD_PTR)Position);  

			Position->query_status = QUERY_FINISH;

			delete tInstrumentID;
			delete tPostCostPrice;
			delete tLastPrice;
			delete tPosition;

			LeaveCriticalSection(&g_csInvestorPosition);
			return;
	}

	if (Item == -1){
		LeaveCriticalSection(&g_csInvestorPosition);	
		return;
	}

	if ( Position->Position == 0 ){
		 gPosition_num --;
		 DeleteItem(Item);
	}
	else{

	   memset(sLastPrice,0x0, 20);
	   sprintf_s(sLastPrice,"%f",Position->LastPrice);
	   INT len = MultiByteToWideChar(CP_UTF8, 0, sLastPrice, strlen(sLastPrice)+1, 0, 0);
	   TCHAR *tLastPrice = new TCHAR[len+1];
	   MultiByteToWideChar(CP_UTF8, 0, sLastPrice,strlen(sLastPrice)+1, tLastPrice,len+1);

  	   memset(sposition, 0x0, 10);
	   sprintf_s(sposition,"%d",Position->Position);

	   INT slen = MultiByteToWideChar(CP_UTF8, 0, sposition, strlen(sposition)+1, 0, 0);
	   TCHAR *tPosition = new TCHAR[slen+1];
	   MultiByteToWideChar(CP_UTF8, 0, sposition,strlen(sposition)+1, tPosition,slen+1);

	   SetItemText(Item, 3, tLastPrice); 
	   SetItemText(Item, 4, tPosition);
	   SetItemText(Item, 5, tPostProfit); 

	   delete tLastPrice;
	   delete tPosition;

	   Item = FindItem(&find);
	   if( Item > 0)
		   len ++;
	   else 
		   len --;
	}

	delete tPostProfit;
	LeaveCriticalSection(&g_csInvestorPosition);	
}

void CPostionList::OnColumnClick(NMHDR *pNMHDR, LRESULT *pResult) 
{ 

	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR; 

	SetRedraw(FALSE);
	if (pNMListView->iSubItem==m_iSorted){
        m_bAsc =  !m_bAsc;
    }
	m_iSorted=pNMListView->iSubItem; 

	SortItems(SortProc, pNMListView->iSubItem);
//	SortItems(SortProc, MAKELONG(pNMListView->iSubItem, (bSortAscending ? 0 : 0x0001)));

//	Invalidate();

	//redraw
	SetRedraw(TRUE);
	Invalidate(FALSE);
	*pResult = 0;

}

int CPostionList::SortProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	int iResult=0;
	
	struct CPosition_s* pInvestorPosition1 = (CPosition_s*)lParam1;
	struct CPosition_s* pInvestorPosition2 = (CPosition_s*)lParam2;

	if( m_iSorted < 0 )return 0 ;

	switch (LOWORD(lParamSort)){
	  case 0:
//		  iResult = pInvestorPosition1->InstrumentID.CompareNoCase(pInvestorPosition1->InstrumentID);
		  break;

	  case 1:
//		  iResult = CompareUnsigned( pInvestorPosition1->PositionProfit,pInvestorPosition2->PositionProfit);
		  iResult = pInvestorPosition1->SettlementPrice > pInvestorPosition2->SettlementPrice ? 1 : -1 ;
		  break;

	  case 2:
		  iResult = pInvestorPosition1->Position > pInvestorPosition2->Position  ? 1 : -1 ;
		  break;

	  default: 
		  iResult = 0;

	}
/*
	CQueryData* pQueryData1 = (CQueryData*)lParam1;
    CQueryData* pQueryData2 = (CQueryData*)lParam2;

	switch (LOWORD(lParamSort)){
		case 0:
			iResult = 0;
			break;

		case 1:
			iResult = 1;
			break;

		default: 
		  iResult = 0;
	}



	const CTempResult* item1 = (CTempResult*)lParam1;
	const CTempResult* item2 = (CTempResult*)lParam2;

	int iResult;
	switch (LOWORD(lParamSort)){
	  case 0:
		  iResult = item1->name.CompareNoCase(item2->name);
		  break;

	  case 1:
		  iResult = item1->desc.CompareNoCase(item2->desc);
		  break;

	  case 2:
		  iResult = CompareUnsigned(item1->price, item2->price);
		  break;

	  default: 
		  iResult = 0;

	}
*/

	if (HIWORD(lParamSort))
		iResult = -iResult;

    if( m_bAsc )
		return iResult;
	else
		return -iResult;
}

void CPostionList::OnItemchanged(NMHDR *pNMHDR, LRESULT *pResult) 
{ 

	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR; 

    if (pNMListView->uOldState == 0 && pNMListView->uNewState == 0)
         return;    // No change 



	// Old check box state
     BOOL bPrevState = (BOOL)(((pNMListView->uOldState & 
                 LVIS_STATEIMAGEMASK)>>12)-1);  
     if (bPrevState < 0)    // On startup there's no previous state 
         bPrevState = 0; // so assign as false (unchecked) 

    // New check box state
     BOOL bChecked = 
          (BOOL)(((pNMListView->uNewState &LVIS_STATEIMAGEMASK)>>12)-1);   
     if (bChecked < 0) // On non-checkbox notifications assume false
         bChecked = 0;  

    if (bPrevState == bChecked) // No change in check box
         return;    // Now bChecked holds the new check box state 



//	Invalidate();
	*pResult = 0;

}


void CPostionList::OnEndlabeledit(NMHDR *pNMHDR, LRESULT *pResult) 
{ 

   LV_DISPINFO* pDispInfo = (LV_DISPINFO*)pNMHDR;

   *pResult = TRUE;   //TRUE值表示可以修改主项，FALSE值表示不修改主项
}