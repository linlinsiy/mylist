#include "stdafx.h"
#include "MKListView.h"


extern CurrentMarketData gCurrentMarketData;
extern int gMarketData_num;

extern CRITICAL_SECTION g_csInstrumentIDs[];

static bool  mk_bAsc;
static int   mk_iSorted ;

IMPLEMENT_DYNAMIC(CMKListView, CListCtrl)
BEGIN_MESSAGE_MAP(CMKListView,  CListCtrl)
	ON_NOTIFY_REFLECT(LVN_COLUMNCLICK, OnColumnClick)
END_MESSAGE_MAP()


CMKListView::CMKListView(void)
{
	mk_bAsc = true;
	mk_iSorted = 0;
}


CMKListView::~CMKListView(void)
{
}

void CMKListView::QueryMarketData()
{


	int num;
	char sprice[20];
	char supdown[20];
	char spread[20];
	char spremium[20];
	char sdeviation[20];
	struct CurrentMarketData_s *pMarketData;
	int item = 0, col = 0, nitem = 0;

	int iItems = GetItemCount();
	time_t CurrentTime = time(NULL);

	LVFINDINFO find;
	find.flags = LVFI_PARAM;


//	UpdateData(TRUE);
//	DeleteAllItems();
	
	for( num=0; num<gMarketData_num; num++){
		
		EnterCriticalSection(&g_csInstrumentIDs[num]);
		if(strcmp(m_InstrumentGroup,gCurrentMarketData[num].InstrumentGroup) == 0 
//			&&	strcmp(m_YearMonth,gCurrentMarketData[num].YearMonth) == 0
	      ){
			pMarketData = &gCurrentMarketData[num];
			find.lParam = (LPARAM)pMarketData;
			item = FindItem(&find);
			if (item == -1){
				 gCurrentMarketData[num].status = NEW_MARKETDATA;
				 LeaveCriticalSection(&g_csInstrumentIDs[num]);
				 continue;
			}
			gCurrentMarketData[num].item = item;
			if ( difftime(CurrentTime, gCurrentMarketData[num].ElapsedTime) < 2)
				 gCurrentMarketData[num].status = UPDATE_MARKETDATA;
			else
				 gCurrentMarketData[num].status = OLD_MARKETDATA;
		}

		LeaveCriticalSection(&g_csInstrumentIDs[num]);
	}


	item = 0; nitem = GetItemCount();
	for( num=0; num<gMarketData_num; num++){
		EnterCriticalSection(&g_csInstrumentIDs[num]);

		if(gCurrentMarketData[num].status == OLD_MARKETDATA){
			LeaveCriticalSection(&g_csInstrumentIDs[num]);
			continue;
		}
		if(strcmp(m_InstrumentGroup,gCurrentMarketData[num].InstrumentGroup) == 0 
//			&& strcmp(m_YearMonth,gCurrentMarketData[num].YearMonth) == 0 
			){
				TCHAR *tspread = NULL;
				TCHAR *tpremium = NULL;
				TCHAR *tdeviation = NULL;

				INT len = MultiByteToWideChar(CP_UTF8, 0, gCurrentMarketData[num].InstrumentID, strlen(gCurrentMarketData[num].InstrumentID)+1, 0, 0);
				TCHAR *tInstrumentID = new TCHAR[len+1];
				MultiByteToWideChar(CP_UTF8, 0, gCurrentMarketData[num].InstrumentID,strlen(gCurrentMarketData[num].InstrumentID)+1, tInstrumentID,len+1);

				memset(sprice,0x0, 20);
				sprintf_s(sprice,"%f",gCurrentMarketData[num].LastPrice);

				INT plen = MultiByteToWideChar(CP_UTF8, 0, sprice, strlen(sprice)+1, 0, 0);
				TCHAR *tPrice = new TCHAR[plen+1];
				MultiByteToWideChar(CP_UTF8, 0, sprice,strlen(sprice)+1, tPrice,plen+1);

				memset(supdown,0x0, 20);
				sprintf_s(supdown,"%f",gCurrentMarketData[num].UpDown);

				INT ulen = MultiByteToWideChar(CP_UTF8, 0, supdown, strlen(supdown)+1, 0, 0);
				TCHAR *tUpdown = new TCHAR[ulen+1];
				MultiByteToWideChar(CP_UTF8, 0, supdown,strlen(supdown)+1, tUpdown, ulen+1);
				
				if( gCurrentMarketData[num].status == UPDATE_MARKETDATA )
					item = gCurrentMarketData[num].item;
				else if ( gCurrentMarketData[num].status == NEW_MARKETDATA ){
					item = nitem;
				    InsertItem(item, tInstrumentID);
				}

				col = 1;
				SetItemText(item, col++, tPrice); 
				SetItemText(item, col++, tUpdown); 

				if( strcmp(m_InstrumentGroup,"TG") == 0){
					memset(spread,0x0, 20);
					sprintf_s(spread,"%f",gCurrentMarketData[num].TFTSpread);
					len = MultiByteToWideChar(CP_UTF8, 0, spread, strlen(spread)+1, 0, 0);
					tspread = new TCHAR[len+1];
					MultiByteToWideChar(CP_UTF8, 0, spread,strlen(spread)+1, tspread, len+1);
					SetItemText(item, col++, tspread); 
				}
				else if( strcmp(m_InstrumentGroup,"m") == 0 || strcmp(m_InstrumentGroup,"SR") == 0){
					memset(spremium,0x0, 20);
					sprintf_s(spremium,"%f",gCurrentMarketData[num].premium);
					len = MultiByteToWideChar(CP_UTF8, 0, spremium, strlen(spremium)+1, 0, 0);
					tpremium = new TCHAR[len+1];
					MultiByteToWideChar(CP_UTF8, 0, spremium,strlen(spremium)+1, tpremium, len+1);
					SetItemText(item, col++, tpremium); 

					memset(sdeviation,0x0, 20);
				    sprintf_s(sdeviation,"%f",gCurrentMarketData[num].deviation);
				    len = MultiByteToWideChar(CP_UTF8, 0, sdeviation, strlen(sdeviation)+1, 0, 0);
				    tdeviation = new TCHAR[len+1];
				    MultiByteToWideChar(CP_UTF8, 0, sdeviation,strlen(sdeviation)+1, tdeviation, len+1);
				    SetItemText(item, col++, tdeviation);
				}

			   	switch(  gCurrentMarketData[num].Suggestion ){
						case OPEN_LONG:
							SetItemText(item, col++, _T("开多"));
							break;

						case CLOSE_LONG:
							SetItemText(item,  col++, _T("开空"));
							break;

						case BULLISH_VIEW:
							SetItemText(item,  col++, _T("看多"));
							break;

						case BEARISH_VIEW:
							SetItemText(item, col++, _T("看空"));
							break;

						case BULLISH_WAIT:
							SetItemText(item, col++, _T("看多等待"));
							break;

						case BEARISH_WAIT:
							SetItemText(item,  col++, _T("看空等待"));
							break;
				}

				SetItemData(item,(DWORD_PTR)&gCurrentMarketData[num]);  
				 if ( gCurrentMarketData[num].status == NEW_MARKETDATA )
					nitem ++;

				delete tInstrumentID ;
				delete tPrice;
				delete tUpdown;
				if(tspread)
					delete tspread;
				if(tpremium)
					delete tpremium;
				if(tdeviation)
					delete tdeviation;
	  	}

		LeaveCriticalSection(&g_csInstrumentIDs[num]);
	}


//	UpdateData(FALSE);

}

void CMKListView::OnColumnClick(NMHDR *pNMHDR, LRESULT *pResult) 
{ 

	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR; 

	SetRedraw(FALSE);
	if (pNMListView->iSubItem==mk_iSorted){
        mk_bAsc =  !mk_bAsc;
    }
	mk_iSorted=pNMListView->iSubItem; 

	SortItems(SortProc, pNMListView->iSubItem);

	//redraw
	SetRedraw(TRUE);
	Invalidate(FALSE);
	*pResult = 0;

}



int CMKListView::SortProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	int iResult=0;
	
	struct CurrentMarketData_s* pMarketData1 = (CurrentMarketData_s*)lParam1;
	struct CurrentMarketData_s* pMarketData2 = (CurrentMarketData_s*)lParam2;

	if( mk_iSorted < 0 )return 0 ;


	switch (LOWORD(lParamSort)){

	  case 0:
//		  iResult = CompareUnsigned( pInvestorPosition1->PositionProfit,pInvestorPosition2->PositionProfit);
		  iResult = pMarketData1->InstrumentID > pMarketData2->InstrumentID ? 1 : -1 ;
		  break;

	  case 1:
		  iResult = pMarketData1->LastPrice  > pMarketData2->LastPrice ? 1 : -1 ;
		  break;

	  case 2:
		  iResult =  pMarketData1->UpDown > pMarketData2->UpDown ? 1 : -1 ;
		  break;

      case 3:
		  if( strcmp(pMarketData1->InstrumentGroup,"TG") == 0)
			  iResult =  pMarketData1->TFTSpread > pMarketData2->TFTSpread ? 1 : -1 ;
		  else if( strcmp(pMarketData1->InstrumentGroup,"IO") == 0)  
		      iResult =  pMarketData1->premium > pMarketData2->premium ? 1 : -1 ;
		  break;

      case 4:
		  if( strcmp(pMarketData1->InstrumentGroup,"IO") == 0)  
		      iResult =  pMarketData1->deviation > pMarketData2->deviation? 1 : -1 ;
		  break;

	  default: 
		  iResult = 0;

	}


	if (HIWORD(lParamSort))
		iResult = -iResult;

    if( mk_bAsc )
		return iResult;
	else
		return -iResult;
}



