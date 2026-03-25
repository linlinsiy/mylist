#pragma once
#include ".\thosttraderapi\thostftdcmdapi.h"
#include "afxtempl.h"

class COptionMdSpi :
	public CThostFtdcMdSpi
{
public:
//	COptionMdSpi(void);
//	~COptionMdSpi(void);

	///错误应答
	virtual void OnRspError(CThostFtdcRspInfoField *pRspInfo,
		int nRequestID, bool bIsLast);

	///当客户端与交易后台通信连接断开时，该方法被调用。当发生这个情况后，API会自动重新连接，客户端可不做处理。
	///@param nReason 错误原因
	///        0x1001 网络读失败
	///        0x1002 网络写失败
	///        0x2001 接收心跳超时
	///        0x2002 发送心跳失败
	///        0x2003 收到错误报文
	virtual void OnFrontDisconnected(int nReason);
		
	///心跳超时警告。当长时间未收到报文时，该方法被调用。
	///@param nTimeLapse 距离上次接收报文的时间
	virtual void OnHeartBeatWarning(int nTimeLapse);

	///当客户端与交易后台建立起通信连接时（还未登录前），该方法被调用。
	virtual void OnFrontConnected();
	
	///登录请求响应
	virtual void OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin,	CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);


	///订阅行情应答
	virtual void OnRspSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	///订阅询价应答
	virtual void OnRspSubForQuoteRsp(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	///取消订阅行情应答
	virtual void OnRspUnSubMarketData(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	///取消订阅询价应答
	virtual void OnRspUnSubForQuoteRsp(CThostFtdcSpecificInstrumentField *pSpecificInstrument, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);
	
	///深度行情通知
	virtual void OnRtnDepthMarketData(CThostFtdcDepthMarketDataField *pDepthMarketData);
	
	///询价通知
	virtual void OnRtnForQuoteRsp(CThostFtdcForQuoteRspField *pForQuoteRsp);


private:
	void ReqUserLogin();
	void SubscribeMarketData();
	void SubscribeForQuoteRsp();
	// 
	bool IsErrorRspInfo(CThostFtdcRspInfoField *pRspInfo);
};

class Ctickdata
{
public:
    ///合约代码
   TThostFtdcInstrumentIDType	InstrumentID;
   	///价格
	TThostFtdcPriceType	LastPrice;
	///数量
	TThostFtdcVolumeType	Volume;
	///成交金额
	TThostFtdcMoneyType	Turnover;
   ///最后修改时间
   TThostFtdcTimeType UpdateTime;

   /// time_t 时间计算
    time_t ElapsedTime;

   ///上次结算价
 //  TThostFtdcPriceType PreSettlementPrice;

   ///申买价一
   TThostFtdcPriceType BidPrice1;
   ///申买量一
   TThostFtdcVolumeType BidVolume1;
   ///申卖价一
   TThostFtdcPriceType AskPrice1;
   ///申卖量一
   TThostFtdcVolumeType AskVolume1;

};

class CTFDelta
{
public:
   	///TF涨跌
	TThostFtdcPriceType	TFupdown;
	///TF涨跌
	TThostFtdcPriceType	Tupdown;
   	///价差
	TThostFtdcPriceType	TFTSpread ;
	/// 时间
	CTime CurTime;
	///
	time_t LastTime;
};

