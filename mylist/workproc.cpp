#include "stdafx.h"
#include "mylist.h"
#include "mylistDlg.h"
#include "afxdialogex.h"
#include "UserMsgs.h"
#include "OptionTraderSpi.h"
#include "OptionMdSpi.h"
#include <time.h>
#include <string>
#include <afxinet.h>

extern CPosition gInvestorPosition;
extern int gPosition_num ;
extern int gNextOrderRef ;
extern TThostFtdcFrontIDType g_FrontID;
extern TThostFtdcSessionIDType g_SessionID;

extern HANDLE g_hEvent;
extern CTypedPtrList<CPtrList, Ctickdata*> g_tickdata;
extern CTypedPtrList<CPtrList, CTFDelta*> g_TFDelta;
extern CTypedPtrList<CPtrList, COrderReq*> g_OrderReq;

extern CurrentMarketData gCurrentMarketData;
extern OptionContract gOptionContract;
extern int gMarketData_num;
extern int gFutureData_num;
extern int gOptionData_num;

extern int	gOrder_num;
extern COrder  gInvestorOrder;

extern StockOptionMarketData gStockOptionMarketData;
extern int gStockOptionMarketData_num;

// 配置参数

// extern char g_txFRONT_ADDR[];		// 前置地址
extern char g_txBROKER_ID[];		// 经纪公司代码
extern char g_txINVESTOR_ID[];		// 投资者代码
// extern char g_txPASSWORD[];			// 用户密码
// extern char g_txINSTRUMENT_ID[];	// 合约代码
extern bool g_bTrade;

extern CThostFtdcTraderApi* g_pTXUserApi;
extern int g_iRequestID ;
extern int g_iPairID ;

extern CRITICAL_SECTION g_csTickData;
extern CRITICAL_SECTION g_csInstrumentIDs[];
extern CRITICAL_SECTION g_csOrderReq;
extern CRITICAL_SECTION g_csInvestorOrder;
extern CRITICAL_SECTION g_csInvestorPosition;
extern CRITICAL_SECTION g_csRequestID;
extern CRITICAL_SECTION g_csOrderRef;
extern CRITICAL_SECTION g_csMarketData_num;
extern CRITICAL_SECTION g_csPairID;

static int CreateOrder(COrderReq *pOrderReq);
static int DeleteOrder(COrderReq *pOrderReq);
static int ChangeOrder(COrderReq *pOrderReq);
static int CheckPosition();
static int CheckOrder();
static time_t Get_time_t(char *strtime);
static int CheckAccountInfo();
static void sendhttp();
static void ReadPrice(char *in_str);

static void ReqStockMarketData(struct StockOptionMarketData_s *pStockMarketData);
static void ReadStockOptionPrice(char *in_str, struct StockOptionMarketData_s *pStockMarketData);
static void ReadStockPrice(char *in_str, struct StockOptionMarketData_s *pStockMarketData);

struct TFTstatus_s
{
	/// 建议交易状态
	   int trader_status;   // 1： 开多，     0： 空仓， -1 平多
	                        // 2:  开空                  -2 平空
	                        // 3:  看多                  -3 看空
	                        // 4:  看多等待              -4 看空等待
	/// 市场状态
	   int market_status;   // 1： 多头， 0： 震荡， -1：空头

   	///价差
//	TThostFtdcPriceType	TFTSpread ;

	// 最大正价差
	TThostFtdcPriceType	TFTPosSpread ;
	time_t TimeForPosSpread;

	// 最大负价差
	TThostFtdcPriceType	TFTNegSpread ;
	time_t TimeForNegSpread;
};

extern UINT DataProcThread(LPVOID pParam) 
 { 
     LPTSTR    pMessage = (LPTSTR)pParam; 
	 char str[100];
	 int i,j,k,num;
	 time_t dc_start, dc_end,check_start, check_end;
	 time_t nowtime, convtime;
	 time_t tick_starttime, tick_endtime;
	 double dc_timeval, check_timeval;
	 bool bTFTdatacollect, bTFTdatacheck;
	 struct TFTstatus_s TFTstatus;
	 TThostFtdcPriceType strike_price;
	 TThostFtdcPriceType call_deviation, put_deviation, deviation, gsdeviation;
	 int deviation_ratio;

	 COrderReq *pOrderReq;
	 Ctickdata *ptickdata;
	 POSITION pos;

	 int SpreadExist = -1;
	 CTFDelta *pTFDelta;


	 int						gsSuggestion;
	 bool						gsbOperation;
	 bool						gsbOption;
	 TThostFtdcInstrumentIDType	gsInstrumentID;
	 TThostFtdcOrderStatusType	gsOrderStatus;
	 TThostFtdcTimeType			gsActiveTime;
	 TThostFtdcPriceType		gsLimitPrice;
	 TThostFtdcPriceType		gsLastPrice;
	 TThostFtdcPriceType		gsPreSettlementPrice;
	 TThostFtdcDirectionType	gsDirection;
	 TThostFtdcPriceType		gsSuggestPrice;
	 TThostFtdcVolumeType		gsSuggestVolume;
	 TThostFtdcVolumeType		gsSuggestBatchVolume;
	 TThostFtdcVolumeType		gsMaxOpenLongVolume ;
	 TThostFtdcVolumeType		gsMaxOpenShortVolume ;
	 int						gsWaitTime;
	 TThostFtdcVolumeType		gsVolumeTotalOriginal;
	 TThostFtdcOrderSysIDType	gsOrderSysID;
	 TThostFtdcExchangeIDType	gsExchangeID;
	 char						gsCombOffsetFlag;
	 TThostFtdcPriceType		gsBidPrice1;
	 TThostFtdcVolumeType		gsBidVolume1;
	 TThostFtdcPriceType		gsAskPrice1;
	 TThostFtdcVolumeType		gsAskVolume1;
	 TThostFtdcPriceType        gsDeviation;

	 TThostFtdcInstrumentIDType	gsInstrumentGroup;

	 TThostFtdcVolumeType		curOrderNum;
	 TThostFtdcVolumeType		curPositionNum;
	 int						gsMarketDataNum;
	 int						gsSortNumber;
	 bool						gsATM;
	 bool						bRefreshPos;
	 bool                       bfound;

	 bool						bBuyPermit;
     bool						bSellPermit;



//	 TThostFtdcPriceType		ifLastPrice;
//	 TThostFtdcPriceType		ifDeltaPrice;

	 memset(&TFTstatus,0x0, sizeof(TFTstatus));
	 


//	 return  0 ;
//	 WaitForSingleObject(g_hEvent, INFINITE);
	 WaitForSingleObject(g_hEvent, 3000);
	 memset(str,0x0, 100);

	 
	 EnterCriticalSection(&g_csOrderRef);
	 sprintf_s(str,"order refer is %d", gNextOrderRef);
	 LeaveCriticalSection(&g_csOrderRef);

	 INT len = MultiByteToWideChar(CP_UTF8, 0, str, strlen(str)+1, 0, 0);
	 TCHAR *pos_str = new TCHAR[len+1];
     MultiByteToWideChar(CP_UTF8, 0, str,strlen(str)+1, pos_str,len+1);


     CWnd *pMainWnd = AfxGetMainWnd(); 
     ::MessageBox(pMainWnd->m_hWnd, pos_str,pMessage, MB_OK); 

	 dc_start    = time(NULL);
	 check_start = time(NULL);

	 tick_starttime  = time(NULL);
	 tick_endtime = time(NULL);
	 
	 bTFTdatacollect = false;
	 bTFTdatacheck   = false;


	 while(true){

   	   FILE *stream;
	   char filename[30]= "tick_TF1706.log";
	   char LocalTime[6];

	   TThostFtdcMoneyType  tAskMoney=0, tBidMoney=0, tNetMoney=0;
	   TThostFtdcVolumeType tBidVolume1=0,tAskVolume1=0,tVolume=0;
	   TThostFtdcPriceType  tLastPrice=0, tHighestPrice=0, tLowestPrice=9999, tPrevPrice=0;

	   tick_endtime = time(NULL);
	   struct tm timeinfo;
	   time_t curtime = time(0);
	   localtime_s(&timeinfo,&curtime);
       sprintf_s(LocalTime,"%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
	   LocalTime[5]=0;

/* /// reversed
	   EnterCriticalSection(&g_csTickData);	
	   fopen_s( &stream,filename, "a+" );
	   pos = g_tickdata.GetHeadPosition();
	   while (pos != NULL){
		  ptickdata = g_tickdata.GetAt(pos);
		  if(strcmp("TF1706",ptickdata->InstrumentID) == 0  && 
			  difftime(tick_endtime, ptickdata->ElapsedTime ) <= 60){
				 tAskMoney += ptickdata->AskPrice1 * ptickdata->AskVolume1 ;
				 tBidMoney += ptickdata->BidPrice1 * ptickdata->BidVolume1 ;
				 tBidVolume1 += ptickdata->BidVolume1;
				 tAskVolume1 += ptickdata->AskVolume1;
				 tVolume = ptickdata->Volume;
				 tLastPrice = ptickdata->LastPrice;
				 if( tPrevPrice == 0)
					 tPrevPrice = tLastPrice;
				 if( tLastPrice > tHighestPrice )
				     tHighestPrice = tLastPrice;
				 if( tLastPrice < tLowestPrice )
				     tLowestPrice = tLastPrice;
		   }
		  g_tickdata.GetNext(pos);
	   }
	   tNetMoney = tBidMoney -  tAskMoney ;

	   fprintf(stream,"%s lastprice=%.3f, BidVolume1=%d, AskVolume1=%d, Volume=%d, NetMoney= %.2f delta_price=  %.3f, highest=%.3f, lowest==%.3f\r\n",
		              LocalTime,tLastPrice,tBidVolume1 ,tAskVolume1, tVolume, tNetMoney, tLastPrice-tPrevPrice, tHighestPrice, tLowestPrice);
	   fclose(stream);
	   LeaveCriticalSection(&g_csTickData);
*/

	   EnterCriticalSection(&g_csMarketData_num);
	   gsMarketDataNum = gMarketData_num;
       LeaveCriticalSection(&g_csMarketData_num);


/*
	   EnterCriticalSection(&g_csTickData);	 
	   pos = g_tickdata.GetHeadPosition();
	   while (pos != NULL){
		 ptickdata = g_tickdata.GetAt(pos);
		 for(i=0; i< gPosition_num; i++){
			if(strcmp(gInvestorPosition[i].InstrumentID,ptickdata->InstrumentID) == 0){
				gInvestorPosition[i].SettlementPrice = ptickdata->Price;
			}
		 }
		 g_tickdata.GetNext(pos);
	  }
	  LeaveCriticalSection(&g_csTickData);
*/


//--  calculate Option data (premium/ATM/delta_ratio) for trading 
//--  refresh position

    CurrentMarketData_s gsMarketData[500];
	
	j = 0;
	for ( i = 0 ; i < 500; i++ ){
		memset(&gsMarketData[i], 0, sizeof(CurrentMarketData_s));
	}

	for( i =0; i<gsMarketDataNum; i++){
		EnterCriticalSection(&g_csInstrumentIDs[i]);
		if( gCurrentMarketData[i].bOption == false ) {
			strcpy_s(gsMarketData[j].InstrumentID, gCurrentMarketData[i].InstrumentID );
			gsMarketData[j].LastPrice = gCurrentMarketData[i].LastPrice;
			gsMarketData[j].PreSettlementPrice = gCurrentMarketData[i].PreSettlementPrice;
			gsMarketData[j].UpDown = gCurrentMarketData[i].LastPrice - gCurrentMarketData[i].PreSettlementPrice;
			j ++;
		}
		LeaveCriticalSection(&g_csInstrumentIDs[i]);
	}


	for( i =0; i < gsMarketDataNum; i++){

		bfound       = false; 
		bRefreshPos  = false;
		bBuyPermit   = true;
		bSellPermit  = true;

		EnterCriticalSection(&g_csInstrumentIDs[i]);
		if( gCurrentMarketData[i].LastPrice == 0 ){
		   LeaveCriticalSection(&g_csInstrumentIDs[i]);
		   continue;
		}

		if( gCurrentMarketData[i].bOption == true ){

			for(j = 0; j < gFutureData_num;j++)
				if(strcmp(gCurrentMarketData[i].Underlying_Asset,gsMarketData[j].InstrumentID) == 0){
					bfound = true;
					break;
				}
				else
					bfound = false;

			if ( bfound == false ){                  // current option's underlying asset could not be found
			     LeaveCriticalSection(&g_csInstrumentIDs[i]);
		         continue;
			}

			strike_price = gCurrentMarketData[i].StrikePrice;
			if ( gCurrentMarketData[i].CallPut == 'C'&&(gsMarketData[j].LastPrice > strike_price ) ){
				                                    // underlying asset's last prices is greater than option's strike price
			     gCurrentMarketData[i].premium = 
				     strike_price + gCurrentMarketData[i].LastPrice -  gsMarketData[j].LastPrice;
				 gCurrentMarketData[i].ATM = true;

				 deviation = gsMarketData[j].LastPrice - gCurrentMarketData[i].StrikePrice;
//				 deviation_ratio = (int)(deviation / 50);
				 deviation_ratio = (int)(deviation / gCurrentMarketData[i].ExeInterval);
				 gCurrentMarketData[i].delta_ratio = 0.5 + 0.05 * deviation_ratio;
				 if ( gCurrentMarketData[i].delta_ratio > 0.9 )
					 gCurrentMarketData[i].delta_ratio = 0.9;
			}
			else if ( gCurrentMarketData[i].CallPut == 'C' && (gsMarketData[j].LastPrice <= strike_price ) ){
				                                    // underlying asset's last price is lower than option's strike price
				 gCurrentMarketData[i].premium = gCurrentMarketData[i].LastPrice;
				 gCurrentMarketData[i].ATM = false;

				 deviation =  gCurrentMarketData[i].StrikePrice - gsMarketData[j].LastPrice;
//				 deviation_ratio = (int)(deviation / 50);
				 deviation_ratio = (int)(deviation / gCurrentMarketData[i].ExeInterval);
				 gCurrentMarketData[i].delta_ratio = 0.5 - 0.05 * deviation_ratio;
				 if ( gCurrentMarketData[i].delta_ratio < 0.1 )
					 gCurrentMarketData[i].delta_ratio = 0.1;
			}
			else if ( gCurrentMarketData[i].CallPut == 'P'  && (gsMarketData[j].LastPrice <= strike_price ) ){
				 gCurrentMarketData[i].premium = 
					 gCurrentMarketData[i].LastPrice - (strike_price - gsMarketData[j].LastPrice ) ;
				  gCurrentMarketData[i].ATM = true;

				 deviation =  gCurrentMarketData[i].StrikePrice - gsMarketData[j].LastPrice;
//				 deviation_ratio = (int)(deviation / 50);
				 deviation_ratio = (int)(deviation / gCurrentMarketData[i].ExeInterval);
				 gCurrentMarketData[i].delta_ratio = 0.5 + 0.05 * deviation_ratio;
				 if ( gCurrentMarketData[i].delta_ratio > 0.9 )
					 gCurrentMarketData[i].delta_ratio = 0.9;
			}
			else if ( gCurrentMarketData[i].CallPut == 'P'  && (gsMarketData[j].LastPrice > strike_price ) ){
				 gCurrentMarketData[i].premium =  gCurrentMarketData[i].LastPrice ;
				 gCurrentMarketData[i].ATM = false;

				 deviation =  gsMarketData[j].LastPrice - gCurrentMarketData[i].StrikePrice;
//				 deviation_ratio = (int)(deviation / 50);
				 deviation_ratio = (int)(deviation / gCurrentMarketData[i].ExeInterval);
				 gCurrentMarketData[i].delta_ratio = 0.5 - 0.05 * deviation_ratio;
				 if ( gCurrentMarketData[i].delta_ratio < 0.1 )
					 gCurrentMarketData[i].delta_ratio = 0.1;
			}

		}
		memset(gsInstrumentID,0x0,sizeof(gsInstrumentID));
		strcpy_s(gsInstrumentID, gCurrentMarketData[i].InstrumentID);
		gsLastPrice  = gCurrentMarketData[i].LastPrice;
		LeaveCriticalSection(&g_csInstrumentIDs[i]);

		struct CPosition_s *Position = NULL;
		EnterCriticalSection(&g_csInvestorPosition);
		for(j=0; j< gPosition_num; j++){
			if(strcmp(gInvestorPosition[j].InstrumentID,gsInstrumentID) == 0){
//				gInvestorPosition[i].SettlementPrice = gsLastPrice;
				gInvestorPosition[j].LastPrice = gsLastPrice;

				if(gInvestorPosition[j].PosiDirection == THOST_FTDC_PD_Long ){
			        gInvestorPosition[j].PositionProfit = 
			            ( gInvestorPosition[j].LastPrice - gInvestorPosition[j].PostCostPrice ) 
						   * gInvestorPosition[j].Position * 10;
					if ( gInvestorPosition[j].PositionProfit < 0 )
						bBuyPermit = false;
				}
	            else if (gInvestorPosition[j].PosiDirection == THOST_FTDC_PD_Short ){
				    gInvestorPosition[j].PositionProfit = 
				         ( gInvestorPosition[j].PostCostPrice - gInvestorPosition[j].LastPrice ) 
						   * gInvestorPosition[j].Position * 10;
					if ( gInvestorPosition[j].PositionProfit < 0 )
						bSellPermit = false;
				}

				bRefreshPos = true;
				Position = &gInvestorPosition[j];
			}
		 }
		LeaveCriticalSection(&g_csInvestorPosition);
		if(bRefreshPos == true)
		   ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_REFRESH_POSITION, 0,  (LPARAM)Position);

		EnterCriticalSection(&g_csInstrumentIDs[i]);
		gCurrentMarketData[i].bBuyPermit  = bBuyPermit;
		gCurrentMarketData[i].bSellPermit = bSellPermit;
		LeaveCriticalSection(&g_csInstrumentIDs[i]);
	}
	Sleep(100);

// --  end of calculating Option data 


//---  model one for option trading request
	for( i =0; i<gsMarketDataNum; i++){

		EnterCriticalSection(&g_csInstrumentIDs[i]);
		if( gCurrentMarketData[i].bOption == true && gCurrentMarketData[i].bOperation == false ){

			call_deviation = 0;
			put_deviation  = 0;


			for(j = 0; j < gFutureData_num;j++)
				if(strcmp(gCurrentMarketData[i].Underlying_Asset,gsMarketData[j].InstrumentID) == 0){
					bfound = true;
					break;
				}
				else
					bfound = false;

			if ( bfound == false ){                  // current option's underlying asset could not be found
			     LeaveCriticalSection(&g_csInstrumentIDs[i]);
		         continue;
			}
			if( gCurrentMarketData[i].CallPut == 'C' ){
			    call_deviation = ( gCurrentMarketData[i].LastPrice - gCurrentMarketData[i].PreSettlementPrice) 
					- ( gsMarketData[j].UpDown ) * gCurrentMarketData[i].delta_ratio;
				gCurrentMarketData[i].deviation = call_deviation;
			}
			else if( gCurrentMarketData[i].CallPut == 'P' ){
			    put_deviation = ( gCurrentMarketData[i].LastPrice - gCurrentMarketData[i].PreSettlementPrice)
					+ ( gsMarketData[j].UpDown ) * gCurrentMarketData[i].delta_ratio ;
				gCurrentMarketData[i].deviation = put_deviation;
			}

			if( gCurrentMarketData[i].CallPut == 'C' && call_deviation >= gCurrentMarketData[i].OpenShortDeviation2 && 
				gCurrentMarketData[i].PreSettlementPrice != 0 && gCurrentMarketData[i].BidVolume1 > 0 &&
				(gCurrentMarketData[i].BidPrice1 - gCurrentMarketData[i].LastPrice) > -gCurrentMarketData[i].OpenShortDeviation2
				&& gCurrentMarketData[i].bSellPermit == true){
				gCurrentMarketData[i].Suggestion = OPEN_SHORT;
				gCurrentMarketData[i].SuggestVolume = gCurrentMarketData[i].OpenShortVolume2;
				gCurrentMarketData[i].SuggestBatchVolume = 5;
				gCurrentMarketData[i].SuggestPrice = gCurrentMarketData[i].LastPrice - 3;
			}
			else if( gCurrentMarketData[i].CallPut == 'C' && call_deviation <= gCurrentMarketData[i].OpenLongDeviation2 && 
				gCurrentMarketData[i].PreSettlementPrice != 0 && gCurrentMarketData[i].AskVolume1 > 0 &&
				( gCurrentMarketData[i].LastPrice - gCurrentMarketData[i].AskPrice1) > gCurrentMarketData[i].OpenLongDeviation2
				&& gCurrentMarketData[i].LastPrice < 100 && gCurrentMarketData[i].bBuyPermit == true
                ) {
				gCurrentMarketData[i].Suggestion = OPEN_LONG;
				gCurrentMarketData[i].SuggestVolume = gCurrentMarketData[i].OpenLongVolume2;;
				gCurrentMarketData[i].SuggestBatchVolume = 5;
				gCurrentMarketData[i].SuggestPrice = gCurrentMarketData[i].LastPrice + 3;
			}
			else if( gCurrentMarketData[i].CallPut == 'P' && put_deviation >= gCurrentMarketData[i].OpenShortDeviation2 && 
				gCurrentMarketData[i].PreSettlementPrice != 0 && gCurrentMarketData[i].BidVolume1 > 0 &&
				(gCurrentMarketData[i].BidPrice1 - gCurrentMarketData[i].LastPrice) > -gCurrentMarketData[i].OpenShortDeviation2
				&& gCurrentMarketData[i].bSellPermit == true){
				gCurrentMarketData[i].Suggestion = OPEN_SHORT;
				gCurrentMarketData[i].SuggestVolume = gCurrentMarketData[i].OpenShortVolume2;
				gCurrentMarketData[i].SuggestBatchVolume = 5;
				gCurrentMarketData[i].SuggestPrice = gCurrentMarketData[i].LastPrice - 3;
			}
			else if( gCurrentMarketData[i].CallPut == 'P' && put_deviation <= gCurrentMarketData[i].OpenLongDeviation2 && 
				gCurrentMarketData[i].PreSettlementPrice != 0 && gCurrentMarketData[i].AskVolume1 > 0 &&
				( gCurrentMarketData[i].LastPrice - gCurrentMarketData[i].AskPrice1) > gCurrentMarketData[i].OpenLongDeviation2 
				  && gCurrentMarketData[i].LastPrice < 100  && gCurrentMarketData[i].bBuyPermit == true
                ){
				gCurrentMarketData[i].Suggestion = OPEN_LONG;
				gCurrentMarketData[i].SuggestVolume = gCurrentMarketData[i].OpenLongVolume2;
				gCurrentMarketData[i].SuggestBatchVolume = 5;
				gCurrentMarketData[i].SuggestPrice = gCurrentMarketData[i].LastPrice + 3;
			}

			else if( gCurrentMarketData[i].CallPut == 'C' && call_deviation >= gCurrentMarketData[i].OpenShortDeviation1 && 
				gCurrentMarketData[i].PreSettlementPrice != 0 && gCurrentMarketData[i].BidVolume1 > 0 &&
				(gCurrentMarketData[i].BidPrice1 - gCurrentMarketData[i].LastPrice) > -gCurrentMarketData[i].OpenShortDeviation1
				&& gCurrentMarketData[i].bSellPermit == true){
				gCurrentMarketData[i].Suggestion = OPEN_SHORT;
				gCurrentMarketData[i].SuggestVolume = gCurrentMarketData[i].OpenShortVolume1;
				gCurrentMarketData[i].SuggestBatchVolume = 2;
				gCurrentMarketData[i].SuggestPrice = gCurrentMarketData[i].LastPrice - 1;
			}
			else if( gCurrentMarketData[i].CallPut == 'C' && call_deviation <= gCurrentMarketData[i].OpenLongDeviation1 && 
				gCurrentMarketData[i].PreSettlementPrice != 0 && gCurrentMarketData[i].AskVolume1 > 0 &&
				( gCurrentMarketData[i].LastPrice - gCurrentMarketData[i].AskPrice1) > gCurrentMarketData[i].OpenLongDeviation1
				&& gCurrentMarketData[i].LastPrice < 100 && gCurrentMarketData[i].bBuyPermit == true
                ) {
				gCurrentMarketData[i].Suggestion = OPEN_LONG;
				gCurrentMarketData[i].SuggestVolume = gCurrentMarketData[i].OpenLongVolume1;;
				gCurrentMarketData[i].SuggestBatchVolume = 2;
				gCurrentMarketData[i].SuggestPrice = gCurrentMarketData[i].LastPrice + 1;
			}
			else if( gCurrentMarketData[i].CallPut == 'P' && put_deviation >= gCurrentMarketData[i].OpenShortDeviation1 && 
				gCurrentMarketData[i].PreSettlementPrice != 0 && gCurrentMarketData[i].BidVolume1 > 0 &&
				(gCurrentMarketData[i].BidPrice1 - gCurrentMarketData[i].LastPrice) > -gCurrentMarketData[i].OpenShortDeviation1
				&& gCurrentMarketData[i].bSellPermit == true){
				gCurrentMarketData[i].Suggestion = OPEN_SHORT;
				gCurrentMarketData[i].SuggestVolume = gCurrentMarketData[i].OpenShortVolume1;
				gCurrentMarketData[i].SuggestBatchVolume = 2;
				gCurrentMarketData[i].SuggestPrice = gCurrentMarketData[i].LastPrice - 1;
			}
			else if( gCurrentMarketData[i].CallPut == 'P' && put_deviation <= gCurrentMarketData[i].OpenLongDeviation1 && 
				gCurrentMarketData[i].PreSettlementPrice != 0 && gCurrentMarketData[i].AskVolume1 > 0 &&
				( gCurrentMarketData[i].LastPrice - gCurrentMarketData[i].AskPrice1) > gCurrentMarketData[i].OpenLongDeviation1  
				  && gCurrentMarketData[i].LastPrice < 100  && gCurrentMarketData[i].bBuyPermit == true
                ){
				gCurrentMarketData[i].Suggestion = OPEN_LONG;
				gCurrentMarketData[i].SuggestVolume = gCurrentMarketData[i].OpenLongVolume1;
				gCurrentMarketData[i].SuggestBatchVolume = 2;
				gCurrentMarketData[i].SuggestPrice = gCurrentMarketData[i].LastPrice + 1;
			}

		}
		LeaveCriticalSection(&g_csInstrumentIDs[i]);

	}
//---  end of model one for IO option


/*  ///!

//---  model two for IO option

	int	 NextSortNumber = 0;

	for( i =0; i<gsMarketDataNum; i++){

		EnterCriticalSection(&g_csInstrumentIDs[i]);
		memset(gsInstrumentGroup, 0x0, sizeof(gsInstrumentGroup));
		strcpy_s(gsInstrumentGroup, gCurrentMarketData[i].InstrumentGroup); 
		gsSortNumber = gCurrentMarketData[i].SortNumber ;
		gsATM = gCurrentMarketData[i].ATM;
		gsLastPrice = gCurrentMarketData[i].LastPrice;
		gsAskPrice1 = gCurrentMarketData[i].AskPrice1;
		LeaveCriticalSection(&g_csInstrumentIDs[i]);

		if(strcmp(gsInstrumentGroup,"IO") == 0){

			for( k = 0; k < gsMarketDataNum; k ++){
			    EnterCriticalSection(&g_csInstrumentIDs[k]);
				NextSortNumber = gCurrentMarketData[k].SortNumber;
				LeaveCriticalSection(&g_csInstrumentIDs[k]);
				if( NextSortNumber == ( gsSortNumber + 1 ) )
				   	break;
			}		

            if( k >= gsMarketDataNum)
				continue;

			EnterCriticalSection(&g_csInstrumentIDs[k]);
			if(   gsATM == true && (gsAskPrice1 - gsLastPrice) <10 && ( gCurrentMarketData[k].LastPrice > (gsLastPrice - 0) || 
				   gCurrentMarketData[k].BidPrice1 > (gsLastPrice - 0) ) ){
				gCurrentMarketData[k].Suggestion = OPEN_SHORT;
				gCurrentMarketData[k].SuggestVolume = 1;
				gCurrentMarketData[k].SuggestBatchVolume = 1;
				gCurrentMarketData[k].SuggestPrice = gCurrentMarketData[k].LastPrice;
//				gCurrentMarketData[k].bOperation = false;
//				 ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_DISPLAY_INFO, 0,(LPARAM)_T("策略2开空call,"));
			 }
			else if(  gsATM == false &&  (gsAskPrice1 - gsLastPrice) <10 && gCurrentMarketData[k].LastPrice > gsLastPrice && gCurrentMarketData[k].LastPrice > 50 ){
				gCurrentMarketData[k].Suggestion = OPEN_SHORT;
				gCurrentMarketData[k].SuggestVolume = 1;
				gCurrentMarketData[k].SuggestBatchVolume = 1;
				gCurrentMarketData[k].SuggestPrice = gCurrentMarketData[k].LastPrice;
//				gCurrentMarketData[k].bOperation = false;
//				 ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_DISPLAY_INFO, 0,(LPARAM)_T("策略2开空put,"));
			}
			LeaveCriticalSection(&g_csInstrumentIDs[k]);
			
		}

	}
*/

//---  end of model two for IO option

 	

//-- collect TF and T data every 5 seconds
/* ///!
	dc_end = time(NULL);
    dc_timeval = difftime(dc_end, dc_start);

	 for( i =0; i<gsMarketDataNum; i++){

		EnterCriticalSection(&g_csInstrumentIDs[i]);
		memset(gsInstrumentID,0x0,sizeof(gsInstrumentID));
		strcpy_s(gsInstrumentID, gCurrentMarketData[i].InstrumentID);
		LeaveCriticalSection(&g_csInstrumentIDs[i]);

		if(strcmp(gsInstrumentID,"TF1609") == 0)
			SpreadExist ++;
		else if(strcmp(gsInstrumentID,"TF1606") == 0)
			SpreadExist ++;		
	 }

	if (dc_timeval >= 5 && SpreadExist == 1){
		bTFTdatacollect = true;
		dc_start = dc_end;
		SpreadExist = -1;
	}
	else{
		bTFTdatacollect = false;
		SpreadExist = -1;
	}

	 if( bTFTdatacollect == true){
		pTFDelta = new CTFDelta;
	    for( i =0; i<gsMarketDataNum; i++){

		   EnterCriticalSection(&g_csInstrumentIDs[i]);
		   memset(gsInstrumentID,0x0,sizeof(gsInstrumentID));
		   strcpy_s(gsInstrumentID, gCurrentMarketData[i].InstrumentID);
		   gsLastPrice = gCurrentMarketData[i].LastPrice;
		   gsPreSettlementPrice = gCurrentMarketData[i].PreSettlementPrice;
		   LeaveCriticalSection(&g_csInstrumentIDs[i]);

		   if(strcmp(gsInstrumentID,"TF1609") == 0)
			  pTFDelta->TFupdown = (gsLastPrice -  gsPreSettlementPrice) * 1000;
		   else if(strcmp(gsInstrumentID,"TF1606") == 0)
			  pTFDelta->Tupdown = (gsLastPrice -  gsPreSettlementPrice) * 1000;		
	    }
		pTFDelta->TFTSpread = (pTFDelta->Tupdown - pTFDelta->TFupdown);
		pTFDelta->CurTime  = CTime::GetCurrentTime();
		pTFDelta->LastTime = time(NULL);
		g_TFDelta.AddTail(pTFDelta);

		gCurrentMarketData[1].TFTSpread = pTFDelta->TFTSpread;
		bTFTdatacollect = false;
	 }

//-- end of collect data for check

	check_end = time(NULL);
    check_timeval = difftime(check_end, check_start);

//--  check TF and T data for trading every 5 seconds
	if (check_timeval >= 10 ){
		bTFTdatacheck = true;
		check_start = check_end;
	}
	else{
		bTFTdatacheck = false;
	}
    if( bTFTdatacheck == true){
       pos = g_TFDelta.GetHeadPosition();
	   while (pos != NULL){
	      pTFDelta = g_TFDelta.GetAt(pos);
		  if ( pTFDelta->TFTSpread > TFTstatus.TFTPosSpread ){
			  TFTstatus.TFTPosSpread = pTFDelta->TFTSpread;
			  TFTstatus.TimeForPosSpread = pTFDelta->LastTime;
		  }
		  else if( pTFDelta->TFTSpread < TFTstatus.TFTNegSpread ){
			  TFTstatus.TFTNegSpread = pTFDelta->TFTSpread;
			  TFTstatus.TimeForNegSpread =  pTFDelta->LastTime;
		  }
		  g_TFDelta.GetNext(pos);
	   }
	   pTFDelta = g_TFDelta.GetTail();

	   if( difftime( TFTstatus.TimeForPosSpread , TFTstatus.TimeForNegSpread ) > 0 ){
		  if( pTFDelta->TFTSpread >= -5 &&  pTFDelta->TFTSpread <= 5 ){
			  if (TFTstatus.TFTPosSpread >= 80){
				  TFTstatus.trader_status = OPEN_SHORT ; //开空
			  }
		  }
		  else if( pTFDelta->TFTSpread > -40 &&  pTFDelta->TFTSpread < 40 ){
			  TFTstatus.market_status = DISORDER_MARKET;
			  TFTstatus.trader_status = NONE_POSITION;
		  }
		  else if (pTFDelta->TFTSpread >= 40 && pTFDelta->TFTSpread < 80){
			  TFTstatus.market_status = BULL_MARKET;
			  TFTstatus.trader_status = BULLISH_VIEW;
		  }
		  else if (pTFDelta->TFTSpread > 80){
			  TFTstatus.market_status = BULL_MARKET;
			  TFTstatus.trader_status = BULLISH_WAIT;
          }
	   }
	   else{
		  if( pTFDelta->TFTSpread >= -5 &&  pTFDelta->TFTSpread <= 5 ){
			  if (TFTstatus.TFTNegSpread <= -80){
				  TFTstatus.trader_status = OPEN_LONG ; //开多
			  }
		  }
		  else if( pTFDelta->TFTSpread > -40 &&  pTFDelta->TFTSpread < 40 ){
			  TFTstatus.market_status = DISORDER_MARKET;
			  TFTstatus.trader_status = NONE_POSITION;
		  }
		  else if (pTFDelta->TFTSpread <= -40 && pTFDelta->TFTSpread > -80){
			  TFTstatus.market_status = BEAR_MARKET;
			  TFTstatus.trader_status = BEARISH_VIEW;
		  }
		  else if (pTFDelta->TFTSpread <= -80){
			  TFTstatus.market_status = BEAR_MARKET;
			  TFTstatus.trader_status = BEARISH_WAIT;
		  }

	   }

	   EnterCriticalSection(&g_csInstrumentIDs[1]);
	   gCurrentMarketData[1].Suggestion = TFTstatus.trader_status;
	   gCurrentMarketData[1].SuggestVolume = 1;
	   gCurrentMarketData[1].SuggestBatchVolume = 1;
	   gCurrentMarketData[1].SuggestPrice = gCurrentMarketData[1].LastPrice;
	   LeaveCriticalSection(&g_csInstrumentIDs[1]);

	   bTFTdatacheck = false;
	}
*/
//-- end of check for TF/T

     
// --  send auto trading request
	 	for( i =0; i<gsMarketDataNum; i++){

		     EnterCriticalSection(&g_csInstrumentIDs[i]);
		     memset(gsInstrumentID,0x0,sizeof(gsInstrumentID));
		     strcpy_s(gsInstrumentID, gCurrentMarketData[i].InstrumentID);
			 gsSuggestion = gCurrentMarketData[i].Suggestion;
			 gsbOperation = gCurrentMarketData[i].bOperation;
			 gsSuggestPrice = gCurrentMarketData[i].SuggestPrice;
		     gsSuggestVolume  = gCurrentMarketData[i].SuggestVolume;
			 gsSuggestBatchVolume  = gCurrentMarketData[i].SuggestBatchVolume;
			 gsMaxOpenLongVolume = gCurrentMarketData[i].MaxOpenLongVolume;
			 gsMaxOpenShortVolume = gCurrentMarketData[i].MaxOpenShortVolume;
			 gsWaitTime = gCurrentMarketData[i].OrderWaitTime;
			 gsbOption = gCurrentMarketData[i].bOption;
			 gsDeviation = gCurrentMarketData[i].deviation ;

			 gsAskPrice1 = gCurrentMarketData[i].AskPrice1;
			 gsAskVolume1 = gCurrentMarketData[i].AskVolume1;
			 gsBidPrice1 = gCurrentMarketData[i].BidPrice1;
			 gsBidVolume1 =  gCurrentMarketData[i].BidVolume1;
			 gsLastPrice =  gCurrentMarketData[i].LastPrice;
			 LeaveCriticalSection(&g_csInstrumentIDs[i]);

	         curOrderNum = 0;
			 curPositionNum = 0;
	         EnterCriticalSection(&g_csInvestorOrder);
	         for( num=0; num<gOrder_num; num++){
				 if(strcmp(gsInstrumentID,gInvestorOrder[num].InstrumentID) == 0 && 
					( gInvestorOrder[num].OrderStatus == THOST_FTDC_OST_NoTradeQueueing  ||
					  gInvestorOrder[num].OrderStatus == THOST_FTDC_OST_PartTradedQueueing) )
				    curOrderNum += gInvestorOrder[num].VolumeTotalOriginal;
			 }
			 LeaveCriticalSection(&g_csInvestorOrder);

			 EnterCriticalSection(&g_csInvestorPosition);
			 for( num=0; num<gPosition_num; num++){
				  if(strcmp(gsInstrumentID,gInvestorPosition[num].InstrumentID) == 0)
					  curPositionNum = gInvestorPosition[num].Position;
			 }
			 LeaveCriticalSection(&g_csInvestorPosition);	

			 if ( (gsSuggestion == OPEN_SHORT) && (curPositionNum + curOrderNum) > gsMaxOpenShortVolume )
			     continue;
			 else if ( (gsSuggestion == OPEN_LONG) && (curPositionNum + curOrderNum) > gsMaxOpenLongVolume )
				 continue;

		     if( ( gsSuggestion == OPEN_SHORT || gsSuggestion == OPEN_LONG) && gsbOperation == false){

				 EnterCriticalSection(&g_csOrderReq);	

				 pOrderReq = new COrderReq ;
				 strcpy_s(pOrderReq->InstrumentID,gsInstrumentID);
///				 if( gsSuggestion == OPEN_SHORT)					// 挂单测试
///					  gsSuggestPrice = gsAskPrice1 - 1;
				 pOrderReq->LimitPrice = gsSuggestPrice;
				 if ( gsSuggestion == OPEN_LONG)
					 pOrderReq->Direction = THOST_FTDC_D_Buy;
				 else if( gsSuggestion == OPEN_SHORT)
					 pOrderReq->Direction = THOST_FTDC_D_Sell;

				 pOrderReq->TotalVolume  = gsSuggestVolume;
				 pOrderReq->BatchVolume  = gsSuggestBatchVolume;
				 pOrderReq->TradedVolume = 0;
				 pOrderReq->CombOffsetFlag[0] = THOST_FTDC_OF_Open;
				 pOrderReq->AskPrice1 = gsAskPrice1;
				 pOrderReq->AskVolume1 = gsAskVolume1;
				 pOrderReq->BidPrice1 = gsBidPrice1;
				 pOrderReq->BidVolume1 =  gsBidVolume1;
				 pOrderReq->ElapsedTime = time(NULL);
				 pOrderReq->PairID = 0;
				 pOrderReq->CostPrice = 0;
				 pOrderReq->Profit = 0;
				 pOrderReq->PosiDirection = THOST_FTDC_PD_Net;
				 pOrderReq->StopLossPrice = 0;
				 pOrderReq->StopProfitPrice = 0;
				 pOrderReq->WaitTime = gsWaitTime;
				 pOrderReq->bAutoClose = false;
				 pOrderReq->bOption = gsbOption;
				 strcpy_s(pOrderReq->ExchangeID,"");
				 strcpy_s(pOrderReq->OrderSysID,"");
				 pOrderReq->SessionID = -1;
				 pOrderReq->deviation = gsDeviation ;

				 pOrderReq->OrderStatus = BatchOrderReady;
				 if(g_bTrade)
					g_OrderReq.AddTail(pOrderReq);
				 LeaveCriticalSection(&g_csOrderReq);

				 EnterCriticalSection(&g_csInstrumentIDs[i]);
				 gCurrentMarketData[i].bOperation = true;
				 LeaveCriticalSection(&g_csInstrumentIDs[i]);
		      }

///-- update market data for order request ???
/*
			EnterCriticalSection(&g_csOrderReq);	 
			pos = g_OrderReq.GetHeadPosition();
			while (pos != NULL){
				pOrderReq= g_OrderReq.GetAt(pos);
				if( strcmp(gsInstrumentID, pOrderReq->InstrumentID) == 0  &&
					( pOrderReq->OrderStatus != PairOrderCompleted || pOrderReq->OrderStatus != BatchOrderCompleted)){
					pOrderReq->AskPrice1 = gsAskPrice1;
					pOrderReq->AskVolume1 = gsAskVolume1;
					pOrderReq->BidPrice1 = gsBidPrice1;
					pOrderReq->BidVolume1 =  gsBidVolume1;
					if( pOrderReq->bOption == false)
					    pOrderReq->LastPrice = gsLastPrice;
					if( pOrderReq->PosiDirection == THOST_FTDC_PD_Long )
						pOrderReq->Profit = pOrderReq->LastPrice - pOrderReq->CostPrice;
					else if ( pOrderReq->PosiDirection == THOST_FTDC_PD_Short )
						pOrderReq->Profit =  pOrderReq->CostPrice - pOrderReq->LastPrice;
				}
				g_OrderReq.GetNext(pos);
			}
			LeaveCriticalSection(&g_csOrderReq);
*/
//-- end of update

//-- send auto pair order
/*   ///!
		     if( strcmp(gsInstrumentID, "TF1606") == 0 && gsbOperation == false &&
				 (tHighestPrice-tLowestPrice) < 0.04 && (tHighestPrice-tLowestPrice) > -0.04 &&
				 (tLastPrice-tPrevPrice) <  0.02 && (tLastPrice-tPrevPrice) >  -0.02){
				 int gs_iPairID;
	             EnterCriticalSection(&g_csPairID);
				 gs_iPairID = g_iPairID++;
	             LeaveCriticalSection(&g_csPairID);

				 EnterCriticalSection(&g_csOrderReq);	

				 pOrderReq = new COrderReq ;
				 strcpy_s(pOrderReq->InstrumentID,gsInstrumentID);
				 pOrderReq->Direction = THOST_FTDC_D_Sell;
				 pOrderReq->TotalVolume  = 1;
				 pOrderReq->BatchVolume  = 1;
				 pOrderReq->TradedVolume = 0;
				 pOrderReq->CombOffsetFlag[0] = THOST_FTDC_OF_Open;
				 pOrderReq->AskPrice1 = gsAskPrice1;
				 pOrderReq->AskVolume1 = gsAskVolume1;
				 pOrderReq->BidPrice1 = gsBidPrice1;
				 pOrderReq->BidVolume1 =  gsBidVolume1;
				 pOrderReq->LimitPrice = pOrderReq->AskPrice1 + 0.005;
///				 pOrderReq->LimitPrice = pOrderReq->AskPrice1 ;
				 pOrderReq->CostPrice = 0;
				 pOrderReq->Profit = 0;
				 pOrderReq->PosiDirection = THOST_FTDC_PD_Net;
				 pOrderReq->StopLossPrice = -0.02;
				 pOrderReq->StopProfitPrice = 0.005;
				 pOrderReq->HoldTime = 60;
				 pOrderReq->PairID = gs_iPairID;
				 *pOrderReq->OrderSysID = 0;
				 pOrderReq->ElapsedTime = time(NULL);
				 pOrderReq->OrderStatus = PairOrderReady;
				 g_OrderReq.AddTail(pOrderReq);

				 pOrderReq = new COrderReq ;
				 strcpy_s(pOrderReq->InstrumentID,gsInstrumentID);
				 pOrderReq->Direction = THOST_FTDC_D_Buy;
				 pOrderReq->TotalVolume  = 1;
				 pOrderReq->BatchVolume  = 1;
				 pOrderReq->TradedVolume = 0;
				 pOrderReq->CombOffsetFlag[0] = THOST_FTDC_OF_Open;
				 pOrderReq->AskPrice1 = gsAskPrice1;
				 pOrderReq->AskVolume1 = gsAskVolume1;
				 pOrderReq->BidPrice1 = gsBidPrice1;
				 pOrderReq->BidVolume1 =  gsBidVolume1;
				 pOrderReq->LimitPrice = pOrderReq->BidPrice1 - 0.005;
///				 pOrderReq->LimitPrice = pOrderReq->BidPrice1 ;
				 pOrderReq->CostPrice = 0;
				 pOrderReq->Profit = 0;
				 pOrderReq->PosiDirection = THOST_FTDC_PD_Net;
				 pOrderReq->StopLossPrice = -0.02;
				 pOrderReq->StopProfitPrice = 0.005;
				 pOrderReq->HoldTime = 60;
				 pOrderReq->PairID = -gs_iPairID;
				 *pOrderReq->OrderSysID = 0;
				 pOrderReq->ElapsedTime = time(NULL);
				 pOrderReq->OrderStatus = PairOrderReady;
				 g_OrderReq.AddTail(pOrderReq);

				 LeaveCriticalSection(&g_csOrderReq);

				 EnterCriticalSection(&g_csInstrumentIDs[i]);
				 gCurrentMarketData[i].bOperation = true;
				 LeaveCriticalSection(&g_csInstrumentIDs[i]);
			 }
//-- end of pair order

//-- send auto trend order
			 else if( strcmp(gsInstrumentID, "TF1606") == 0 && gsbOperation == false &&
				 ( (tHighestPrice-tLowestPrice) >= 0.04  || (tHighestPrice-tLowestPrice) <= -0.04 ) &&
				 ((tLastPrice-tPrevPrice) >=  0.025 || (tLastPrice-tPrevPrice) <=  -0.025)){

				 EnterCriticalSection(&g_csOrderReq);	

				 pOrderReq = new COrderReq ;
				 strcpy_s(pOrderReq->InstrumentID,gsInstrumentID);

				 pOrderReq->TotalVolume  = 1;
				 pOrderReq->BatchVolume  = 1;
				 pOrderReq->TradedVolume = 0;
				 pOrderReq->CombOffsetFlag[0] = THOST_FTDC_OF_Open;
				 pOrderReq->AskPrice1 = gsAskPrice1;
				 pOrderReq->AskVolume1 = gsAskVolume1;
				 pOrderReq->BidPrice1 = gsBidPrice1;
				 pOrderReq->BidVolume1 =  gsBidVolume1;

				 if( (tLastPrice-tPrevPrice) >=  0.025 ){
					 pOrderReq->Direction = THOST_FTDC_D_Buy;
					 pOrderReq->LimitPrice = pOrderReq->BidPrice1;
				 }
				 else if( (tLastPrice-tPrevPrice) <=  -0.025 ){
				     pOrderReq->Direction = THOST_FTDC_D_Sell;
					 pOrderReq->LimitPrice = pOrderReq->AskPrice1;
				 }
				 pOrderReq->CostPrice = 0;
				 pOrderReq->Profit = 0;
				 pOrderReq->PosiDirection = THOST_FTDC_PD_Net;
				 pOrderReq->StopLossPrice = -0.02;
				 pOrderReq->StopProfitPrice = 0.05;
				 pOrderReq->PairID = 0;
				 *pOrderReq->OrderSysID = 0;
				 pOrderReq->ElapsedTime = time(NULL);
				 pOrderReq->HoldTime = 120;
				 pOrderReq->bAutoClose = true;
				 pOrderReq->OrderStatus = BatchOrderReady;

				 g_OrderReq.AddTail(pOrderReq);
				 LeaveCriticalSection(&g_csOrderReq);

				 EnterCriticalSection(&g_csInstrumentIDs[i]);
				 gCurrentMarketData[i].bOperation = true;
				 LeaveCriticalSection(&g_csInstrumentIDs[i]);
			 }
//-- end of trend order
*/
	    }
// -- end of send auto trading request


// --  send auto close/delete order request
//	 TThostFtdcPriceType	        gsLastPrice;


	 for( i=0; i<gOrder_num; i++){

		EnterCriticalSection(&g_csInvestorOrder);
		memset(gsInstrumentID,0x0,sizeof(gsInstrumentID));
		strcpy_s(gsInstrumentID,  gInvestorOrder[i].InstrumentID);
		gsbOperation = gInvestorOrder[i].bOperation;
		gsOrderStatus = gInvestorOrder[i].OrderStatus;
		memset(gsActiveTime,0x0,sizeof(gsActiveTime));
		strcpy_s(gsActiveTime,gInvestorOrder[i].ActiveTime);
		gsDirection = gInvestorOrder[i].Direction;
		gsCombOffsetFlag = gInvestorOrder[i].CombOffsetFlag[0];
		gsLimitPrice = gInvestorOrder[i].LimitPrice;
		gsVolumeTotalOriginal = gInvestorOrder[i].VolumeTotalOriginal;
		memset(gsOrderSysID, 0x0, sizeof(gsOrderSysID));
		strcpy_s(gsOrderSysID,gInvestorOrder[i].OrderSysID);
		memset(gsExchangeID, 0x0, sizeof(gsExchangeID));
		strcpy_s(gsExchangeID,gInvestorOrder[i].ExchangeID);
		LeaveCriticalSection(&g_csInvestorOrder);

		if( gsOrderStatus == THOST_FTDC_OST_AllTraded && gsbOperation == false &&
			  ( gsInstrumentID[0] == 'T' || strcmp(gsInstrumentID,"TF") == 0 ) ){
			   gsLastPrice = 0;
			   nowtime = time(NULL);
			   convtime = Get_time_t(gsActiveTime);
			   check_timeval = difftime(nowtime, convtime);
			   if( check_timeval > 60 * 5){
				   for( j =0; j<gsMarketDataNum; j++){

				       EnterCriticalSection(&g_csInstrumentIDs[j]); 
					   if(strcmp(gCurrentMarketData[j].InstrumentID,gsInstrumentID) == 0){
						  gsLastPrice = gCurrentMarketData[j].LastPrice;
						  gsAskPrice1 = gCurrentMarketData[j].AskPrice1;
						  gsAskVolume1 =  gCurrentMarketData[j].AskVolume1;
						  gsBidPrice1 = gCurrentMarketData[j].BidPrice1;
						  gsBidVolume1 =  gCurrentMarketData[j].BidVolume1;
						  LeaveCriticalSection(&g_csInstrumentIDs[j]);
						  break;
					   }
					   LeaveCriticalSection(&g_csInstrumentIDs[j]);

				   }
				   if( gsDirection == THOST_FTDC_D_Buy && gsCombOffsetFlag == THOST_FTDC_OF_Open &&
					   gsLastPrice > gsLimitPrice && (gsLastPrice - 50) < gsLimitPrice ){

					   EnterCriticalSection(&g_csOrderReq);
					   pOrderReq = new COrderReq ;
				       strcpy_s(pOrderReq->InstrumentID, gsInstrumentID);
				       pOrderReq->LimitPrice = gsLastPrice;
					   pOrderReq->Direction = THOST_FTDC_D_Sell;

					   pOrderReq->TotalVolume  = gsVolumeTotalOriginal;
				       pOrderReq->BatchVolume  =  gsVolumeTotalOriginal;
					   pOrderReq->TradedVolume = 0;
				       pOrderReq->CombOffsetFlag[0] = THOST_FTDC_OF_Close;
				      
					   pOrderReq->AskPrice1 = gsAskPrice1;
				       pOrderReq->AskVolume1 = gsAskVolume1;
				       pOrderReq->BidPrice1 = gsBidPrice1;
				       pOrderReq->BidVolume1 =  gsBidVolume1;
					   pOrderReq->ElapsedTime = time(NULL);

					   pOrderReq->OrderStatus = BatchOrderReady;
///!				   g_OrderReq.AddTail(pOrderReq);
					   LeaveCriticalSection(&g_csOrderReq);

					   EnterCriticalSection(&g_csInvestorOrder);
					   gInvestorOrder[i].bOperation = true;
					   LeaveCriticalSection(&g_csInvestorOrder);
				   }
///				   else if( gsDirection == THOST_FTDC_D_Sell && gsCombOffsetFlag == THOST_FTDC_OF_Open &&
///					   gsLastPrice < gsLimitPrice && (LastPrice + 50) < gsLimitPrice ){
///				   }
			   }
		   }
		else if( (gsOrderStatus == THOST_FTDC_OST_NoTradeQueueing || gsOrderStatus == THOST_FTDC_OST_PartTradedQueueing) &&  gsbOperation == false){
			   nowtime = time(NULL);
			   convtime = Get_time_t(gsActiveTime);
			   check_timeval = difftime(nowtime, convtime);
			   if( check_timeval > 60 * 10){
					   EnterCriticalSection(&g_csOrderReq);
					   pOrderReq = new COrderReq ;
				       strcpy_s(pOrderReq->InstrumentID, gsInstrumentID);
					   strcpy_s(pOrderReq->OrderSysID, gsOrderSysID);
					   strcpy_s(pOrderReq->ExchangeID, gsExchangeID);
					   pOrderReq->ElapsedTime = time(NULL);

				       pOrderReq->OrderStatus = DeleteOrderReqReady;
///!					   g_OrderReq.AddTail(pOrderReq);
					   LeaveCriticalSection(&g_csOrderReq);

					   EnterCriticalSection(&g_csInvestorOrder);
					   gInvestorOrder[i].bOperation = true;
					   LeaveCriticalSection(&g_csInvestorOrder);

			   }
		}
		
	  }

// --  end of send auto close/delete order request

	 /*
// -- check tick data
	 TThostFtdcPriceType	t_LastPrice = 0;
	 time_t t_ElapsedTime = 0;
	 bool bLast = false;
	 int count = 1;
	 FILE *stream;
	 char filename[30]= "tick.log";

	 if(difftime(tick_endtime, tick_starttime) < 60){
	   EnterCriticalSection(&g_csTickData);	 
//	   pos = g_tickdata.GetHeadPosition();
	   pos = g_tickdata.GetTailPosition();
	  
	   while (pos != NULL){
		 ptickdata = g_tickdata.GetAt(pos);
//		 g_tickdata.GetNext(pos);

		 if(strcmp("T1603",ptickdata->InstrumentID) == 0  && bLast == false){
			t_LastPrice =  ptickdata->LastPrice;
			t_ElapsedTime = ptickdata->ElapsedTime;
			bLast = true;

		 }

        if( strcmp("T1603",ptickdata->InstrumentID) == 0  &&
			difftime(t_ElapsedTime, ptickdata->ElapsedTime) > 60 * count ){
//			 ( t_LastPrice - ptickdata->LastPrice  ) * 1000 /60;
			 if ( count == 1){
	             fopen_s( &stream,filename, "a+" );
                 fprintf(stream,"---\r\n");
	             fclose(stream);
				 tick_starttime = time(NULL);
			 }
	         fopen_s( &stream,filename, "a+" );
             fprintf(stream,"t1603: %f , %f, %f \r\n", t_LastPrice, ptickdata->LastPrice,
				      ( t_LastPrice - ptickdata->LastPrice  ) * 1000 /60 );
	         fclose(stream);
			 count ++;
		}

		 g_tickdata.GetPrev(pos);
	  }
	  LeaveCriticalSection(&g_csTickData);
	  tick_endtime = time(NULL);
	 }
// -- end of check tick data
*/
//	 ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_QUERY_POSITION, 0, 0);

	 ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_QUERY_MARKETDATA, 0, 0);

	 Sleep(500);
	 
	 }

     return  0 ;

 } 

 extern UINT TraderThread(LPVOID pParam) 
 { 
     LPTSTR    pMessage = (LPTSTR)pParam;

	 time_t order_check_start, order_check_end, pos_check_start, pos_check_end, orderreq_check_end;
	 double order_check_timeval, pos_check_timeval, orderreq_check_timeval;
	 bool bOrderCheck, bPositionCheck;
	 int iResult;
	 TThostFtdcPriceType		gsBidPrice1;
	 TThostFtdcPriceType		gsAskPrice1;
	 TThostFtdcPriceType		gsLastPrice;

	 POSITION pos;
	 COrderReq *pOrderReq;

	 COrderReq *pOrderReqChanged;
	 static CTypedPtrList<CPtrList, COrderReq*> OrderReqChangedList;
	 int	gsMarketDataNum, i, ChangedListNum, count;
	 int    PairOrderNum[200],pair_count;
	 
     bOrderCheck = false;
	 bPositionCheck = false;

	 order_check_start = time(NULL);
	 pos_check_start  = time(NULL);


	 while (true){
   	   Sleep(500);
	   pair_count = 0;
	   for( i=0; i<200; i++)
		  PairOrderNum[i] = 0;

	   EnterCriticalSection(&g_csOrderReq);	 
	   pos = g_OrderReq.GetHeadPosition();
	   while (pos != NULL){
		 pOrderReq= g_OrderReq.GetAt(pos);
		 orderreq_check_end = time(NULL);

		  if( pOrderReq->OrderStatus == PairOrderReady ){
			  iResult = CreateOrder(pOrderReq);							// create order for pair request
			  if( iResult == 0 ) 
			      pOrderReq->OrderStatus = PairOrderSubmitted;
		  }
		  else if( pOrderReq->OrderStatus == PairOrderTraded){
			  pOrderReq->CostPrice = pOrderReq->LimitPrice;
			  if ( pOrderReq->Direction == THOST_FTDC_D_Buy ){
///				  pOrderReq->LimitPrice = pOrderReq->AskPrice1 + 0.005;
				  pOrderReq->LimitPrice = pOrderReq->CostPrice + pOrderReq->StopProfitPrice;
				  pOrderReq->PosiDirection = THOST_FTDC_PD_Long;
				  pOrderReq->Direction = THOST_FTDC_D_Sell;
			  }
			  else if( pOrderReq->Direction == THOST_FTDC_D_Sell ){
///				  pOrderReq->LimitPrice = pOrderReq->BidPrice1 - 0.005;
				  pOrderReq->LimitPrice = pOrderReq->CostPrice - pOrderReq->StopProfitPrice;
				  pOrderReq->PosiDirection = THOST_FTDC_PD_Short;
				  pOrderReq->Direction = THOST_FTDC_D_Buy;
			  }
			  pOrderReq->CombOffsetFlag[0] = THOST_FTDC_OF_Close;
			  pOrderReq->TradedVolume = 0;
			  pOrderReq->ElapsedTime = time(NULL);
			  PairOrderNum[pair_count++] = pOrderReq->PairID;
			  iResult = CreateOrder(pOrderReq);							// create order for pair request
			  if( iResult == 0 ) 
			      pOrderReq->OrderStatus = PairOrderCloseSubmitted;
		  }
		  else if( pOrderReq->OrderStatus == PairOrderCloseReady ){
			  if( pOrderReq->PosiDirection == THOST_FTDC_PD_Long )
				  pOrderReq->LimitPrice = pOrderReq->AskPrice1; 
			  else if( pOrderReq->PosiDirection == THOST_FTDC_PD_Short )
				  pOrderReq->LimitPrice = pOrderReq->BidPrice1;
			  pOrderReq->ElapsedTime = time(NULL);
			  iResult = CreateOrder(pOrderReq);						  // create close order for pair request
			  if( iResult == 0 ) 
			      pOrderReq->OrderStatus = PairOrderCloseSubmitted;
		  }
		  else if( pOrderReq->OrderStatus == PairOrderCloseSubmitted){
			  orderreq_check_timeval = orderreq_check_end - pOrderReq->ElapsedTime;
			  BOOL bDeleteOrder = true;
			  if( pOrderReq->PosiDirection == THOST_FTDC_PD_Long  &&
				  pOrderReq->LimitPrice == pOrderReq->AskPrice1)
				  bDeleteOrder = false;
			  else if( pOrderReq->PosiDirection == THOST_FTDC_PD_Short  &&
				  pOrderReq->LimitPrice == pOrderReq->BidPrice1)
				  bDeleteOrder = false;

			  if (  orderreq_check_timeval > pOrderReq->WaitTime && 
				  bDeleteOrder == true){
				 iResult = DeleteOrder(pOrderReq);
				 if(iResult == 0){
					
                    pOrderReq->OrderStatus = PairOrderCancelClose;
/* ///?
				    pOrderReqChanged = new COrderReq ;
				    strcpy_s(pOrderReqChanged->InstrumentID, pOrderReq->InstrumentID);
				    strcpy_s(pOrderReqChanged->OrderSysID,pOrderReq->OrderSysID);
				    strcpy_s(pOrderReqChanged->OrderRef,pOrderReq->OrderRef);
				    pOrderReqChanged->FrontID = pOrderReq->FrontID;
				    pOrderReqChanged->SessionID = pOrderReq->SessionID;
				    pOrderReqChanged->OrderStatus = PairOrderCancelClose;	   
				    OrderReqChangedList.AddTail(pOrderReqChanged);
*/
				 }
				else
				    pOrderReq->OrderStatus = PairOrderCloseSubmitted;
			  }
			  else if (pOrderReq->Profit < pOrderReq->StopLossPrice && orderreq_check_timeval > 15 ){
				 iResult = DeleteOrder(pOrderReq);
				 if(iResult == 0)
					pOrderReq->OrderStatus = PairOrderCancelClose;
				 else
				    pOrderReq->OrderStatus = PairOrderCloseSubmitted;
			  }
		  }
		 else if(pOrderReq->OrderStatus == PairOrderCancelClose){
			 pOrderReq->OrderStatus = pOrderReq->OrderStatus;
			 orderreq_check_timeval = orderreq_check_end - pOrderReq->ElapsedTime;

		 }
	     else if( pOrderReq->OrderStatus == PairOrderCloseTraded  ||
			      pOrderReq->OrderStatus == PairOrderCanceled){
				 pOrderReq->OrderStatus = PairOrderCompleted;
					  
				 pOrderReqChanged = new COrderReq ;
				 strcpy_s(pOrderReqChanged->InstrumentID, pOrderReq->InstrumentID);
				 pOrderReqChanged->PairID = pOrderReq->PairID;
				 pOrderReqChanged->OrderStatus = PairOrderCompleted;	   
				 OrderReqChangedList.AddTail(pOrderReqChanged);
		  }

		 else if( pOrderReq->OrderStatus == BatchOrderReady ) {
			  iResult = CreateOrder(pOrderReq);							// create order for batch order request
			  if( iResult == 0 ) 
			      pOrderReq->OrderStatus = BatchOrderSubmitted;
		 }
		  else if(  pOrderReq->OrderStatus == BatchOrderSubmitted ){
			 orderreq_check_timeval = orderreq_check_end - pOrderReq->ElapsedTime;
			 if (  orderreq_check_timeval > pOrderReq->WaitTime ){
				 iResult = DeleteOrder(pOrderReq);
				 if(iResult == 0 && (pOrderReq->bAutoClose == true || pOrderReq->bOption == true ) ){
				    pOrderReq->OrderStatus = BatchOrderCompleted;
					  
				    pOrderReqChanged = new COrderReq ;
				    strcpy_s(pOrderReqChanged->InstrumentID, pOrderReq->InstrumentID);
				    pOrderReqChanged->OrderStatus = BatchOrderCompleted;	   
				    OrderReqChangedList.AddTail(pOrderReqChanged);
				 }
				 else if(iResult == 0 && pOrderReq->bAutoClose == false){
				    pOrderReq->ElapsedTime = time(NULL);
					pOrderReq->OrderStatus = BatchOrderCancelOpen;

				    pOrderReqChanged = new COrderReq ;
				    strcpy_s(pOrderReqChanged->InstrumentID, pOrderReq->InstrumentID);
				    strcpy_s(pOrderReqChanged->OrderSysID,pOrderReq->OrderSysID);
				    strcpy_s(pOrderReqChanged->OrderRef,pOrderReq->OrderRef);
				    pOrderReqChanged->FrontID = pOrderReq->FrontID;
				    pOrderReqChanged->SessionID = pOrderReq->SessionID;
				    pOrderReqChanged->OrderStatus = BatchOrderCancelOpen;	   
				    OrderReqChangedList.AddTail(pOrderReqChanged);
				 }
				 else
                    pOrderReq->OrderStatus = BatchOrderSubmitted;

			 }
		 }
		 else if( pOrderReq->OrderStatus == BatchOrderTraded){
			 if( pOrderReq->TradedVolume >=  pOrderReq->TotalVolume && pOrderReq->bAutoClose == false){
				 pOrderReq->OrderStatus = BatchOrderCompleted;
					  
				 pOrderReqChanged = new COrderReq ;
				 strcpy_s(pOrderReqChanged->InstrumentID, pOrderReq->InstrumentID);
				 pOrderReqChanged->OrderStatus = BatchOrderCompleted;	   
				 OrderReqChangedList.AddTail(pOrderReqChanged);
			 }
			 else if( pOrderReq->TradedVolume >=  pOrderReq->TotalVolume && pOrderReq->bAutoClose == true){
			     pOrderReq->CostPrice = pOrderReq->LimitPrice;
			     if ( pOrderReq->Direction == THOST_FTDC_D_Buy ){
				      pOrderReq->LimitPrice = pOrderReq->CostPrice + pOrderReq->StopProfitPrice;
				      pOrderReq->PosiDirection = THOST_FTDC_PD_Long;
				      pOrderReq->Direction = THOST_FTDC_D_Sell;
			     }
			     else if( pOrderReq->Direction == THOST_FTDC_D_Sell ){
				       pOrderReq->LimitPrice = pOrderReq->CostPrice - pOrderReq->StopProfitPrice;
				       pOrderReq->PosiDirection = THOST_FTDC_PD_Short;
				       pOrderReq->Direction = THOST_FTDC_D_Buy;
			     }
			     pOrderReq->CombOffsetFlag[0] = THOST_FTDC_OF_Close;
			     pOrderReq->TradedVolume = 0;
			     pOrderReq->ElapsedTime = time(NULL);

			     iResult = CreateOrder(pOrderReq);                     // create auto close order
			     if( iResult == 0 ) 
			         pOrderReq->OrderStatus = BatchOrderCloseSubmitted;
			 }
			 else{
				 pOrderReq->ElapsedTime = time(NULL);
				 iResult = CreateOrder(pOrderReq);					  // create order for rest order number
				 if( iResult == 0) 
			         pOrderReq->OrderStatus = BatchOrderSubmitted;
			 }
		 }
		 else if( pOrderReq->OrderStatus == BatchOrderCloseReady ){
			  if( pOrderReq->PosiDirection == THOST_FTDC_PD_Long )
				  pOrderReq->LimitPrice = pOrderReq->AskPrice1; 
			  else if( pOrderReq->PosiDirection == THOST_FTDC_PD_Short )
				  pOrderReq->LimitPrice = pOrderReq->BidPrice1;
			  pOrderReq->ElapsedTime = time(NULL);
			  iResult = CreateOrder(pOrderReq);					 // create order for closing 
			  if( iResult == 0 ) 
			      pOrderReq->OrderStatus = BatchOrderCloseSubmitted;
		  }
		  else if( pOrderReq->OrderStatus == BatchOrderCloseSubmitted){
			  orderreq_check_timeval = orderreq_check_end - pOrderReq->ElapsedTime;
			  if (  orderreq_check_timeval > pOrderReq->WaitTime ){
				 iResult = DeleteOrder(pOrderReq);
				 if(iResult == 0){
                    pOrderReq->OrderStatus = BatchOrderCancelClose;
				 }
			  }
			  else if (pOrderReq->Profit < pOrderReq->StopLossPrice && orderreq_check_timeval > 15 ){
				 iResult = DeleteOrder(pOrderReq);
				 if(iResult == 0)
					pOrderReq->OrderStatus = BatchOrderCancelClose;
				 else
				    pOrderReq->OrderStatus = BatchOrderCloseSubmitted;
			  }
		  }
		 else if(pOrderReq->OrderStatus == PairOrderCancelClose){
			 pOrderReq->OrderStatus = pOrderReq->OrderStatus;
		 }
	     else if( pOrderReq->OrderStatus == BatchOrderCloseTraded ||
			 pOrderReq->OrderStatus == BatchOrderCanceled){
				 pOrderReq->OrderStatus = BatchOrderCompleted;
					  
				 pOrderReqChanged = new COrderReq ;
				 strcpy_s(pOrderReqChanged->InstrumentID, pOrderReq->InstrumentID);
				 pOrderReqChanged->OrderStatus = BatchOrderCompleted;	   
				 OrderReqChangedList.AddTail(pOrderReqChanged);
		  }
		 else if( pOrderReq->OrderStatus == DeleteOrderReqReady  ){
			 iResult = DeleteOrder(pOrderReq);
			 if( iResult == 0) 
			     pOrderReq->OrderStatus = BatchOrderCompleted;
		 }


		 g_OrderReq.GetNext(pos);
	   }


// ---  delete pair order
	   for( i=0; i<200; i++){
		    if( PairOrderNum[i] == 0 )
			   break;
 
	        pos = g_OrderReq.GetHeadPosition();
	        while (pos != NULL){
		           pOrderReq = g_OrderReq.GetAt(pos);
				   if ( PairOrderNum[i] == - pOrderReq->PairID && 
					   pOrderReq->OrderStatus == PairOrderSubmitted ){
					   iResult = DeleteOrder(pOrderReq);
					   if( iResult == 0 ){ 
					   	   pOrderReq->OrderStatus = PairOrderCancelSubmitted;
/*					  
				           pOrderReqChanged = new COrderReq ;
				           strcpy_s(pOrderReqChanged->InstrumentID, pOrderReq->InstrumentID);
				           pOrderReqChanged->PairID = pOrderReq->PairID;
				           pOrderReqChanged->OrderStatus = PairOrderCompleted;	   
				           OrderReqChangedList.AddTail(pOrderReqChanged);
*/						   
					   }
					   else
						   pOrderReq->OrderStatus = PairOrderTraded;

					   break;
				   }
		 		   g_OrderReq.GetNext(pos);
	         }

	   }
// --- end of delete pair order

	   LeaveCriticalSection(&g_csOrderReq);

//--- reset  gCurrentMarketData[i].bOperation and make  OrderReqChangedList empty
	   EnterCriticalSection(&g_csMarketData_num);
	   gsMarketDataNum = gMarketData_num;
       LeaveCriticalSection(&g_csMarketData_num);

	   count = 0;
	   ChangedListNum = OrderReqChangedList.GetCount();
	   pos = OrderReqChangedList.GetHeadPosition();
	   while (pos != NULL && count < ChangedListNum){
		 pOrderReqChanged= OrderReqChangedList.GetAt(pos);
		 if( pOrderReqChanged->OrderStatus == BatchOrderCompleted ){
	         for( i =0; i<gsMarketDataNum; i++){
  		         EnterCriticalSection(&g_csInstrumentIDs[i]);
				 if(  strcmp( gCurrentMarketData[i].InstrumentID,  pOrderReqChanged->InstrumentID) == 0 ){
			          gCurrentMarketData[i].bOperation = false;
					  gCurrentMarketData[i].Suggestion = WAIT_MARKET;
			     }
		         LeaveCriticalSection(&g_csInstrumentIDs[i]);
	         }
		 }
		 else if( pOrderReqChanged->OrderStatus == PairOrderCompleted ){
	         for( i =0; i<gsMarketDataNum; i++){
  		         EnterCriticalSection(&g_csInstrumentIDs[i]);
				 if(  strcmp( gCurrentMarketData[i].InstrumentID,  pOrderReqChanged->InstrumentID) == 0 ){
					  gCurrentMarketData[i].PairID += pOrderReqChanged->PairID;
					  if( gCurrentMarketData[i].PairID == 0)
			              gCurrentMarketData[i].bOperation = false;
			     }
		         LeaveCriticalSection(&g_csInstrumentIDs[i]);
	         }
		 }
		 else if( pOrderReqChanged->OrderStatus == BatchOrderCancelOpen ||
			 pOrderReqChanged->OrderStatus == BatchOrderCancelClose ||
			 pOrderReqChanged->OrderStatus == PairOrderCancelClose){
	         for( i = 0; i<gsMarketDataNum; i++){
  		         EnterCriticalSection(&g_csInstrumentIDs[i]);
				 if(  strcmp( gCurrentMarketData[i].InstrumentID,  pOrderReqChanged->InstrumentID) == 0 ){
					 gsLastPrice = gCurrentMarketData[i].LastPrice;
		             gsAskPrice1 = gCurrentMarketData[i].AskPrice1;
					 gsBidPrice1 =  gCurrentMarketData[i].BidPrice1;

					 LeaveCriticalSection(&g_csInstrumentIDs[i]);
					 break;
			     }
		         LeaveCriticalSection(&g_csInstrumentIDs[i]);
	         }

			 EnterCriticalSection(&g_csOrderReq);	 
	         pos = g_OrderReq.GetHeadPosition();
	         while (pos != NULL ){
		            pOrderReq= g_OrderReq.GetAt(pos);
					if(strcmp(pOrderReqChanged->InstrumentID, pOrderReq->InstrumentID) == 0 
						&& strcmp(pOrderReqChanged->OrderRef,pOrderReq->OrderRef) == 0 ){
							pOrderReq->AskPrice1 = gsAskPrice1;
							pOrderReq->BidPrice1 = gsBidPrice1;
							if( pOrderReq->bOption == false ){
							  if( pOrderReq->Direction == THOST_FTDC_D_Buy )
								  pOrderReq->LimitPrice = gsBidPrice1;
							  else 
								  pOrderReq->LimitPrice = gsAskPrice1;
							}
							break;
					}
					g_OrderReq.GetNext(pos);
		      }
			 LeaveCriticalSection(&g_csOrderReq);
		 }

		 delete pOrderReqChanged;
		 OrderReqChangedList.GetNext(pos);
		 count ++;
	   }
	   OrderReqChangedList.RemoveAll();
//--- end of reset


   	   Sleep(500);

	   order_check_end = time(NULL);
       order_check_timeval = difftime(order_check_end, order_check_start);

	   pos_check_end = time(NULL);
       pos_check_timeval = difftime(pos_check_end, pos_check_start);

	   if (order_check_timeval >= 15 ){
		   bOrderCheck = true;
		   order_check_start = order_check_end;
	   }

	   if( bOrderCheck == true){
 		   CheckOrder();
		   bOrderCheck = false;
	   }

	   if (pos_check_timeval >= 30 ){
		   bPositionCheck = true;
		   pos_check_start = pos_check_end;
	   }

	   if( bPositionCheck == true){
 		   CheckPosition();
		   CheckAccountInfo();
		   bPositionCheck = false;
	   }

	 }

	 return 0;
 }

static int CreateOrder(COrderReq *pOrderReq)
{
	 TThostFtdcOrderRefType	sORDER_REF;	//报单引用
	CThostFtdcInputOrderField req;
	int iResult;

	EnterCriticalSection(&g_csOrderRef);
	sprintf_s(sORDER_REF, "%d", gNextOrderRef++);
	LeaveCriticalSection(&g_csOrderRef);

	memset(&req, 0, sizeof(req));
	///经纪公司代码
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	///投资者代码
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);
	///合约代码
	strcpy_s(req.InstrumentID, pOrderReq->InstrumentID);
	///报单引用
	strcpy_s(req.OrderRef, sORDER_REF);
	///用户代码
//	TThostFtdcUserIDType	UserID;
	///报单价格条件: 限价
	req.OrderPriceType = THOST_FTDC_OPT_LimitPrice;
	///买卖方向: 
	req.Direction = pOrderReq->Direction;

	///组合开平标志: 开仓
	req.CombOffsetFlag[0] = pOrderReq->CombOffsetFlag[0];
	///组合投机套保标志
	req.CombHedgeFlag[0] = THOST_FTDC_HF_Speculation;
	///价格
	req.LimitPrice = pOrderReq->LimitPrice;
	///数量
	if (pOrderReq->BatchVolume == 0)
		req.VolumeTotalOriginal = pOrderReq->TotalVolume;
	else
		req.VolumeTotalOriginal = pOrderReq->BatchVolume;
	///有效期类型: 当日有效
	req.TimeCondition = THOST_FTDC_TC_GFD;
	///GTD日期
//	TThostFtdcDateType	GTDDate;
	///成交量类型: 任何数量
	req.VolumeCondition = THOST_FTDC_VC_AV;
	///最小成交量: 1
	req.MinVolume = 1;
	///触发条件: 立即
	req.ContingentCondition = THOST_FTDC_CC_Immediately;
	///止损价
//	TThostFtdcPriceType	StopPrice;
	///强平原因: 非强平
	req.ForceCloseReason = THOST_FTDC_FCC_NotForceClose;
	///自动挂起标志: 否
	req.IsAutoSuspend = 0;
	///业务单元
//	TThostFtdcBusinessUnitType	BusinessUnit;
	///请求编号
//	TThostFtdcRequestIDType	RequestID;
	///用户强评标志: 否
	req.UserForceClose = 0;

	iResult = 0;


	EnterCriticalSection(&g_csRequestID);
    iResult = g_pTXUserApi->ReqOrderInsert(&req, ++g_iRequestID);
	LeaveCriticalSection(&g_csRequestID);

	if(iResult != 0)
		return iResult;

	strcpy_s(pOrderReq->OrderRef, sORDER_REF);
	pOrderReq->FrontID = g_FrontID;
	pOrderReq->SessionID = g_SessionID;

	char buffer[200], sDir[10], sOpenClose[10];
	memset(sDir, 0x0, 10);
	memset(sOpenClose, 0x0, 10);
	memset(buffer, 0x0, 200);

	if(req.CombOffsetFlag[0] == THOST_FTDC_OF_Open)
		strcpy_s(sOpenClose,  "开");
	else if(req.CombOffsetFlag[0] == THOST_FTDC_OF_Close)
		strcpy_s(sOpenClose,  "平");

	if(req.Direction == THOST_FTDC_D_Buy)
		strcpy_s(sDir,  "买");
	else if(req.Direction == THOST_FTDC_D_Sell)
		strcpy_s(sDir,  "卖");

	if(req.CombOffsetFlag[0] == THOST_FTDC_OF_Open)
		sprintf_s(buffer,"合约%s%s仓：%s %d 手 价格 %f 偏差:%f \r\n",req.InstrumentID, sOpenClose, 
		          sDir,req.VolumeTotalOriginal,req.LimitPrice, pOrderReq->deviation );
	else
	    sprintf_s(buffer,"合约%s%s仓：%s %d 手 价格 %f\r\n",req.InstrumentID, sOpenClose, 
		          sDir,req.VolumeTotalOriginal,req.LimitPrice);

	INT len = MultiByteToWideChar(CP_ACP, 0, buffer, strlen(buffer)+1, 0, 0);
//	TCHAR *str = new TCHAR[len+1];
	TCHAR str[200];
	MultiByteToWideChar(CP_ACP, 0, buffer,strlen(buffer)+1, str,len+1);

	 ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_DISPLAY_INFO, 0,(LPARAM)str);

	return iResult;
}

static int ChangeOrder(COrderReq *pOrderReq)
{

	CThostFtdcInputOrderActionField req;
	memset(&req, 0, sizeof(req));
	///经纪公司代码
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	///投资者代码
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);
	///报单操作引用
//	TThostFtdcOrderActionRefType	OrderActionRef;
	///报单引用
	strcpy_s(req.OrderRef, pOrderReq->OrderRef);
	///请求编号
//	TThostFtdcRequestIDType	RequestID;
	///前置编号
	req.FrontID = pOrderReq->FrontID;
	///会话编号
	req.SessionID =  pOrderReq->SessionID;
	///交易所代码
//	TThostFtdcExchangeIDType	ExchangeID;
//	strcpy_s(req.ExchangeID, "CFFEX");
	strcpy_s(req.ExchangeID, pOrderReq->ExchangeID);
	///报单编号
//	TThostFtdcOrderSysIDType	OrderSysID;
	strcpy_s(req.OrderSysID, pOrderReq->OrderSysID);
	///操作标志
	req.ActionFlag = THOST_FTDC_AF_Modify;
	///价格
//	TThostFtdcPriceType	LimitPrice;
	req.LimitPrice = pOrderReq->LimitPrice;
	///数量变化
//	TThostFtdcVolumeType	VolumeChange;
	///用户代码
//	TThostFtdcUserIDType	UserID;
	///合约代码
	strcpy_s(req.InstrumentID, pOrderReq->InstrumentID);

	EnterCriticalSection(&g_csRequestID);
	int iResult = g_pTXUserApi->ReqOrderAction(&req, ++g_iRequestID);
	LeaveCriticalSection(&g_csRequestID);

	if(iResult != 0)
		return iResult;
/*
	char buffer[100], sDir[10], sOpenClose[10];
	memset(sDir, 0x0, 10);
	memset(sOpenClose, 0x0, 10);
	memset(buffer, 0x0, 100);


	sprintf_s(buffer,"合约%s撤单：编号%s\r\n",pOrderReq->InstrumentID, pOrderReq->OrderSysID);

	INT len = MultiByteToWideChar(CP_ACP, 0, buffer, strlen(buffer)+1, 0, 0);
	TCHAR *str = new TCHAR[len+1];
	MultiByteToWideChar(CP_ACP, 0, buffer,strlen(buffer)+1, str,len+1);

	 ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_DISPLAY_INFO, 0,(LPARAM)str);
*/
	return iResult;
}

static int DeleteOrder(COrderReq *pOrderReq)
{

	CThostFtdcInputOrderActionField req;
	memset(&req, 0, sizeof(req));



	///经纪公司代码
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	///投资者代码
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);
	///报单操作引用
//	TThostFtdcOrderActionRefType	OrderActionRef;
	///报单引用
//	strcpy(req.OrderRef, pOrder->OrderRef);
	///请求编号
//	TThostFtdcRequestIDType	RequestID;
	///前置编号
//	req.FrontID = FRONT_ID;
	///会话编号
//	req.SessionID = SESSION_ID;
	///交易所代码
//	TThostFtdcExchangeIDType	ExchangeID;
//	strcpy_s(req.ExchangeID, "CFFEX");
	strcpy_s(req.ExchangeID, pOrderReq->ExchangeID);
	///报单编号
//	TThostFtdcOrderSysIDType	OrderSysID;
	strcpy_s(req.OrderSysID, pOrderReq->OrderSysID);
	///操作标志
	req.ActionFlag = THOST_FTDC_AF_Delete;
	///价格
//	TThostFtdcPriceType	LimitPrice;
	///数量变化
//	TThostFtdcVolumeType	VolumeChange;
	///用户代码
//	TThostFtdcUserIDType	UserID;
	///合约代码
	strcpy_s(req.InstrumentID, pOrderReq->InstrumentID);

	EnterCriticalSection(&g_csRequestID);
	int iResult = g_pTXUserApi->ReqOrderAction(&req, ++g_iRequestID);
	LeaveCriticalSection(&g_csRequestID);

	if(iResult != 0)
		return iResult;
/*
	strcpy_s(pOrderReq->OrderRef, sORDER_REF);
	pOrderReq->FrontID = g_FrontID;
	pOrderReq->SessionID = g_SessionID;
*/
	char buffer[100], sDir[10], sOpenClose[10];
	memset(sDir, 0x0, 10);
	memset(sOpenClose, 0x0, 10);
	memset(buffer, 0x0, 100);


	sprintf_s(buffer,"合约%s撤单：编号%s\r\n",pOrderReq->InstrumentID, pOrderReq->OrderSysID);

	INT len = MultiByteToWideChar(CP_ACP, 0, buffer, strlen(buffer)+1, 0, 0);
	TCHAR *str = new TCHAR[len+1];
	MultiByteToWideChar(CP_ACP, 0, buffer,strlen(buffer)+1, str,len+1);

	 ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_DISPLAY_INFO, 0,(LPARAM)str);

	return iResult;
}


static int CheckPosition()
{
	CThostFtdcQryInvestorPositionField req;
	int iResult;

	memset(&req, 0, sizeof(req));
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);
	strcpy_s(req.InstrumentID, "");

	EnterCriticalSection(&g_csRequestID);
    iResult = g_pTXUserApi->ReqQryInvestorPosition(&req,  ++g_iRequestID);
	LeaveCriticalSection(&g_csRequestID);

	return iResult;

}

static int CheckOrder()
{

	CThostFtdcQryOrderField req;
	int iResult;

	memset(&req, 0, sizeof(req));
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);
	strcpy_s(req.InstrumentID, "");

	EnterCriticalSection(&g_csRequestID);
    iResult = g_pTXUserApi->ReqQryOrder(&req,++g_iRequestID);
	LeaveCriticalSection(&g_csRequestID);
	
	return iResult;
}

static int CheckAccountInfo()
{


	CThostFtdcQryTradingAccountField req;
	int iResult;

	memset(&req, 0, sizeof(req));
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);


	EnterCriticalSection(&g_csRequestID);
	iResult = g_pTXUserApi->ReqQryTradingAccount(&req, ++g_iRequestID);
	LeaveCriticalSection(&g_csRequestID);
	
	return iResult;
}


static time_t Get_time_t(char *strtime)
{
	time_t curtime, convtime;
	struct tm caltm;

	curtime= time(NULL);
	localtime_s(&caltm,&curtime);
	 
	sscanf_s(strtime,"%2d:%2d:%2d",&caltm.tm_hour,&caltm.tm_min,&caltm.tm_sec);

	convtime = mktime(&caltm);

    return convtime;

}

 extern UINT StockOptionThread(LPVOID pParam) 
 { 
     LPTSTR    pMessage = (LPTSTR)pParam;

	 time_t order_check_start, order_check_end, pos_check_start;
	 bool bOrderCheck, bPositionCheck;
	 int i;
	 double total_premium, total_UpDown;
	 struct StockOptionMarketData_s etf50;
	 double deviation;
	 int deviation_ratio;
	 double call_deviation;
	 double put_deviation;

     bOrderCheck = false;
	 bPositionCheck = false;

	 order_check_start = time(NULL);
	 pos_check_start  = time(NULL);

	 memset(&etf50, 0x0, sizeof(StockOptionMarketData_s));
	 strcpy_s(etf50.ContractID,"sh510050");

	 while (true){
		 total_premium = 0;
		 total_UpDown = 0;
		 ReqStockMarketData(&etf50);
//		 etf50.LastPrice = 2.53;

		 for(i = 0; i < gStockOptionMarketData_num; i++){
			 ReqStockMarketData(&gStockOptionMarketData[i]);
		 }

		 for(i = 0; i < gStockOptionMarketData_num; i++){
		
			 if ( gStockOptionMarketData[i].CallPut == 'C'&&(etf50.LastPrice > gStockOptionMarketData[i].StrikePrice ) ){
			     gStockOptionMarketData[i].premium = 
				     gStockOptionMarketData[i].StrikePrice + gStockOptionMarketData[i].LastPrice -  etf50.LastPrice;
				 gStockOptionMarketData[i].ATM = true;

				 deviation = etf50.LastPrice - gStockOptionMarketData[i].StrikePrice;
				 deviation_ratio = (int)(deviation * 20);
				 gStockOptionMarketData[i].delta_ratio = 0.5 + 0.05 * deviation_ratio;
				 if ( gStockOptionMarketData[i].delta_ratio > 0.9 )
					 gStockOptionMarketData[i].delta_ratio = 0.9;
			}
			else if (  gStockOptionMarketData[i].CallPut == 'C' && (etf50.LastPrice <= gStockOptionMarketData[i].StrikePrice ) ){
			      gStockOptionMarketData[i].premium = gStockOptionMarketData[i].LastPrice;
				   gStockOptionMarketData[i].ATM = false;

				 deviation =  gStockOptionMarketData[i].StrikePrice - etf50.LastPrice;
				 deviation_ratio = (int)(deviation * 20);
				 gStockOptionMarketData[i].delta_ratio = 0.5 - 0.05 * deviation_ratio;
				 if ( gStockOptionMarketData[i].delta_ratio < 0.1 )
					 gStockOptionMarketData[i].delta_ratio = 0.1;
			}
			else if ( gStockOptionMarketData[i].CallPut == 'P'  && (etf50.LastPrice <= gStockOptionMarketData[i].StrikePrice ) ){
				  gStockOptionMarketData[i].premium = 
					  gStockOptionMarketData[i].LastPrice - (gStockOptionMarketData[i].StrikePrice - etf50.LastPrice ) ;
				   gStockOptionMarketData[i].ATM = true;

				 deviation =  gStockOptionMarketData[i].StrikePrice - etf50.LastPrice;
				 deviation_ratio = (int)(deviation * 20);
				 gStockOptionMarketData[i].delta_ratio = 0.5 + 0.05 * deviation_ratio;
				 if ( gStockOptionMarketData[i].delta_ratio > 0.9 )
					 gStockOptionMarketData[i].delta_ratio = 0.9;

			}
			else if (  gStockOptionMarketData[i].CallPut == 'P'  && (etf50.LastPrice > gStockOptionMarketData[i].StrikePrice ) ){
				  gStockOptionMarketData[i].premium =  gStockOptionMarketData[i].LastPrice ;
				  gStockOptionMarketData[i].ATM = false;

				 deviation =  etf50.LastPrice - gStockOptionMarketData[i].StrikePrice;
				 deviation_ratio = (int)(deviation * 20);
				 gStockOptionMarketData[i].delta_ratio = 0.5 - 0.05 * deviation_ratio;
				 if ( gStockOptionMarketData[i].delta_ratio < 0.1 )
					 gStockOptionMarketData[i].delta_ratio = 0.1;
		    }

			total_premium =  total_premium  + gStockOptionMarketData[i].premium;
			total_UpDown = total_UpDown + gStockOptionMarketData[i].UpDown;
		 }
	     

	     FILE *stream;
	     char filename[30]= "etf50_option.log";
		

	     fopen_s( &stream,filename, "a+" );

//---  model one for 50ETF option


	for( i =0; i<gStockOptionMarketData_num; i++){
		if(strcmp(gStockOptionMarketData[i].ContractTarget,"50ETF") == 0
//			&& strcmp(gStockOptionMarketData[i].ContractID, "10000514" ) != 0 
			){
			call_deviation = 0;
			put_deviation  = 0;

			if( gStockOptionMarketData[i].CallPut == 'C' ){
			    call_deviation = ( gStockOptionMarketData[i].LastPrice - gStockOptionMarketData[i].PreSettlementPrice) 
					- ( etf50.LastPrice - etf50.PreSettlementPrice ) * gStockOptionMarketData[i].delta_ratio;
				 gStockOptionMarketData[i].deviation = call_deviation;
			}
			else if( gStockOptionMarketData[i].CallPut == 'P' ){
			    put_deviation = ( gStockOptionMarketData[i].LastPrice - gStockOptionMarketData[i].PreSettlementPrice)
					+ ( etf50.LastPrice - etf50.PreSettlementPrice ) * gStockOptionMarketData[i].delta_ratio  ;
				 gStockOptionMarketData[i].deviation = put_deviation;
			}

			if( call_deviation >= 0.03 && gStockOptionMarketData[i].PreSettlementPrice != 0 && 
				(gStockOptionMarketData[i].BidPrice1 - gStockOptionMarketData[i].LastPrice) > - 0.005 &&
				gStockOptionMarketData[i].AskPrice1 > 0){
				gStockOptionMarketData[i].Suggestion = OPEN_SHORT;
				gStockOptionMarketData[i].SuggestVolume = 1;
				gStockOptionMarketData[i].SuggestBatchVolume = 1;
				gStockOptionMarketData[i].SuggestPrice = gStockOptionMarketData[i].LastPrice - 0.001;
				gStockOptionMarketData[i].bOperation = true;
			}
			else if( call_deviation <= -0.03 && gStockOptionMarketData[i].PreSettlementPrice != 0 && 
				( gStockOptionMarketData[i].LastPrice - gStockOptionMarketData[i].AskPrice1) > -0.01  &&
				gStockOptionMarketData[i].BidPrice1 > 0){
				gStockOptionMarketData[i].Suggestion = OPEN_LONG;
				gStockOptionMarketData[i].SuggestVolume = 1;
				gStockOptionMarketData[i].SuggestBatchVolume = 1;
				gStockOptionMarketData[i].SuggestPrice = gStockOptionMarketData[i].LastPrice + 0.001;
				gStockOptionMarketData[i].bOperation = true;
			}
			else if( put_deviation >= 0.03 && gStockOptionMarketData[i].PreSettlementPrice != 0 && 
				(gStockOptionMarketData[i].BidPrice1 - gStockOptionMarketData[i].LastPrice) > - 0.005 &&
				gStockOptionMarketData[i].AskPrice1 > 0){
				gStockOptionMarketData[i].Suggestion = OPEN_SHORT;
				gStockOptionMarketData[i].SuggestVolume = 1;
				gStockOptionMarketData[i].SuggestBatchVolume = 1;
				gStockOptionMarketData[i].SuggestPrice = gStockOptionMarketData[i].LastPrice - 0.001;
				gStockOptionMarketData[i].bOperation = true;
			}
			else if( put_deviation <= -0.03 && gStockOptionMarketData[i].PreSettlementPrice != 0 && 
				( gStockOptionMarketData[i].LastPrice - gStockOptionMarketData[i].AskPrice1) > -0.01 &&
				gStockOptionMarketData[i].BidPrice1 > 0){
				gStockOptionMarketData[i].Suggestion = OPEN_LONG;
				gStockOptionMarketData[i].SuggestVolume = 1;
				gStockOptionMarketData[i].SuggestBatchVolume = 1;
				gStockOptionMarketData[i].SuggestPrice = gStockOptionMarketData[i].LastPrice + 0.001;
				gStockOptionMarketData[i].bOperation = true;
			}

			int iStrikePrice = gStockOptionMarketData[i].StrikePrice*1000;
			if( gStockOptionMarketData[i].bOperation == true && gStockOptionMarketData[i].Suggestion == OPEN_LONG && 
				gStockOptionMarketData[i].CallPut == 'C')
				fprintf(stream,"%s %s 50ETF%s购%d  buy  %.4f 偏差 %.4f\r\n",etf50.LocalTime,gStockOptionMarketData[i].ContractID,
				       gStockOptionMarketData[i].ContractEndDate,iStrikePrice, gStockOptionMarketData[i].SuggestPrice, call_deviation);
			else if ( gStockOptionMarketData[i].bOperation == true && gStockOptionMarketData[i].Suggestion == OPEN_SHORT  &&
				gStockOptionMarketData[i].CallPut == 'C')
				fprintf(stream,"%s %s 50ETF%s购%d  sell %.4f 偏差 %.4f\r\n",etf50.LocalTime,gStockOptionMarketData[i].ContractID,
				       gStockOptionMarketData[i].ContractEndDate,iStrikePrice, gStockOptionMarketData[i].SuggestPrice, call_deviation);
			else if( gStockOptionMarketData[i].bOperation == true && gStockOptionMarketData[i].Suggestion == OPEN_LONG && 
				gStockOptionMarketData[i].CallPut == 'P')
				fprintf(stream,"%s %s 50ETF%s沽%d  buy  %.4f 偏差 %.4f\r\n",etf50.LocalTime,gStockOptionMarketData[i].ContractID,
				       gStockOptionMarketData[i].ContractEndDate,iStrikePrice, gStockOptionMarketData[i].SuggestPrice, put_deviation);
			else if ( gStockOptionMarketData[i].bOperation == true && gStockOptionMarketData[i].Suggestion == OPEN_SHORT  &&
				gStockOptionMarketData[i].CallPut == 'P')
				fprintf(stream,"%s %s 50ETF%s沽%d  sell %.4f 偏差 %.4f\r\n",etf50.LocalTime,gStockOptionMarketData[i].ContractID,
				       gStockOptionMarketData[i].ContractEndDate,iStrikePrice, gStockOptionMarketData[i].SuggestPrice, put_deviation);

			gStockOptionMarketData[i].bOperation = false;
		}


	}
//---  end of model one for IO option
	fclose(stream);
		 ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_QUERY_STOCKMARKETDATA, 0, 0);
		 Sleep(3000);

	 }

	 return 0;
 }
static void sendhttp()
{
	 CInternetSession session;
     session.SetOption(INTERNET_OPTION_CONNECT_TIMEOUT, 1000 * 20);
     session.SetOption(INTERNET_OPTION_CONNECT_BACKOFF, 1000);
     session.SetOption(INTERNET_OPTION_CONNECT_RETRIES, 1);

     CHttpConnection* pConnection = session.GetHttpConnection(TEXT("hq.sinajs.cn"),(INTERNET_PORT)80);
     CHttpFile* pFile = pConnection->OpenRequest( CHttpConnection::HTTP_VERB_GET,
                                             TEXT("/list=CON_OP_10000490"));
	 CString szHeaders = L"Accept: audio/x-aiff, audio/basic, audio/midi,\
                     audio/mpeg, audio/wav, image/jpeg, image/gif, image/jpg, image/png,\
                     image/mng, image/bmp, text/plain, text/html, text/htm\r\n";

    pFile->AddRequestHeaders(szHeaders);

    pFile->SendRequest();

	DWORD dwRet;
    pFile->QueryInfoStatusCode(dwRet);

    if(dwRet != HTTP_STATUS_OK)
    {
       CString errText;
       errText.Format(L"POST出错，错误码：%d", dwRet);
       AfxMessageBox(errText);
    }
    else
    {
      ULONGLONG len = pFile->GetLength();
      char buf[2000];
      int numread;
      CString filepath;
      CString strFile = L"response.txt";
      filepath.Format(L".\\%s", strFile);

      CFile myfile( filepath, CFile::modeCreate|CFile::modeWrite|CFile::typeBinary);
//	  CFile myfile( filepath, CFile::modeReadWrite|CFile::typeBinary);
	  myfile.SeekToEnd();
	
      while ((numread = pFile->Read(buf,sizeof(buf)-1)) > 0)
      {
          buf[numread] = '\0';
          strFile += buf;
          myfile.Write(buf, numread);
      }
      myfile.Close();
	  ReadPrice(buf);
    }


    session.Close();
    pFile->Close(); 
    delete pFile;
}

static void ReadPrice(char *in_str)
{

	unsigned int i,j, comma_count, len;
	char ch, *comma=NULL;
	char sLastPrice[20], sAskPrice1[20], sBidPrice1[20] ;
	double  LastPrice, AskPrice1, BidPrice1;
	
	
	comma_count=0;
	j = 0;
	len = strlen(in_str);
	memset(sLastPrice, 0x0, 20);
	memset(sAskPrice1, 0x0, 20);
	memset(sBidPrice1, 0x0, 20);

    for( i = 0 ; i < len; i ++){
		 ch = in_str[i]; 

		 if(comma_count == 1)
			sBidPrice1[j++] = ch;
		 if(comma_count == 2)
			sLastPrice[j++] = ch;
		 if(comma_count == 3)
			sAskPrice1[j++] = ch;

		 if(  ch == ','){
			 comma_count ++;
			 if( comma_count == 2 || comma_count == 3 || comma_count == 4)
				 j = 0;
		 }
 	}

	comma = strchr(sBidPrice1,',');
	if(comma)*comma = 0;

	comma = strchr(sLastPrice,',');
	if(comma)*comma = 0;

	comma = strchr(sAskPrice1,',');
	if(comma)*comma = 0;

	LastPrice = atof(sLastPrice);
    AskPrice1 = atof(sAskPrice1);
	BidPrice1 = atof(sBidPrice1);
}



//static void ReqStockOptionMarketData(int code_num)
static void ReqStockMarketData(struct StockOptionMarketData_s *pStockMarketData)
{
	 CInternetSession session;
     session.SetOption(INTERNET_OPTION_CONNECT_TIMEOUT, 1000 * 20);
     session.SetOption(INTERNET_OPTION_CONNECT_BACKOFF, 1000);
     session.SetOption(INTERNET_OPTION_CONNECT_RETRIES, 1);

     CHttpConnection* pConnection = session.GetHttpConnection(TEXT("hq.sinajs.cn"),(INTERNET_PORT)80);

	 char buffer[100];

     CHttpFile* pFile = NULL;
	 CString szHeaders = L"Accept: audio/x-aiff, audio/basic, audio/midi,\
                     audio/mpeg, audio/wav, image/jpeg, image/gif, image/jpg, image/png,\
                     image/mng, image/bmp, text/plain, text/html, text/htm\r\n";

	 memset(buffer, 0x0, 100);
	 if(pStockMarketData->CallPut == 'C' || pStockMarketData->CallPut == 'P')
		strcpy_s(buffer,"/list=CON_OP_");
	 else
		strcpy_s(buffer,"/list=");

	 strcat_s(buffer,pStockMarketData->ContractID);

	 INT len = MultiByteToWideChar(CP_UTF8, 0, buffer, strlen(buffer)+1, 0, 0);
	 TCHAR *str = new TCHAR[len+1];
	 MultiByteToWideChar(CP_UTF8, 0, buffer,strlen(buffer)+1, str,len+1);

	 pFile =  pConnection->OpenRequest( CHttpConnection::HTTP_VERB_GET, str);
	 if( pFile == NULL)
		 return;

     pFile->AddRequestHeaders(szHeaders);

     pFile->SendRequest();

	 DWORD dwRet;
     pFile->QueryInfoStatusCode(dwRet);

    if(dwRet != HTTP_STATUS_OK)
    {
       CString errText;
       errText.Format(L"POST出错，错误码：%d", dwRet);
       AfxMessageBox(errText);
    }
    else
    {
      ULONGLONG len = pFile->GetLength();
      char buf[2000];
      int numread;
 	
      while ((numread = pFile->Read(buf,sizeof(buf)-1)) > 0)
      {
          buf[numread] = '\0';
      }
	 if(pStockMarketData->CallPut == 'C' || pStockMarketData->CallPut == 'P')
	    ReadStockOptionPrice(buf, pStockMarketData);
	 else
	    ReadStockPrice(buf, pStockMarketData);
    }


    session.Close();
    pFile->Close(); 
    delete pFile;
	delete str;
}


static void ReadStockOptionPrice(char *in_str, struct StockOptionMarketData_s *pStockMarketData)
{

	unsigned int i,j, comma_count, len;
	char ch, *comma=NULL;
	char sLastPrice[20], sAskPrice1[20], sBidPrice1[20], sPreSettlementPrice[20];
//	double  LastPrice, AskPrice1, BidPrice1;
	
	
	comma_count=0;
	j = 0;
	len = strlen(in_str);
	memset(sLastPrice, 0x0, 20);
	memset(sAskPrice1, 0x0, 20);
	memset(sBidPrice1, 0x0, 20);

    for( i = 0 ; i < len; i ++){
		 ch = in_str[i]; 

		 if(comma_count == 1)
			sBidPrice1[j++] = ch;
		 if(comma_count == 2)
			sLastPrice[j++] = ch;
		 if(comma_count == 3)
			sAskPrice1[j++] = ch;
		 if(comma_count == 8)
			sPreSettlementPrice[j++] = ch;

		 if(  ch == ','){
			 comma_count ++;
			 if( comma_count == 2 || comma_count == 3 || comma_count == 4 || comma_count == 9)
				 j = 0;
		 }

 	}

	comma = strchr(sBidPrice1,',');
	if(comma)*comma = 0;

	comma = strchr(sLastPrice,',');
	if(comma)*comma = 0;

	comma = strchr(sAskPrice1,',');
	if(comma)*comma = 0;

	comma = strchr(sPreSettlementPrice,',');
	if(comma)*comma = 0;

	pStockMarketData->LastPrice = atof(sLastPrice);
	pStockMarketData->AskPrice1 = atof(sAskPrice1);
	pStockMarketData->BidPrice1 = atof(sBidPrice1);
	pStockMarketData->PreSettlementPrice = atof(sPreSettlementPrice);
	pStockMarketData->UpDown = pStockMarketData->LastPrice - pStockMarketData->PreSettlementPrice;
	pStockMarketData->ElapsedTime = time(NULL);
}


static void ReadStockPrice(char *in_str, struct StockOptionMarketData_s *pStockMarketData)
{

	unsigned int i,j, comma_count, len;
	char ch, *comma=NULL;
	char sLastPrice[20], sAskPrice1[20], sBidPrice1[20], sPreSettlementPrice[20];
//	double  LastPrice, AskPrice1, BidPrice1;
	
	
	comma_count=0;
	j = 0;
	len = strlen(in_str);
	memset(sLastPrice, 0x0, 20);
	memset(sAskPrice1, 0x0, 20);
	memset(sBidPrice1, 0x0, 20);

    for( i = 0 ; i < len; i ++){
		 ch = in_str[i]; 

		 if(comma_count == 6)
			sBidPrice1[j++] = ch;
		 if(comma_count == 3)
			sLastPrice[j++] = ch;
		 if(comma_count == 7)
			sAskPrice1[j++] = ch;
		 if(comma_count == 2)
			sPreSettlementPrice[j++] = ch;

		 if(  ch == ','){
			 comma_count ++;
			 if( comma_count == 3 || comma_count == 4 || comma_count == 7 || comma_count == 8)
				 j = 0;
		 }

 	}

	comma = strchr(sBidPrice1,',');
	if(comma)*comma = 0;

	comma = strchr(sLastPrice,',');
	if(comma)*comma = 0;

	comma = strchr(sAskPrice1,',');
	if(comma)*comma = 0;

	comma = strchr(sPreSettlementPrice,',');
	if(comma)*comma = 0;

	pStockMarketData->LastPrice = atof(sLastPrice);
	pStockMarketData->AskPrice1 = atof(sAskPrice1);
	pStockMarketData->BidPrice1 = atof(sBidPrice1);
	pStockMarketData->PreSettlementPrice = atof(sPreSettlementPrice);
	pStockMarketData->UpDown = pStockMarketData->LastPrice - pStockMarketData->PreSettlementPrice;
	pStockMarketData->ElapsedTime = time(NULL);

	struct tm timeinfo;
	time_t curtime = time(0);
	localtime_s(&timeinfo,&curtime);
    sprintf_s(pStockMarketData->LocalTime,"%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
	pStockMarketData->LocalTime[5] = 0;
}



// ======
