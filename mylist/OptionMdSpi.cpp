#include "stdafx.h"
#include "OptionMdSpi.h"
#include "OptionTraderSpi.h"
#include "Resource.h"
#include "UserMsgs.h"
#include ".\ThostTraderApi\ThostFtdcTraderApi.h"
#include <time.h>

/*
COptionMdSpi::COptionMdSpi(void)
{
}


COptionMdSpi::~COptionMdSpi(void)
{
}
*/


// USER_API参数
extern CThostFtdcMdApi* g_pMDUserApi;
extern CThostFtdcTraderApi* g_pTXUserApi;

// 配置参数
extern char g_mdFRONT_ADDR[];		
extern TThostFtdcBrokerIDType	g_mdBROKER_ID;
extern TThostFtdcInvestorIDType g_mdINVESTOR_ID;
extern TThostFtdcPasswordType	g_mdPASSWORD;

extern int g_mdRequestID;

extern char* gInstrumentIDs[];	
extern int g_numInstrumentID ;		

// 配置参数

extern char g_txFRONT_ADDR[];		// 前置地址
extern char g_txBROKER_ID[];		// 经纪公司代码
extern char g_txINVESTOR_ID[];		// 投资者代码
extern char g_txPASSWORD[];			// 用户密码
extern char g_txINSTRUMENT_ID[];	// 合约代码
extern TThostFtdcPriceType	LIMIT_PRICE;	// 价格
extern TThostFtdcDirectionType	DIRECTION;	// 买卖方向

extern int g_iRequestID ;
extern int gNextOrderRef ;
extern HANDLE g_hEvent;


extern CPosition gInvestorPosition;
extern int gPosition_num ;
//extern int gQueryPos_cnt;

extern CurrentMarketData gCurrentMarketData;
extern int gMarketData_num;

extern COrder gInvestorOrder;
extern int gOrder_num ;
//extern int gQueryOrder_cnt;

extern CTypedPtrList<CPtrList, Ctickdata*> g_tickdata;

extern CRITICAL_SECTION g_csTickData;
extern CRITICAL_SECTION g_csInstrumentIDs[];
extern CRITICAL_SECTION g_csOrderRef;
extern CRITICAL_SECTION g_csMarketData_num;

void COptionMdSpi::OnRspError(CThostFtdcRspInfoField *pRspInfo,
		int nRequestID, bool bIsLast)
{

	IsErrorRspInfo(pRspInfo);
}

void COptionMdSpi::OnFrontDisconnected(int nReason)
{
	int ret;
	ret = 1;
}
		
void COptionMdSpi::OnHeartBeatWarning(int nTimeLapse)
{
	int ret;
	ret = 1;
}

void COptionMdSpi::OnFrontConnected()
{

	///用户登录请求
	ReqUserLogin();
}

void COptionMdSpi::ReqUserLogin()
{
	CThostFtdcReqUserLoginField req;
	memset(&req, 0, sizeof(req));
	strcpy_s(req.BrokerID, g_mdBROKER_ID);
	strcpy_s(req.UserID, g_mdINVESTOR_ID);
	strcpy_s(req.Password, g_mdPASSWORD);
	int iResult = g_pMDUserApi->ReqUserLogin(&req, ++g_mdRequestID);
//	cerr << "--->>> 发送用户登录请求: " << ((iResult == 0) ? "成功" : "失败") << endl;
}

void COptionMdSpi::OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin,
		CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
//	cerr << "--->>> " << "OnRspUserLogin" << endl;
	if (bIsLast && !IsErrorRspInfo(pRspInfo))
	{
		///获取当前交易日
//		cerr << "--->>> 获取当前交易日 = " << pmdUserApi->GetTradingDay() << endl;
		// 请求订阅行情
		SubscribeMarketData();	
		// 请求订阅询价,只能订阅郑商所的询价，其他交易所通过traderapi相应接口返回
		SubscribeForQuoteRsp();	
	}
}


void COptionMdSpi::SubscribeMarketData()
{
	int iResult = g_pMDUserApi->SubscribeMarketData(gInstrumentIDs, g_numInstrumentID);
//	cerr << "--->>> 发送行情订阅请求: " << ((iResult == 0) ? "成功" : "失败") << endl;
}

void COptionMdSpi::SubscribeForQuoteRsp()
{
	int iResult = g_pMDUserApi->SubscribeForQuoteRsp(gInstrumentIDs, g_numInstrumentID);
//	cerr << "--->>> 发送询价订阅请求: " << ((iResult == 0) ? "成功" : "失败") << endl;
}

void COptionMdSpi::OnRspSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
//	cerr << "OnRspSubMarketData" << endl;
}

void COptionMdSpi::OnRspSubForQuoteRsp(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
//	cerr << "OnRspSubForQuoteRsp" << endl;
}

void COptionMdSpi::OnRspUnSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
//	cerr << "OnRspUnSubMarketData" << endl;
}

void COptionMdSpi::OnRspUnSubForQuoteRsp(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast)
{
//	cerr << "OnRspUnSubForQuoteRsp" << endl;
}

void COptionMdSpi::OnRtnForQuoteRsp(CThostFtdcForQuoteRspField *pForQuoteRsp)
{
//	cerr << "OnRtnForQuoteRsp" << endl;
}


void COptionMdSpi::OnRtnDepthMarketData(CThostFtdcDepthMarketDataField *pDepthMarketData)
{
///	cerr << "OnRtnDepthMarketData" << endl;
///	if( strcmp(pDepthMarketData->InstrumentID,"IF1408") == 0 ){
///	cerr << "--->>> 合约 = " << pDepthMarketData->InstrumentID << endl;
///	cerr << "--->>> 价格 = " << pDepthMarketData->LastPrice << endl;
///	cerr << "--->>> 结算价格 = " << pDepthMarketData->PreSettlementPrice << endl;
///	Sleep(1000);
///	}
	TThostFtdcVolumeType MaxOrderNumber=0;
	TThostFtdcPriceType deviation;
	TThostFtdcInstrumentIDType	gsInstrumentID;
	 Ctickdata *ptickdata;
	 int i;
	 bool bExist = false;
	 int gsMarketDataNum;


	 EnterCriticalSection(&g_csTickData);	 
	 ptickdata = new Ctickdata ;
     strcpy_s(ptickdata->InstrumentID , pDepthMarketData->InstrumentID);
     ptickdata->LastPrice = pDepthMarketData->LastPrice;
	 ptickdata->Volume = pDepthMarketData->Volume;
	 ptickdata->Turnover =  pDepthMarketData->Turnover;
	 ptickdata->AskPrice1 = pDepthMarketData->AskPrice1;
	 ptickdata->AskVolume1 = pDepthMarketData->AskVolume1;
	 ptickdata->BidPrice1 = pDepthMarketData->BidPrice1;
	 ptickdata->BidVolume1 = pDepthMarketData->BidVolume1;
	 strcpy_s(ptickdata->UpdateTime,pDepthMarketData->UpdateTime);
	 ptickdata->ElapsedTime = time(NULL);
     g_tickdata.AddTail(ptickdata);
	 LeaveCriticalSection(&g_csTickData);
	 

	 EnterCriticalSection(&g_csMarketData_num);
	 gsMarketDataNum = gMarketData_num;
     LeaveCriticalSection(&g_csMarketData_num);

	 for( i =0; i<gsMarketDataNum; i++){

		EnterCriticalSection(&g_csInstrumentIDs[i]);
		memset(gsInstrumentID,0x0,sizeof(gsInstrumentID));
		strcpy_s(gsInstrumentID, gCurrentMarketData[i].InstrumentID);
		LeaveCriticalSection(&g_csInstrumentIDs[i]);

		if(strcmp(gsInstrumentID,pDepthMarketData->InstrumentID) == 0){
			bExist = true;
			break;
		}
	 }


	 EnterCriticalSection(&g_csInstrumentIDs[i]);
	 if( bExist == false) {
	    strncpy_s(gCurrentMarketData[i].InstrumentGroup,pDepthMarketData->InstrumentID,2);
	    strcpy_s(gCurrentMarketData[i].InstrumentID,pDepthMarketData->InstrumentID);
	    gsMarketDataNum = i + 1;
	 }

	 strcpy_s(gCurrentMarketData[i].UpdateTime,pDepthMarketData->UpdateTime);
	 gCurrentMarketData[i].LastPrice = pDepthMarketData->LastPrice;
	 gCurrentMarketData[i].PreSettlementPrice =  pDepthMarketData->PreSettlementPrice;
	 
	 if(pDepthMarketData->AskVolume1 == 0  ) 
		 gCurrentMarketData[i].AskPrice1 = 0;
	 else 
	     gCurrentMarketData[i].AskPrice1 = pDepthMarketData->AskPrice1;
	 gCurrentMarketData[i].AskVolume1 = pDepthMarketData->AskVolume1;
	 if( pDepthMarketData->BidVolume1 == 0)
		gCurrentMarketData[i].BidPrice1 = 0;
	 else
	    gCurrentMarketData[i].BidPrice1 = pDepthMarketData->BidPrice1;
	 gCurrentMarketData[i].BidVolume1 = pDepthMarketData->BidVolume1;

	 gCurrentMarketData[i].UpDown = gCurrentMarketData[i].LastPrice -  gCurrentMarketData[i].PreSettlementPrice;
	 gCurrentMarketData[i].ElapsedTime = time(NULL);

	 LeaveCriticalSection(&g_csInstrumentIDs[i]);

	 EnterCriticalSection(&g_csMarketData_num);
	 gMarketData_num = gsMarketDataNum ;
     LeaveCriticalSection(&g_csMarketData_num);

//	 gCurrentMarketData[i].bOperation = false;

	deviation =  pDepthMarketData->LastPrice - pDepthMarketData->PreSettlementPrice;
	if( deviation >= 100 )
		 MaxOrderNumber = 20;
	else if ( deviation >= 30 )
		 MaxOrderNumber = 10;

	if ( deviation <= -100 )
		 MaxOrderNumber = 30;
	else if ( deviation <= -50 )
		 MaxOrderNumber = 15;

/*
	if(gNextOrderRef>=5){
		SetEvent(g_hEvent);
		return;
	}
*/	
	if( deviation >= 1000 && pDepthMarketData->PreSettlementPrice != 0
		&& pDepthMarketData->LastPrice != 0){    //卖策略01 
//	if( deviation <= -50 && pDepthMarketData->PreSettlementPrice != 0){   // 买策略01
	
	int i,j;
	TThostFtdcVolumeType PositionNumber=0,OrderNumber=0;

//	cerr << "--->>> 合约 = " << pDepthMarketData->InstrumentID << endl;
//	cerr << "--->>> 价格 = " << pDepthMarketData->LastPrice << endl;

	for( i=0; i<gPosition_num; i++){
		if( strcmp(gInvestorPosition[i].InstrumentID , pDepthMarketData->InstrumentID) == 0){
			if( gInvestorPosition[i].query_status == QUERY_DOING )
				return;
			if( gInvestorPosition[i].Position < MaxOrderNumber ){
				PositionNumber = gInvestorPosition[i].Position;
				break;
			}
			else {
//				cerr << "--->>> 超过持仓上限= " << MaxOrderNumber << endl;
				return;
			}
		}
	}


	for( j=0; j<gOrder_num; j++){
		if( strcmp( gInvestorOrder[j].InstrumentID , pDepthMarketData->InstrumentID) == 0 ){
			if(  gInvestorOrder[i].query_status == QUERY_DOING )
				return;
			if( (  gInvestorOrder[j].VolumeTotal) < 10 ){
				OrderNumber =  gInvestorOrder[j].VolumeTotal;
				break;
			}
			else {
//				cerr << "--->>> 委托上限= "  << MaxOrderNumber << endl;
				return;
			}
		}
	}

	if( (OrderNumber + PositionNumber) > 10);
//		cerr << "--->>> 超过持仓+委托= "  << MaxOrderNumber  << endl;
	
	TThostFtdcOrderRefType	sORDER_REF;	//报单引用

	EnterCriticalSection(&g_csOrderRef);
	sprintf_s(sORDER_REF, "%d", gNextOrderRef++);
	LeaveCriticalSection(&g_csOrderRef);

	CThostFtdcInputOrderField req;
	memset(&req, 0, sizeof(req));
	///经纪公司代码
	strcpy_s(req.BrokerID, g_txBROKER_ID);
	///投资者代码
	strcpy_s(req.InvestorID, g_txINVESTOR_ID);
	///合约代码
	strcpy_s(req.InstrumentID, pDepthMarketData->InstrumentID);
	///报单引用
	strcpy_s(req.OrderRef, sORDER_REF);
//	strcpy_s(req.OrderRef, "10");
	///用户代码
//	TThostFtdcUserIDType	UserID;
	///报单价格条件: 限价
	req.OrderPriceType = THOST_FTDC_OPT_LimitPrice;
	///买卖方向: 
	if( deviation >= 0 )
		req.Direction = THOST_FTDC_D_Sell;
	else
		req.Direction = THOST_FTDC_D_Buy;

	///组合开平标志: 开仓
	req.CombOffsetFlag[0] = THOST_FTDC_OF_Open;
	///组合投机套保标志
	req.CombHedgeFlag[0] = THOST_FTDC_HF_Speculation;
	///价格

//卖策略01
	if( deviation >= 100){
		req.LimitPrice = pDepthMarketData->LastPrice-10;
		req.VolumeTotalOriginal = 5;
	}
	else if ( deviation >= 30){
		req.LimitPrice = pDepthMarketData->LastPrice;
		req.VolumeTotalOriginal = 1;
	}

//买策略01
	if( deviation <= -100){
		req.LimitPrice = pDepthMarketData->LastPrice+10;
		req.VolumeTotalOriginal = 5;
	}
	else if ( deviation <= -50){
		req.LimitPrice = pDepthMarketData->LastPrice;
		req.VolumeTotalOriginal = 1;
	}

	///数量: 1
//	req.VolumeTotalOriginal = 1;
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

//	cerr << "--->>> 委托合约 = " << req.InstrumentID << endl;
//	cerr << "--->>> 委托价格 = " << req.LimitPrice << endl;

///	gInvestorPosition[i].AlreadyOrderNum = gInvestorPosition[i].AlreadyOrderNum + 1;


///	int iResult =  g_pTXUserApi->ReqOrderInsert(&req, ++g_iRequestID);
//	cerr << "--->>> 报单录入请求: " << iResult << ((iResult == 0) ? ", 成功" : ", 失败") << endl;
	}
    		
}

bool COptionMdSpi::IsErrorRspInfo(CThostFtdcRspInfoField *pRspInfo)
{
	// 如果ErrorID != 0, 说明收到了错误的响应
	bool bResult = ((pRspInfo) && (pRspInfo->ErrorID != 0));
//	if (bResult)
//		cerr << "--->>> ErrorID=" << pRspInfo->ErrorID << ", ErrorMsg=" << pRspInfo->ErrorMsg << endl;
	return bResult;
}