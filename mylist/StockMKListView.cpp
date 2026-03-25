#include "stdafx.h"
#include "StockMKListView.h"



extern StockOptionMarketData gStockOptionMarketData;
extern int gStockOptionMarketData_num;


static bool  mk_bAsc;
static int   mk_iSorted ;

IMPLEMENT_DYNAMIC(CStockMKListView, CListCtrl)
BEGIN_MESSAGE_MAP(CStockMKListView,  CListCtrl)
	ON_NOTIFY_REFLECT(LVN_COLUMNCLICK, OnColumnClick)
END_MESSAGE_MAP()


CStockMKListView::CStockMKListView(void)
{
	mk_bAsc = true;
	mk_iSorted = 0;
}


CStockMKListView::~CStockMKListView(void)
{
}

void CStockMKListView::QueryMarketData()
{


	int num;
	char sprice[20];
	char supdown[20];
	char spread[20];
	char spremium[20];
	char sdeviation[20];
	struct StockOptionMarketData_s *pMarketData;
	int item = 0, col = 0, nitem = 0;

	int iItems = GetItemCount();
	time_t CurrentTime = time(NULL);

	LVFINDINFO find;
	find.flags = LVFI_PARAM;


//	UpdateData(TRUE);
//	DeleteAllItems();
	
	for( num=0; num<gStockOptionMarketData_num; num++){
		
//		EnterCriticalSection(&g_csContractIDs[num]);
//		if(strcmp(m_InstrumentGroup,gStockOptionMarketData[num].InstrumentGroup) == 0){
			pMarketData = &gStockOptionMarketData[num];
			find.lParam = (LPARAM)pMarketData;
			item = FindItem(&find);
			if (item == -1){
				 gStockOptionMarketData[num].status = NEW_MARKETDATA;
//				 LeaveCriticalSection(&g_csContractIDs[num]);
				 continue;
			}
			gStockOptionMarketData[num].item = item;
			if ( difftime(CurrentTime, gStockOptionMarketData[num].ElapsedTime) < 5)
				 gStockOptionMarketData[num].status = UPDATE_MARKETDATA;
			else
				 gStockOptionMarketData[num].status = OLD_MARKETDATA;
//		}

//		LeaveCriticalSection(&g_csContractIDs[num]);
	}


	item = 0; nitem = GetItemCount();
	for( num=0; num<gStockOptionMarketData_num; num++){
//		EnterCriticalSection(&g_csContractIDs[num]);

		if(gStockOptionMarketData[num].status == OLD_MARKETDATA){
//			LeaveCriticalSection(&g_csContractIDs[num]);
			continue;
		}
//		if(strcmp(m_InstrumentGroup,gStockOptionMarketData[num].InstrumentGroup) == 0){
				TCHAR *tspread = NULL;
				TCHAR *tpremium = NULL;
				TCHAR *tdeviation = NULL;

				INT len = MultiByteToWideChar(CP_UTF8, 0, gStockOptionMarketData[num].ContractID, strlen(gStockOptionMarketData[num].ContractID)+1, 0, 0);
				TCHAR *tContractID = new TCHAR[len+1];
				MultiByteToWideChar(CP_UTF8, 0, gStockOptionMarketData[num].ContractID,strlen(gStockOptionMarketData[num].ContractID)+1, tContractID,len+1);

				char sContract[30];
				int iStrikePrice = gStockOptionMarketData[num].StrikePrice*1000;
				memset(sContract,0x0,30);
				if(gStockOptionMarketData[num].CallPut == 'C')
					sprintf_s(sContract,"50ETF%s购%d",gStockOptionMarketData[num].ContractEndDate,iStrikePrice);
				else if(gStockOptionMarketData[num].CallPut == 'P')
					sprintf_s(sContract,"50ETF%s沽%d",gStockOptionMarketData[num].ContractEndDate,iStrikePrice);

				len = MultiByteToWideChar(CP_ACP, 0, sContract, strlen(sContract)+1, 0, 0);
				TCHAR *tContract = new TCHAR[len+1];
				MultiByteToWideChar(CP_ACP, 0, sContract,strlen(sContract)+1, tContract,len+1);

				memset(sprice,0x0, 20);
				sprintf_s(sprice,"%.4f",gStockOptionMarketData[num].LastPrice);

				INT plen = MultiByteToWideChar(CP_UTF8, 0, sprice, strlen(sprice)+1, 0, 0);
				TCHAR *tPrice = new TCHAR[plen+1];
				MultiByteToWideChar(CP_UTF8, 0, sprice,strlen(sprice)+1, tPrice,plen+1);

				memset(supdown,0x0, 20);
				sprintf_s(supdown,"%.4f",gStockOptionMarketData[num].UpDown);

				INT ulen = MultiByteToWideChar(CP_UTF8, 0, supdown, strlen(supdown)+1, 0, 0);
				TCHAR *tUpdown = new TCHAR[ulen+1];
				MultiByteToWideChar(CP_UTF8, 0, supdown,strlen(supdown)+1, tUpdown, ulen+1);
				
				if( gStockOptionMarketData[num].status == UPDATE_MARKETDATA )
					item = gStockOptionMarketData[num].item;
				else if ( gStockOptionMarketData[num].status == NEW_MARKETDATA ){
					item = nitem;
				    InsertItem(item, tContractID);
				}

				col = 1;
				SetItemText(item, col++, tContract); 
				SetItemText(item, col++, tPrice); 
				SetItemText(item, col++, tUpdown); 


				memset(spremium,0x0, 20);
				sprintf_s(spremium,"%.4f",gStockOptionMarketData[num].premium);
				len = MultiByteToWideChar(CP_UTF8, 0, spremium, strlen(spremium)+1, 0, 0);
				tpremium = new TCHAR[len+1];
				MultiByteToWideChar(CP_UTF8, 0, spremium,strlen(spremium)+1, tpremium, len+1);
				SetItemText(item, col++, tpremium);

				memset(sdeviation,0x0, 20);
				sprintf_s(sdeviation,"%.4f",gStockOptionMarketData[num].deviation);
				len = MultiByteToWideChar(CP_UTF8, 0, sdeviation, strlen(sdeviation)+1, 0, 0);
				tdeviation = new TCHAR[len+1];
				MultiByteToWideChar(CP_UTF8, 0, sdeviation,strlen(sdeviation)+1, tdeviation, len+1);
				SetItemText(item, col++, tdeviation);
/*
				if( strcmp(m_InstrumentGroup,"TG") == 0){
					memset(spread,0x0, 20);
					sprintf_s(spread,"%f",gStockOptionMarketData[num].TFTSpread);
					len = MultiByteToWideChar(CP_UTF8, 0, spread, strlen(spread)+1, 0, 0);
					tspread = new TCHAR[len+1];
					MultiByteToWideChar(CP_UTF8, 0, spread,strlen(spread)+1, tspread, len+1);
					SetItemText(item, col++, tspread); 
				}
				else if( strcmp(m_InstrumentGroup,"IO") == 0){
					memset(spremium,0x0, 20);
					sprintf_s(spremium,"%f",gStockOptionMarketData[num].premium);
					len = MultiByteToWideChar(CP_UTF8, 0, spremium, strlen(spremium)+1, 0, 0);
					tpremium = new TCHAR[len+1];
					MultiByteToWideChar(CP_UTF8, 0, spremium,strlen(spremium)+1, tpremium, len+1);
					SetItemText(item, col++, tpremium); 
				}

			   	switch(  gStockOptionMarketData[num].Suggestion ){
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
*/
				SetItemData(item,(DWORD_PTR)&gStockOptionMarketData[num]);  
				 if ( gStockOptionMarketData[num].status == NEW_MARKETDATA )
					nitem ++;

				delete tContractID ;
				delete tContract;
				delete tPrice;
				delete tUpdown;
				if(tspread)
					delete tspread;
				if(tpremium)
					delete tpremium;
				delete tdeviation;
//	  	}

//		LeaveCriticalSection(&g_csContractIDs[num]);
	}


//	UpdateData(FALSE);

}


void CStockMKListView::OnColumnClick(NMHDR *pNMHDR, LRESULT *pResult) 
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


int CStockMKListView::SortProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort)
{
	int iResult=0;
	
	struct StockOptionMarketData_s* pMarketData1 = (StockOptionMarketData_s*)lParam1;
	struct StockOptionMarketData_s* pMarketData2 = (StockOptionMarketData_s*)lParam2;

	if( mk_iSorted < 0 )return 0 ;


	switch (LOWORD(lParamSort)){

	  case 0:
		  iResult = pMarketData1->ContractID > pMarketData2->ContractID ? 1 : -1 ;
		  break;

	  case 2:
		  iResult = pMarketData1->LastPrice  > pMarketData2->LastPrice ? 1 : -1 ;
		  break;

	  case 3:
		  iResult =  pMarketData1->UpDown > pMarketData2->UpDown ? 1 : -1 ;
		  break;

      case 4:
//		  if( strcmp(pMarketData1->InstrumentGroup,"TG") == 0)
//			  iResult =  pMarketData1->TFTSpread > pMarketData2->TFTSpread ? 1 : -1 ;
//		  else if( strcmp(pMarketData1->InstrumentGroup,"IO") == 0)  
		      iResult =  pMarketData1->premium > pMarketData2->premium ? 1 : -1 ;
		  break;

	  case 5:
		  iResult =  pMarketData1->deviation > pMarketData2->deviation ? 1 : -1 ;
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
