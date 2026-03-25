#include "stdafx.h"
#include "Resource.h"
#include "UserMsgs.h"
#include "OptionTraderSpi.h"
#include ".\ThostTraderApi\ThostFtdcTraderApi.h"

// USER_API参数
extern CThostFtdcTraderApi* g_pTXUserApi;

// 配置参数
extern char g_txFRONT_ADDR[];		// 前置地址
extern char g_txBROKER_ID[];		// 经纪公司代码
extern char g_txINVESTOR_ID[];		// 投资者代码
extern char g_txPASSWORD[];			// 用户密码
extern char g_authcode[];				// 验证码
extern char g_AppID[];					// APPID

extern char g_txINSTRUMENT_ID[];	// 合约代码
extern TThostFtdcPriceType	LIMIT_PRICE;	// 价格
extern TThostFtdcDirectionType	DIRECTION;	// 买卖方向

extern int g_iRequestID ;
extern int gNextOrderRef ;
extern int g_iPairID ;
extern TThostFtdcFrontIDType g_FrontID;
extern TThostFtdcSessionIDType g_SessionID;


// 会话参数
TThostFtdcFrontIDType	FRONT_ID;	//前置编号
TThostFtdcSessionIDType	SESSION_ID;	//会话编号
TThostFtdcOrderRefType	ORDER_REF;	//报单引用
TThostFtdcOrderRefType	EXECORDER_REF;	//执行宣告引用
TThostFtdcOrderRefType	FORQUOTE_REF;	//询价引用
TThostFtdcOrderRefType	QUOTE_REF;	//报价引用


extern CPosition gInvestorPosition;
extern int gPosition_num ;
//extern int gQueryPos_cnt;

extern char* gInstrumentIDs[];	
extern int g_numInstrumentID;


extern COrder  gInvestorOrder;
extern int     gOrder_num ;
//extern int     gQueryOrder_cnt;

extern CTypedPtrList<CPtrList, COrderReq*> g_OrderReq;

extern struct AccountInfo_s gAccountInfo;

extern CRITICAL_SECTION g_csInvestorPosition;
extern CRITICAL_SECTION g_csInvestorOrder;
extern CRITICAL_SECTION g_csRequestID;
extern CRITICAL_SECTION g_csOrderRef;
extern CRITICAL_SECTION g_csAccountInfo;
extern CRITICAL_SECTION g_csOrderReq;
extern CRITICAL_SECTION g_csPairID;

/*
COptionTraderSpi::COptionTraderSpi(void)
{
}
COptionTraderSpi::~COptionTraderSpi(void)
{
}
*/


// 流控判断
bool IsFlowControl(int iResult)
{
	return ((iResult == -2) || (iResult == -3));
}

void COptionTraderSpi::OnFrontConnected()
{

//	ReqUserLogin();
	ReqAuthenticate();
}


void COptionTraderSpi::ReqUserLogin()
{
	CThostFtdcReqUserLoginField req;
	memset(&req, 0, sizeof(req));
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	strcpy_s(req.UserID, g_txINVESTOR_ID);
	strcpy_s(req.Password, g_txPASSWORD);

	EnterCriticalSection(&g_csRequestID);
	int iResult =  g_pTXUserApi->ReqUserLogin(&req, ++g_iRequestID);
	LeaveCriticalSection(&g_csRequestID);

}

void COptionTraderSpi::OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin,
		CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{

	if (bIsLast && !IsErrorRspInfo(pRspInfo))
	{
		// 保存会话参数
		FRONT_ID = pRspUserLogin->FrontID;
		SESSION_ID = pRspUserLogin->SessionID;
		int iNextOrderRef = atoi(pRspUserLogin->MaxOrderRef);

		EnterCriticalSection(&g_csOrderRef);
		gNextOrderRef = iNextOrderRef;
		g_FrontID = FRONT_ID;
		g_SessionID = SESSION_ID;
		LeaveCriticalSection(&g_csOrderRef);

		iNextOrderRef++;
		sprintf_s(ORDER_REF, "%d", iNextOrderRef);
		sprintf_s(EXECORDER_REF, "%d", 1);
		sprintf_s(FORQUOTE_REF, "%d", 1);
		sprintf_s(QUOTE_REF, "%d", 1);
		///获取当前交易日
//		cerr << "--->>> 获取当前交易日 = " << g_pTXUserApi->GetTradingDay() << endl;
		///投资者结算结果确认
		ReqSettlementInfoConfirm();
	}
}

void COptionTraderSpi::OnRspAuthenticate(CThostFtdcRspAuthenticateField *pRspAuthenticateField, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast) 
{
	if (bIsLast && !IsErrorRspInfo(pRspInfo))
	{
		ReqUserLogin();
	}
}


int COptionTraderSpi::ReqAuthenticate()
{
	CThostFtdcReqAuthenticateField req;
	memset(&req, 0, sizeof(req));
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	strcpy_s(req.UserID, g_txINVESTOR_ID);
	strcpy_s(req.AppID, g_AppID);
	strcpy_s(req.AuthCode, g_authcode);

	EnterCriticalSection(&g_csRequestID);
	int iResult =  g_pTXUserApi->ReqAuthenticate(&req, ++g_iRequestID);
	LeaveCriticalSection(&g_csRequestID);
	
	return  iResult;

}


void COptionTraderSpi::ReqSettlementInfoConfirm()
{
	CThostFtdcSettlementInfoConfirmField req;
	memset(&req, 0, sizeof(req));
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);

	EnterCriticalSection(&g_csRequestID);
	int iResult = g_pTXUserApi->ReqSettlementInfoConfirm(&req, ++g_iRequestID);
	LeaveCriticalSection(&g_csRequestID);

//	cerr << "--->>> 投资者结算结果确认: " << iResult << ((iResult == 0) ? ", 成功" : ", 失败") << endl;
}


void COptionTraderSpi::OnRspSettlementInfoConfirm(CThostFtdcSettlementInfoConfirmField *pSettlementInfoConfirm, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
//	cerr << "--->>> " << "OnRspSettlementInfoConfirm" << endl;
	if (bIsLast && !IsErrorRspInfo(pRspInfo))
	{
		///请求查询资金账户
		ReqQryTradingAccount();
	}
}




void COptionTraderSpi::ReqQryTradingAccount()
{
	CThostFtdcQryTradingAccountField req;
	memset(&req, 0, sizeof(req));
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);
	while (true)
	{
		EnterCriticalSection(&g_csRequestID);
		int iResult = g_pTXUserApi->ReqQryTradingAccount(&req, ++g_iRequestID);
		LeaveCriticalSection(&g_csRequestID);

		if (!IsFlowControl(iResult))
		{
//			cerr << "--->>> 请求查询资金账户: "  << iResult << ((iResult == 0) ? ", 成功" : ", 失败") << endl;
			break;
		}
		else
		{
//			cerr << "--->>> 请求查询资金账户: "  << iResult << ", 受到流控" << endl;
			Sleep(1000);
		}
	} // while
}

void COptionTraderSpi::OnRspQryTradingAccount(CThostFtdcTradingAccountField *pTradingAccount, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
//	cerr << "--->>> " << "OnRspQryTradingAccount" << endl;
	if (bIsLast && !IsErrorRspInfo(pRspInfo))
	{
		///请求查询投资者持仓
///		ReqQryInvestorPosition("TF");
///		ReqQryInvestorPosition("IO1511");

		EnterCriticalSection(&g_csAccountInfo);
		gAccountInfo.Available       = pTradingAccount->Available;
		gAccountInfo.PreBalance      = pTradingAccount->PreBalance;
		gAccountInfo.Balance         = pTradingAccount->Balance;
		gAccountInfo.PositionProfit  = pTradingAccount->PositionProfit;
		gAccountInfo.CurrMargin      = pTradingAccount->CurrMargin;
		LeaveCriticalSection(&g_csAccountInfo);

		::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_QUERY_ACCOUNT, 0, 0);

	    ReqQryInvestorPosition("");
//		ReqQryInvestorPosition("T1512");

///		ReqQryInvestorPosition(gInstrumentIDs[gQueryPos_cnt]);
///		gQueryPos_cnt ++ ;
		///请求查询投资者委托
///		ReqQryMyOrder("IO1408-P-2400");


//		ReqQryMyPosition("IF1409");
//		for(int i=0; i<iInstrumentID; i++){
//			ReqQryMyPosition(ppInstrumentID[i]);
//		}
	}
}




void COptionTraderSpi::ReqQryInvestorPosition(TThostFtdcInstrumentIDType	InstrumentID)
{
	CThostFtdcQryInvestorPositionField req;
	memset(&req, 0, sizeof(req));
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);
	strcpy_s(req.InstrumentID, InstrumentID);
	while (true)
	{
        EnterCriticalSection(&g_csRequestID);
		int iResult = g_pTXUserApi->ReqQryInvestorPosition(&req,  ++g_iRequestID);
		LeaveCriticalSection(&g_csRequestID);

///		Sleep(500);
		if (!IsFlowControl(iResult))
		{
//			cerr << "--->>> 请求查询投资者持仓: "  << iResult << ((iResult == 0) ? ", 成功" : ", 失败") << endl;
			break;
		}
		else
		{
//			cerr << "--->>> 请求查询投资者持仓: "  << InstrumentID << ", 受到流控" << endl;

			Sleep(500);
		}
	} // while
}

void COptionTraderSpi::OnRspQryInvestorPosition(CThostFtdcInvestorPositionField *pInvestorPosition, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	int i, pos_num;
	bool bExist;
	struct CPosition_s *Position = NULL;
//	cerr << "--->>> " << "OnRspQryInvestorPosition" << endl;
	
//	if (bIsLast && !IsErrorRspInfo(pRspInfo))
	bExist = false;
	if (!IsErrorRspInfo(pRspInfo))
	{
		if(   pInvestorPosition != NULL ){
		   if(  pInvestorPosition->Position != 0 && pInvestorPosition->SettlementPrice != 0) {


			    EnterCriticalSection(&g_csInvestorPosition);
			   	for( pos_num=0; pos_num<gPosition_num; pos_num++){
					if(strcmp(gInvestorPosition[pos_num].InstrumentID,pInvestorPosition->InstrumentID) == 0 &&
						gInvestorPosition[pos_num].PosiDirection == pInvestorPosition->PosiDirection){
						bExist = true;
						break;
						}
				}


				strcpy_s(gInvestorPosition[pos_num].InstrumentID,pInvestorPosition->InstrumentID);
		        gInvestorPosition[pos_num].PosiDirection = pInvestorPosition->PosiDirection;
		        gInvestorPosition[pos_num].Position = pInvestorPosition->Position;
		        gInvestorPosition[pos_num].PositionProfit = pInvestorPosition->PositionProfit;
		        gInvestorPosition[pos_num].PreSettlementPrice = pInvestorPosition->PreSettlementPrice;
			    gInvestorPosition[pos_num].SettlementPrice = pInvestorPosition->SettlementPrice;
				gInvestorPosition[pos_num].PostCostPrice = pInvestorPosition->PositionCost / pInvestorPosition->Position /10;
				gInvestorPosition[pos_num].LastPrice = pInvestorPosition->SettlementPrice;
				gInvestorPosition[pos_num].query_status = QUERY_FINISH;

				Position = &gInvestorPosition[pos_num];
//				LeaveCriticalSection(&g_csInvestorPosition);	
				if(  bExist == false ){
				     gPosition_num ++;
				     LeaveCriticalSection(&g_csInvestorPosition);
				}
				else{
				     LeaveCriticalSection(&g_csInvestorPosition);
					::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_REFRESH_POSITION, 0,  (LPARAM)Position);
				}

				
				  
				
//		        cerr << "--->>> 持仓合约 = " << gInvestorPosition[pos_num].InstrumentID << endl;
//		        if ( gInvestorPosition[gPosition_num].PosiDirection == THOST_FTDC_PD_Short);
//	               cerr << "--->>> 持仓方向 = 空 " <<  endl;
//		        else if ( gInvestorPosition[gPosition_num].PosiDirection == THOST_FTDC_PD_Long);
//			       cerr << "--->>> 持仓方向 = 多 " <<  endl;
//		        cerr << "--->>> 持仓数量 = " << gInvestorPosition[pos_num].Position << endl;

		  }
		}

/*		
		if( gQueryPos_cnt < g_numInstrumentID ) {
//			Sleep(100);
			ReqQryInvestorPosition(gInstrumentIDs[gQueryPos_cnt]);
			gQueryPos_cnt ++ ;
		}
		else{
			for( i=0; i<gPosition_num; i++){
		
//			cerr << "--->>> 持仓合约 = " << gInvestorPosition[i].InstrumentID << endl;
			if ( gInvestorPosition[i].PosiDirection == THOST_FTDC_PD_Short);
//				cerr << "--->>> 持仓方向 = 空 " <<  endl;
			else if ( gInvestorPosition[i].PosiDirection == THOST_FTDC_PD_Long);
//				cerr << "--->>> 持仓方向 = 多 " <<  endl;
//			cerr << "--->>> 持仓数量 = " << gInvestorPosition[i].Position << endl;
		
			}
//			cerr << "--->>> 持仓合约数量 = " << gPosition_num << endl;

		 ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_QUERY_POSITION, 0, 0);
		}
*/

	if (bIsLast){
		::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_QUERY_POSITION, 0, 0);
//		return;
/*
		Sleep(2500);
		CThostFtdcQryOrderField req;

		memset(&req, 0, sizeof(req));
		strcpy_s(req.BrokerID, g_txBROKER_ID);
		strcpy_s(req.InvestorID, g_txINVESTOR_ID);
		strcpy_s(req.InstrumentID, "IO");
		int iResult =  g_pTXUserApi->ReqQryOrder(&req,++g_iRequestID);
*/
	    }
	}

	
}

void COptionTraderSpi::OnRspQryOrder(CThostFtdcOrderField *pOrder, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
	int i;
	POSITION pos;
	COrderReq *pOrderReq;

	if (!IsErrorRspInfo(pRspInfo))
	{
		if(   pOrder!= NULL ){

			   EnterCriticalSection(&g_csOrderReq);	 
	           pos = g_OrderReq.GetHeadPosition();
	           while (pos != NULL){
		            pOrderReq= g_OrderReq.GetAt(pos);
					if(strcmp(pOrderReq->InstrumentID, pOrder->InstrumentID) == 0 
						&& strcmp(pOrderReq->OrderRef,pOrder->OrderRef) == 0 
						&& pOrderReq->FrontID == pOrder->FrontID  && pOrderReq->SessionID == pOrder->SessionID ){
							strcpy_s(pOrderReq->ExchangeID,pOrder->ExchangeID);
							strcpy_s(pOrderReq->OrderSysID,pOrder->OrderSysID);
							if(pOrderReq->OrderStatus == PairOrderCancelClose && pOrder->OrderStatus == THOST_FTDC_OST_AllTraded){
							   pOrderReq->OrderStatus = PairOrderCloseTraded;
			                   pOrderReq->TradedVolume = pOrderReq->TradedVolume + pOrder->VolumeTraded;
							}
							else if (pOrderReq->OrderStatus == PairOrderCancelClose && 
								(pOrder->OrderStatus == THOST_FTDC_OST_NoTradeQueueing || THOST_FTDC_OST_PartTradedQueueing )){
								pOrderReq->OrderStatus = PairOrderCloseSubmitted;
							}
							else if(pOrderReq->OrderStatus == PairOrderCancelSubmitted && pOrder->OrderStatus == THOST_FTDC_OST_AllTraded){
							   pOrderReq->OrderStatus = PairOrderCloseTraded;
			                   pOrderReq->TradedVolume = pOrderReq->TradedVolume + pOrder->VolumeTraded;
							}
							else if(pOrderReq->OrderStatus == BatchOrderCancelOpen && pOrder->OrderStatus == THOST_FTDC_OST_AllTraded){
							   pOrderReq->OrderStatus = BatchOrderTraded;
			                   pOrderReq->TradedVolume = pOrderReq->TradedVolume + pOrder->VolumeTraded;
							}
							else if (pOrderReq->OrderStatus == BatchOrderCancelOpen && 
								(pOrder->OrderStatus == THOST_FTDC_OST_NoTradeQueueing || THOST_FTDC_OST_PartTradedQueueing )){
								pOrderReq->OrderStatus = BatchOrderSubmitted;
							}
							else if(pOrderReq->OrderStatus == BatchOrderCancelClose && pOrder->OrderStatus == THOST_FTDC_OST_AllTraded){
							   pOrderReq->OrderStatus = BatchOrderCloseTraded;
			                   pOrderReq->TradedVolume = pOrderReq->TradedVolume + pOrder->VolumeTraded;
							}
							else if (pOrderReq->OrderStatus == BatchOrderCancelClose && 
								(pOrder->OrderStatus == THOST_FTDC_OST_NoTradeQueueing || THOST_FTDC_OST_PartTradedQueueing )){
								pOrderReq->OrderStatus = BatchOrderCloseSubmitted;
							}
							else if(pOrderReq->OrderStatus == BatchOrderCancelSubmitted && pOrder->OrderStatus == THOST_FTDC_OST_AllTraded){
							   pOrderReq->OrderStatus = BatchOrderCloseTraded;
			                   pOrderReq->TradedVolume = pOrderReq->TradedVolume + pOrder->VolumeTraded;
							}
							break;
					}
					g_OrderReq.GetNext(pos);
		      }
			   LeaveCriticalSection(&g_csOrderReq);

			    EnterCriticalSection(&g_csInvestorOrder);
				for( i=0; i<gOrder_num; i++)
					if(strcmp(gInvestorOrder[i].OrderSysID,pOrder->OrderSysID) == 0 ){
						LeaveCriticalSection(&g_csInvestorOrder);
						if (bIsLast)
							::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_QUERY_ORDER, 0, 0);
						return;
					}

				strcpy_s(gInvestorOrder[gOrder_num].OrderSysID,pOrder->OrderSysID);
				strcpy_s(gInvestorOrder[gOrder_num].InstrumentID,pOrder->InstrumentID);
		        gInvestorOrder[gOrder_num].Direction = pOrder->Direction;
		        gInvestorOrder[gOrder_num].LimitPrice = pOrder->LimitPrice;
//				gInvestorOrder[gOrder_num].CombOffsetFlag = pOrder->CombOffsetFlag;
				strcpy_s(gInvestorOrder[gOrder_num].CombOffsetFlag,pOrder->CombOffsetFlag);
		        gInvestorOrder[gOrder_num].VolumeTotalOriginal = pOrder->VolumeTotalOriginal;
				gInvestorOrder[gOrder_num].VolumeTraded = pOrder->VolumeTraded;
				gInvestorOrder[gOrder_num].OrderSubmitStatus =  pOrder->OrderSubmitStatus;
				gInvestorOrder[gOrder_num].OrderStatus =  pOrder->OrderStatus;
				gInvestorOrder[gOrder_num].bOperation = false;

				strcpy_s(gInvestorOrder[gOrder_num].ActiveTime,pOrder->InsertTime);
				strcpy_s(gInvestorOrder[gOrder_num].StatusMsg,pOrder->StatusMsg);
				strcpy_s(gInvestorOrder[gOrder_num].ExchangeID,pOrder->ExchangeID);
				gOrder_num ++;
				LeaveCriticalSection(&g_csInvestorOrder);
		}
		
	}

	if (bIsLast){
	    ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_QUERY_ORDER, 0, 0);
	}
}




bool COptionTraderSpi::IsErrorRspInfo(CThostFtdcRspInfoField *pRspInfo)
{
	// 如果ErrorID != 0, 说明收到了错误的响应
   char filename[30]= "errorinfo.log";
   FILE *stream;
   char LocalTime[6];
	    
	bool bResult = ((pRspInfo) && (pRspInfo->ErrorID != 0));
	if (bResult){
//		cerr << "--->>> ErrorID=" << pRspInfo->ErrorID << ", ErrorMsg=" << pRspInfo->ErrorMsg << endl;
		struct tm timeinfo;
	    time_t curtime = time(0);
	    localtime_s(&timeinfo,&curtime);
        sprintf_s(LocalTime,"%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
		LocalTime[5]=0;
		fopen_s( &stream,filename, "a+" );
		fprintf(stream,"%s ErrorID=%d, ErrorMsg=%s \r\n",LocalTime, pRspInfo->ErrorID, pRspInfo->ErrorMsg);
		fclose(stream);

	}
	return bResult;
}

void COptionTraderSpi::ReqOrderInsert()
{
	CThostFtdcInputOrderField req;
	TThostFtdcOrderRefType	sORDER_REF;	//报单引用

	memset(&req, 0, sizeof(req));
	///经纪公司代码
	strcpy_s(req.BrokerID,  g_txBROKER_ID);
	///投资者代码
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);
	///合约代码
	strcpy_s(req.InstrumentID, g_txINSTRUMENT_ID);
	///报单引用

	EnterCriticalSection(&g_csOrderRef);
	sprintf_s(sORDER_REF, "%d", gNextOrderRef++);
	LeaveCriticalSection(&g_csOrderRef);

	strcpy_s(req.OrderRef, ORDER_REF);
	///用户代码
//	TThostFtdcUserIDType	UserID;
	///报单价格条件: 限价
	req.OrderPriceType = THOST_FTDC_OPT_LimitPrice;
	///买卖方向: 
	req.Direction = THOST_FTDC_D_Buy;
	///组合开平标志: 开仓
	req.CombOffsetFlag[0] = THOST_FTDC_OF_Open;
	///组合投机套保标志
	req.CombHedgeFlag[0] = THOST_FTDC_HF_Speculation;
	///价格
	req.LimitPrice = 15;
	///数量: 1
	req.VolumeTotalOriginal = 1;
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


	EnterCriticalSection(&g_csRequestID);
	int iResult =  g_pTXUserApi->ReqOrderInsert(&req, ++g_iRequestID);
	LeaveCriticalSection(&g_csRequestID);

//	cerr << "--->>> 报单录入请求: " << iResult << ((iResult == 0) ? ", 成功" : ", 失败") << endl;
}

void COptionTraderSpi::OnRspOrderInsert(CThostFtdcInputOrderField *pInputOrder, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
///	cerr << "--->>> " << "OnRspOrderInsert" << endl;
	IsErrorRspInfo(pRspInfo);
}

///报单通知
void COptionTraderSpi::OnRtnOrder(CThostFtdcOrderField *pOrder)
{
	/*
	cerr << "--->>> " << "OnRtnOrder"  << endl;
	if (IsMyOrder(pOrder))
	{
		if (IsTradingOrder(pOrder))
			ReqOrderAction(pOrder);
		else if (pOrder->OrderStatus == THOST_FTDC_OST_Canceled)
			cout << "--->>> 撤单成功" << endl;
	}
	*/
	int num;
	char OrderStatus, OrderSubmitStatus;
	POSITION pos;
	COrderReq *pOrderReq;

	EnterCriticalSection(&g_csOrderReq);
	switch( pOrder->OrderSubmitStatus ){
		case THOST_FTDC_OSS_InsertSubmitted:		///已经提交
			 OrderSubmitStatus = '0' ;	
			 break;

		case THOST_FTDC_OSS_CancelSubmitted:		///撤单已经提交
			 OrderSubmitStatus = '1' ;	 
			 break;

		case THOST_FTDC_OSS_ModifySubmitted:		///修改已经提交
			 OrderSubmitStatus = '2' ;	 
			 break;

		case THOST_FTDC_OSS_Accepted:				///已经接受
			 OrderSubmitStatus = '3' ;	 
			 break;

		case THOST_FTDC_OSS_InsertRejected:			///报单已经被拒绝
			 OrderSubmitStatus = '4' ;	 
			 break;

		case THOST_FTDC_OSS_CancelRejected:			///撤单已经被拒绝
			 OrderSubmitStatus = '5' ;	 
			 break;
	}

	switch( pOrder->OrderStatus ){
		case THOST_FTDC_OST_AllTraded:				 ///全部成交
			 OrderStatus = '0' ;	
			 break;

		case THOST_FTDC_OST_PartTradedQueueing:		///部分成交还在队列中
			 OrderStatus = '1' ;	 
			 break;

		case THOST_FTDC_OST_NoTradeQueueing:		///未成交还在队列中
			 OrderStatus = '3' ;	 
			 break;

		case THOST_FTDC_OST_Canceled:				///撤单
			 OrderStatus = '5' ;	 
			 break;

		case THOST_FTDC_OST_Unknown:				///未知
			 OrderStatus = 'a' ;	 
			 break;

		case THOST_FTDC_OST_Touched:				///已触发
			 OrderStatus = 'c' ;	 
			 break;
	}
		
	 
	if( pOrder->OrderStatus == THOST_FTDC_OSS_Accepted ){
	   pos = g_OrderReq.GetHeadPosition();
	   while (pos != NULL){
		 pOrderReq= g_OrderReq.GetAt(pos);
		 if( strcmp( pOrderReq->InstrumentID,pOrder->InstrumentID ) == 0
			 && strcmp( pOrderReq->OrderRef,pOrder->OrderRef) == 0 
			 && pOrderReq->FrontID == pOrder->FrontID
			 && pOrderReq->SessionID == pOrder->SessionID
			 && ( pOrderReq->OrderStatus == BatchOrderSubmitted || pOrderReq->OrderStatus == PairOrderSubmitted 
			    || pOrderReq->OrderStatus == PairOrderCloseSubmitted || pOrderReq->OrderStatus == BatchOrderCloseSubmitted)  ){
			 strcpy_s(pOrderReq->ExchangeID,pOrder->ExchangeID);
			 strcpy_s(pOrderReq->OrderSysID,pOrder->OrderSysID);
		 }
		 g_OrderReq.GetNext(pos);
	   }

	}
	else if( pOrder->OrderStatus == THOST_FTDC_OST_AllTraded ){
	   pos = g_OrderReq.GetHeadPosition();
	   while (pos != NULL){
		 pOrderReq= g_OrderReq.GetAt(pos);
		 if( strcmp( pOrderReq->InstrumentID,pOrder->InstrumentID ) == 0
			 && pOrderReq->OrderStatus == BatchOrderSubmitted  
			 && strcmp( pOrderReq->OrderRef,pOrder->OrderRef) == 0 
			 && pOrderReq->FrontID == pOrder->FrontID
			 && pOrderReq->SessionID == pOrder->SessionID ){
			 pOrderReq->OrderStatus = BatchOrderTraded;
			 pOrderReq->TradedVolume = pOrderReq->TradedVolume + pOrder->VolumeTraded;
		 }
		 else if( strcmp( pOrderReq->InstrumentID,pOrder->InstrumentID ) == 0
			 && pOrderReq->OrderStatus == PairOrderSubmitted  
			 && strcmp( pOrderReq->OrderRef,pOrder->OrderRef) == 0 
			 && pOrderReq->FrontID == pOrder->FrontID
			 && pOrderReq->SessionID == pOrder->SessionID ){
			 pOrderReq->OrderStatus = PairOrderTraded;
			 pOrderReq->TradedVolume = pOrderReq->TradedVolume + pOrder->VolumeTraded;
		 }
		 else if( strcmp( pOrderReq->InstrumentID,pOrder->InstrumentID ) == 0
			 && pOrderReq->OrderStatus == PairOrderCloseSubmitted 
			 && strcmp( pOrderReq->OrderRef,pOrder->OrderRef) == 0 
			 && pOrderReq->FrontID == pOrder->FrontID
			 && pOrderReq->SessionID == pOrder->SessionID ){
			 pOrderReq->OrderStatus = PairOrderCloseTraded;
			 pOrderReq->TradedVolume = pOrderReq->TradedVolume + pOrder->VolumeTraded;
		 }
		 else if( strcmp( pOrderReq->InstrumentID,pOrder->InstrumentID ) == 0
			 && pOrderReq->OrderStatus == BatchOrderCloseSubmitted 
			 && strcmp( pOrderReq->OrderRef,pOrder->OrderRef) == 0 
			 && pOrderReq->FrontID == pOrder->FrontID
			 && pOrderReq->SessionID == pOrder->SessionID ){
			 pOrderReq->OrderStatus = BatchOrderCloseTraded;
			 pOrderReq->TradedVolume = pOrderReq->TradedVolume + pOrder->VolumeTraded;
		 }

		 g_OrderReq.GetNext(pos);
	   }
	}
    else if( pOrder->OrderStatus == THOST_FTDC_OST_Canceled ){
	   pos = g_OrderReq.GetHeadPosition();
	   while (pos != NULL){
		 pOrderReq= g_OrderReq.GetAt(pos);
		 if( strcmp( pOrderReq->InstrumentID,pOrder->InstrumentID ) == 0
			 && pOrderReq->OrderStatus == BatchOrderCancelOpen 
			 && strcmp( pOrderReq->OrderRef,pOrder->OrderRef) == 0 
			 && pOrderReq->FrontID == pOrder->FrontID
			 && pOrderReq->SessionID == pOrder->SessionID ){
				 pOrderReq->OrderStatus = BatchOrderReady;
		 }
		 else if( strcmp( pOrderReq->InstrumentID,pOrder->InstrumentID ) == 0
			 && pOrderReq->OrderStatus == PairOrderCancelClose 
			 && strcmp( pOrderReq->OrderRef,pOrder->OrderRef) == 0 
			 && pOrderReq->FrontID == pOrder->FrontID
			 && pOrderReq->SessionID == pOrder->SessionID ){
				 pOrderReq->OrderStatus = PairOrderCloseReady;
		 }
		 else if( strcmp( pOrderReq->InstrumentID,pOrder->InstrumentID ) == 0
			 && pOrderReq->OrderStatus == PairOrderCancelSubmitted 
			 && strcmp( pOrderReq->OrderRef,pOrder->OrderRef) == 0 
			 && pOrderReq->FrontID == pOrder->FrontID
			 && pOrderReq->SessionID == pOrder->SessionID ){
				 pOrderReq->OrderStatus = PairOrderCanceled;
		 }
		 else if( strcmp( pOrderReq->InstrumentID,pOrder->InstrumentID ) == 0
			 && pOrderReq->OrderStatus == BatchOrderCancelClose 
			 && strcmp( pOrderReq->OrderRef,pOrder->OrderRef) == 0 
			 && pOrderReq->FrontID == pOrder->FrontID
			 && pOrderReq->SessionID == pOrder->SessionID ){
				 pOrderReq->OrderStatus = BatchOrderCloseReady;
		 }
		 else if( strcmp( pOrderReq->InstrumentID,pOrder->InstrumentID ) == 0
			 && pOrderReq->OrderStatus == BatchOrderCancelSubmitted 
			 && strcmp( pOrderReq->OrderRef,pOrder->OrderRef) == 0 
			 && pOrderReq->FrontID == pOrder->FrontID
			 && pOrderReq->SessionID == pOrder->SessionID ){
				 pOrderReq->OrderStatus = BatchOrderCanceled;
		 }
//		 if(pOrderReq->OrderStatus == PairOrderCancelClose)
//			 pOrderReq->OrderStatus = pOrderReq->OrderStatus;

		 g_OrderReq.GetNext(pos);
	   }
	}
    LeaveCriticalSection(&g_csOrderReq);	

	EnterCriticalSection(&g_csInvestorOrder);
	for( num=0; num<gOrder_num; num++){
		if(strcmp(gInvestorOrder[num].OrderSysID,pOrder->OrderSysID) == 0 &&
			 strcmp( gInvestorOrder[num].InstrumentID,pOrder->InstrumentID ) == 0 &&
			( pOrder->OrderStatus == THOST_FTDC_OST_Canceled ||
			  pOrder->OrderStatus == THOST_FTDC_OST_AllTraded ||
			  pOrder->OrderStatus == THOST_FTDC_OST_PartTradedQueueing )){
			gInvestorOrder[num].VolumeTraded = pOrder->VolumeTraded;
			gInvestorOrder[num].OrderSubmitStatus =  pOrder->OrderSubmitStatus;
			gInvestorOrder[num].OrderStatus =  pOrder->OrderStatus;
			strcpy_s(gInvestorOrder[num].StatusMsg,pOrder->StatusMsg);
			gInvestorOrder[num].status = UPDATE_ORDER;
			break;
		}
	}
	LeaveCriticalSection(&g_csInvestorOrder);
}

///成交通知
void COptionTraderSpi::OnRtnTrade(CThostFtdcTradeField *pTrade)
{
	///合约代码
	TThostFtdcInstrumentIDType InstrumentID;
	///报单编号
	TThostFtdcOrderSysIDType OrderSysID;
	///成交编号
	TThostFtdcTradeIDType TradeID;
	///价格
	TThostFtdcPriceType Price;
	///数量
	TThostFtdcVolumeType Volume;
	///成交时期
	TThostFtdcDateType TradeDate;
	///成交时间
	TThostFtdcTimeType TradeTime;
	///成交类型
	TThostFtdcTradeTypeType TradeType;
	///买卖方向
	TThostFtdcDirectionType Direction;
    ///持仓多空方向
    TThostFtdcPosiDirectionType	PosiDirection;

	struct CPosition_s *Position = NULL;
	int  pos_num;

	strcpy_s(InstrumentID, pTrade->InstrumentID);
	strcpy_s(OrderSysID,  pTrade->OrderSysID);
	strcpy_s(TradeID, pTrade->TradeID);
	Price = pTrade->Price;
	Volume =  pTrade->Volume;
	strcpy_s(TradeDate, pTrade->TradeDate);
	strcpy_s(TradeTime, pTrade->TradeTime);
	TradeType = pTrade->TradeType;
	
	if ( pTrade->Direction == THOST_FTDC_D_Buy )
	     	PosiDirection = THOST_FTDC_PD_Long;
	else
	     	PosiDirection = THOST_FTDC_PD_Short;


    EnterCriticalSection(&g_csInvestorPosition);

	if( pTrade->OffsetFlag == THOST_FTDC_OF_Close  || pTrade->OffsetFlag == THOST_FTDC_OF_CloseToday){
	  	for( pos_num=0; pos_num<gPosition_num; pos_num++)
			if(strcmp(gInvestorPosition[pos_num].InstrumentID,pTrade->InstrumentID) == 0 &&
				gInvestorPosition[pos_num].PosiDirection != PosiDirection){
				gInvestorPosition[pos_num].Position = gInvestorPosition[pos_num].Position - pTrade->Volume;
				Position = &gInvestorPosition[pos_num];
				break;
			}
	}
	else if ( pTrade->OffsetFlag == THOST_FTDC_OF_Open ){
		for( pos_num=0; pos_num<gPosition_num; pos_num++)
			if(strcmp(gInvestorPosition[pos_num].InstrumentID,pTrade->InstrumentID) == 0 &&
				gInvestorPosition[pos_num].PosiDirection == PosiDirection){

				gInvestorPosition[pos_num].LastPrice = pTrade->Price;
				gInvestorPosition[pos_num].PostCostPrice = 
					( gInvestorPosition[pos_num].PostCostPrice * gInvestorPosition[pos_num].Position + 
					   pTrade->Price * pTrade->Volume ) / ( gInvestorPosition[pos_num].Position + pTrade->Volume );
				gInvestorPosition[pos_num].Position = gInvestorPosition[pos_num].Position + pTrade->Volume;

				if(gInvestorPosition[pos_num].PosiDirection == THOST_FTDC_PD_Long )
			        gInvestorPosition[pos_num].PositionProfit = 
			            ( gInvestorPosition[pos_num].LastPrice - gInvestorPosition[pos_num].PostCostPrice ) 
						   * gInvestorPosition[pos_num].Position ;
	            else if (gInvestorPosition[pos_num].PosiDirection == THOST_FTDC_PD_Short )
				    gInvestorPosition[pos_num].PositionProfit = 
				         ( gInvestorPosition[pos_num].PostCostPrice - gInvestorPosition[pos_num].LastPrice ) 
						   * gInvestorPosition[pos_num].Position ;

				Position = &gInvestorPosition[pos_num];
				LeaveCriticalSection(&g_csInvestorPosition);
		        ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_REFRESH_POSITION, 0,  (LPARAM)Position);
				return;
			}

		strcpy_s(gInvestorPosition[pos_num].InstrumentID,pTrade->InstrumentID);
		if(  pTrade->Direction == THOST_FTDC_D_Buy)
		     gInvestorPosition[pos_num].PosiDirection = THOST_FTDC_PD_Long;
		else
			gInvestorPosition[pos_num].PosiDirection = THOST_FTDC_PD_Short;
		gInvestorPosition[pos_num].Position = pTrade->Volume;
		gInvestorPosition[pos_num].SettlementPrice =  pTrade->Price;

		gInvestorPosition[pos_num].PositionProfit = 0;
		gInvestorPosition[pos_num].PostCostPrice = pTrade->Price;
		gInvestorPosition[pos_num].LastPrice = pTrade->Price;

		gInvestorPosition[pos_num].query_status = NEW_POSITION;

		Position = &gInvestorPosition[pos_num];
		if( pos_num >= gPosition_num ) 
			gPosition_num ++;

	}

	LeaveCriticalSection(&g_csInvestorPosition);
    if( pTrade->OffsetFlag == THOST_FTDC_OF_Close  || pTrade->OffsetFlag == THOST_FTDC_OF_CloseToday || 
		 pTrade->OffsetFlag == THOST_FTDC_OF_Open )
	       ::SendMessage(AfxGetApp()->m_pMainWnd->GetSafeHwnd(), UM_REFRESH_POSITION, 0,  (LPARAM)Position);

}

void COptionTraderSpi::OnRspOrderAction(CThostFtdcInputOrderActionField *pInputOrderAction, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
//	cerr << "--->>> " << "OnRspOrderAction" << endl;
	IsErrorRspInfo(pRspInfo);

	POSITION pos;
	COrderReq *pOrderReq;

	EnterCriticalSection(&g_csOrderReq);

    pos = g_OrderReq.GetHeadPosition();
	while (pos != NULL){
		 pOrderReq= g_OrderReq.GetAt(pos);
		 if( strcmp( pOrderReq->InstrumentID,pInputOrderAction->InstrumentID ) == 0
			 && strcmp( pOrderReq->ExchangeID,pInputOrderAction->ExchangeID) == 0 
			 && strcmp( pOrderReq->OrderSysID,pInputOrderAction->OrderSysID) == 0 
			 && pInputOrderAction->ActionFlag == THOST_FTDC_AF_Delete){
			 pOrderReq->OrderStatus = pOrderReq->OrderStatus;
///?			 pOrderReq->OrderStatus = PairOrderCloseReady;
		     break;
		 }
		 g_OrderReq.GetNext(pos);
	 }

	 LeaveCriticalSection(&g_csOrderReq);	

}


void COptionTraderSpi::OnRspError(CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
//	cerr << "--->>> " << "OnRspError" << endl;
	IsErrorRspInfo(pRspInfo);
}

void COptionTraderSpi::OnHeartBeatWarning(int nTimeLapse)
{
//	cerr << "--->>> " << "OnHeartBeatWarning" << endl;
//	cerr << "--->>> nTimerLapse = " << nTimeLapse << endl;
}

void COptionTraderSpi::OnErrRtnOrderAction (CThostFtdcOrderActionField *pOrderAction,CThostFtdcRspInfoField *pRspInfo)
{
		IsErrorRspInfo(pRspInfo);
}