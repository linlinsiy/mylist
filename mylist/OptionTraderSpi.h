#pragma once
//#include ".\thosttraderapi\thostftdctraderapi.h"
#include ".\ThostTraderApi\ThostFtdcTraderApi.h"


#define		QUERY_INIT		0
#define		QUERY_DOING		1
#define		QUERY_FINISH	2
#define		NEW_POSITION	3

#define		OPEN_LONG		1
#define		CLOSE_LONG		-1
#define		OPEN_SHORT		2
#define		CLOSE_SHORT		-2
#define		WAIT_MARKET		0
//#define		NONE_POSITION	0
#define		BULLISH_VIEW	3
#define		BEARISH_VIEW	-3
#define		BULLISH_WAIT	4
#define		BEARISH_WAIT	-4

#define		BULL_MARKET		100
#define		BEAR_MARKET		-100
#define		DISORDER_MARKET	0


#define		BatchOrderCompleted			'A'
#define		BatchOrderReady				'B'
#define		DeleteOrderReqReady			'C'
#define		BatchOrderSubmitted			'D'
#define		BatchOrderTraded			'E'
#define		BatchOrderCancelOpen		'F'
#define		BatchOrderCloseReady		'G'
#define		BatchOrderCloseSubmitted	'H'
#define		BatchOrderCloseTraded		'I'
#define		BatchOrderCancelClose		'J'
#define		BatchOrderCancelSubmitted	'K'
#define		BatchOrderCanceled			'L'


#define		PairOrderCompleted			'a'
#define		PairOrderReady				'b'
#define		PairOrderSubmitted			'c'
#define		PairOrderTraded				'd'
#define		PairOrderCloseReady			'e'
#define		PairOrderCloseSubmitted		'f'
#define		PairOrderCloseTraded		'g'
#define		PairOrderCancelClose		'h'
#define		PairOrderCancelSubmitted	'i'
#define		PairOrderCanceled			'j'

#define		NEW_MARKETDATA		'n'
#define		UPDATE_MARKETDATA	'u'
#define		OLD_MARKETDATA		'o'

#define		NEW_ORDER			 'N'
#define		UPDATE_ORDER		 'U'
#define		OLD_ORDER			 'O'


class COptionTraderSpi :	public CThostFtdcTraderSpi
{


public:
	///当客户端与交易后台建立起通信连接时（还未登录前），该方法被调用。
	virtual void OnFrontConnected();

	///客户端认证响应
	virtual void OnRspAuthenticate(CThostFtdcRspAuthenticateField *pRspAuthenticateField, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast) ;
	
	///登录请求响应
	virtual void OnRspUserLogin(CThostFtdcRspUserLoginField *pRspUserLogin,	CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	///投资者结算结果确认响应
	virtual void OnRspSettlementInfoConfirm(CThostFtdcSettlementInfoConfirmField *pSettlementInfoConfirm, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	
	///请求查询资金账户响应
	virtual void OnRspQryTradingAccount(CThostFtdcTradingAccountField *pTradingAccount, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	///请求查询投资者持仓响应
	virtual void OnRspQryInvestorPosition(CThostFtdcInvestorPositionField *pInvestorPosition, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);


    ///报单录入请求响应
	virtual void OnRspOrderInsert(CThostFtdcInputOrderField *pInputOrder, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	/// 报单查询请求响应
	virtual void OnRspQryOrder(CThostFtdcOrderField *pOrder, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	///报单通知
	virtual void COptionTraderSpi::OnRtnOrder(CThostFtdcOrderField *pOrder);

	///成交通知
	virtual void COptionTraderSpi::OnRtnTrade(CThostFtdcTradeField *pTrade);

	///报单操作请求响应
	virtual void OnRspOrderAction(CThostFtdcInputOrderActionField *pInputOrderAction, CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	///错误应答
	virtual void OnRspError(CThostFtdcRspInfoField *pRspInfo, int nRequestID, bool bIsLast);

	virtual void OnErrRtnOrderAction (CThostFtdcOrderActionField *pOrderAction, CThostFtdcRspInfoField *pRspInfo);
		
	///心跳超时警告。当长时间未收到报文时，该方法被调用。
	virtual void OnHeartBeatWarning(int nTimeLapse);

	///用户登录请求
	void ReqUserLogin();

	///客户端认证请求
	int ReqAuthenticate();

	///投资者结算结果确认
	void ReqSettlementInfoConfirm();

	///请求查询资金账户
	void ReqQryTradingAccount();

	///请求查询投资者持仓
	void ReqQryInvestorPosition(TThostFtdcInstrumentIDType	InstrumentID);

	// 是否收到成功的响应
	bool IsErrorRspInfo(CThostFtdcRspInfoField *pRspInfo);

		///报单录入请求
	void ReqOrderInsert();


//	COptionTraderSpi(void);
//	virtual ~COptionTraderSpi(void);
};


struct CPosition_s
{	
  ///查询状态
  int query_status;
  ///合约代码
   TThostFtdcInstrumentIDType	InstrumentID;
  ///持仓多空方向
  TThostFtdcPosiDirectionType	PosiDirection;
  ///数量
  TThostFtdcVolumeType Position;
  ///持仓盈亏
  TThostFtdcMoneyType	PositionProfit;
  ///上次结算价
  TThostFtdcPriceType	PreSettlementPrice;
  ///本次结算价
  TThostFtdcPriceType	SettlementPrice;
  ///最新价
  TThostFtdcPriceType	LastPrice;
  ///持仓均价
  TThostFtdcPriceType	PostCostPrice;
  ///冻结的保证金
  TThostFtdcMoneyType FrozenMargin;
    ///已委托数量
  TThostFtdcVolumeType AlreadyOrderNum;
} ;

typedef CPosition_s CPosition[200];


struct COrder_s
{
    ///查询状态
   int query_status;
   ///报单编号
   TThostFtdcOrderSysIDType OrderSysID;
   ///合约代码
   TThostFtdcInstrumentIDType	InstrumentID;
	///买卖方向
	TThostFtdcDirectionType	Direction;
	///组合开平标志
    TThostFtdcCombOffsetFlagType CombOffsetFlag;
	///价格
	TThostFtdcPriceType	LimitPrice;
	///数量
	TThostFtdcVolumeType	VolumeTotalOriginal;
	///今成交数量
	TThostFtdcVolumeType	VolumeTraded;
	///剩余数量
	TThostFtdcVolumeType	VolumeTotal;
	///报单提交状态
    TThostFtdcOrderSubmitStatusType OrderSubmitStatus;
	///报单状态
	TThostFtdcOrderStatusType	OrderStatus;
	///状态信息
	TThostFtdcErrorMsgType	StatusMsg;
	///激活时间
    TThostFtdcTimeType ActiveTime;
	///交易所代码
	TThostFtdcExchangeIDType	ExchangeID;
    ///更新状态
    char status;
    /// 列表中行号
    int item;
   ///   是否已操作   
   bool bOperation;

};

typedef COrder_s COrder[2000];

struct CurrentMarketData_s
{	
  ///合约组
   TThostFtdcInstrumentIDType	InstrumentGroup;
  ///合约代码
   TThostFtdcInstrumentIDType	InstrumentID;
  ///合约月份
    TThostFtdcInstrumentIDType	YearMonth;
  ///合约月份系数
    int							month_ratio; 
  /// Call or Put
    char						CallPut;
  /// 执行价格
    TThostFtdcPriceType			StrikePrice;
  /// at the money
     bool						ATM;
  ///   期权标志   
     bool						bOption;
  /// delta ratio
     double						delta_ratio;
  ///价格
	TThostFtdcPriceType	        LastPrice;
  ///上次结算价
   TThostFtdcPriceType			PreSettlementPrice;
  ///标的合约
   TThostFtdcInstrumentIDType	Underlying_Asset;
   ///行权距离
   TThostFtdcPriceType			ExeInterval;
	///涨跌
   TThostFtdcPriceType UpDown;
	/// 溢价
	TThostFtdcPriceType	premium;
	/// 偏差
	TThostFtdcPriceType	deviation;
   ///最后修改时间
   TThostFtdcTimeType UpdateTime;
   ///申买价一
   TThostFtdcPriceType BidPrice1;
   ///申买量一
   TThostFtdcVolumeType BidVolume1;
   ///申卖价一
   TThostFtdcPriceType AskPrice1;
   ///申卖量一
   TThostFtdcVolumeType AskVolume1;
	/// TFT价差
	TThostFtdcPriceType	TFTSpread ;

	/// 操作建议
    int		Suggestion;
	/// 建议操作的价格
	TThostFtdcPriceType SuggestPrice;
   ///  建议操作的数量
   TThostFtdcVolumeType SuggestVolume;
    ///  建议操作的单批次数量
   TThostFtdcVolumeType SuggestBatchVolume;

   	/// 开空价格偏差1
	TThostFtdcPriceType OpenShortDeviation1;
   ///  开空数量1
   TThostFtdcVolumeType OpenShortVolume1;
   	/// 开空价格偏差2
	TThostFtdcPriceType OpenShortDeviation2;
   ///  开空数量2
   TThostFtdcVolumeType OpenShortVolume2;

   	/// 开多价格偏差1
	TThostFtdcPriceType OpenLongDeviation1;
   ///  开多数量1
   TThostFtdcVolumeType OpenLongVolume1;
   	/// 开多价格偏差2
	TThostFtdcPriceType OpenLongDeviation2;
   ///  开多数量2
   TThostFtdcVolumeType OpenLongVolume2;

   ///  最大开空数量
   TThostFtdcVolumeType MaxOpenShortVolume;
   ///  最大开多数量
   TThostFtdcVolumeType MaxOpenLongVolume;
   ///   报单等待时间
   int					OrderWaitTime;

   ///   是否已操作   
   bool bOperation;
   ///   是否允许买入
   bool bBuyPermit;
   ///   是否允许卖出   
   bool bSellPermit;
   	///配对编号
   int PairID;


   /// time_t 时间计算
   time_t ElapsedTime;
  ///更新状态
  char status;
  /// 列表中行号
  int item;

  /// 排序编号
  int SortNumber;

} ;

typedef CurrentMarketData_s CurrentMarketData[2000];

struct OptionContract_s
{	
  ///合约
   TThostFtdcInstrumentIDType	OptionContract;
  ///偏移价格
   TThostFtdcPriceType		OffsetPrice;
  ///偏移价格2
   TThostFtdcPriceType		OffsetPrice2;
} ;

typedef OptionContract_s OptionContract[200];

class COrderReq
{
public:

   ///请求编号
   TThostFtdcInstrumentIDType OrderReqID;
	///配对编号
   int PairID;
   ///合约代码
   TThostFtdcInstrumentIDType	InstrumentID;
	///买卖方向
	TThostFtdcDirectionType	Direction;
	///组合开平标志
    TThostFtdcCombOffsetFlagType CombOffsetFlag;
	///交易价格
	TThostFtdcPriceType	    LimitPrice;
	///数量
	TThostFtdcVolumeType	TotalVolume;
	///批次数量
	TThostFtdcVolumeType	BatchVolume;
	///成交数量
	TThostFtdcVolumeType	TradedVolume;
	///持仓多空方向
	TThostFtdcPosiDirectionType	PosiDirection;
	/// 成本价格
	TThostFtdcPriceType     CostPrice;
	/// 浮动盈利
	TThostFtdcPriceType     Profit;
	///止损价
	TThostFtdcPriceType		StopLossPrice;
	///止损价
	TThostFtdcPriceType		StopProfitPrice;
	/// 报单等待时间
	int						WaitTime;
	/// 自动平仓标志
	bool					bAutoClose;
	/// 期权标志
	bool					bOption;

   ///报单编号
   TThostFtdcOrderSysIDType OrderSysID;
	///报单提交状态
    TThostFtdcOrderSubmitStatusType OrderStatus;
	///激活时间
    TThostFtdcTimeType ActiveTime;
	/// FrontID
    TThostFtdcFrontIDType FrontID;
	/// SessionID
     TThostFtdcSessionIDType SessionID;
	///报单引用
    TThostFtdcOrderRefType OrderRef;
	/// time_t 时间计算
    time_t ElapsedTime;
   	/// 偏差
	TThostFtdcPriceType	deviation;

   ///申买价一
   TThostFtdcPriceType BidPrice1;
   ///申买量一
   TThostFtdcVolumeType BidVolume1;
   ///申卖价一
   TThostFtdcPriceType AskPrice1;
   ///申卖量一
   TThostFtdcVolumeType AskVolume1;
    ///最新价
	TThostFtdcPriceType	 LastPrice;

   	///交易所代码
	TThostFtdcExchangeIDType	ExchangeID;


};

struct AccountInfo_s
{	


	///上次存款额
	TThostFtdcMoneyType	PreDeposit;
	///上次结算准备金
	TThostFtdcMoneyType	PreBalance;   //
	///上次占用的保证金
	TThostFtdcMoneyType	PreMargin;
	///入金金额
	TThostFtdcMoneyType	Deposit;
	///出金金额
	TThostFtdcMoneyType	Withdraw;
	///冻结的保证金
	TThostFtdcMoneyType	FrozenMargin; //
	///冻结的资金
	TThostFtdcMoneyType	FrozenCash;
	///冻结的手续费
	TThostFtdcMoneyType	FrozenCommission;
	///当前保证金总额
	TThostFtdcMoneyType	CurrMargin;   //
	///资金差额
	TThostFtdcMoneyType	CashIn;      // 权利金
	///手续费
	TThostFtdcMoneyType	Commission;
	///平仓盈亏
	TThostFtdcMoneyType	CloseProfit;
	///持仓盈亏
	TThostFtdcMoneyType	PositionProfit; //
	///期货结算准备金
	TThostFtdcMoneyType	Balance;  //
	///可用资金
	TThostFtdcMoneyType	Available; //
	///可取资金
	TThostFtdcMoneyType	WithdrawQuota; //
	///交易日
	TThostFtdcDateType	TradingDay;
	///交易所保证金
	TThostFtdcMoneyType	ExchangeMargin;
	///币种代码
	TThostFtdcCurrencyIDType	CurrencyID;
	///可质押货币金额
	TThostFtdcMoneyType	MortgageableFund;
	///期权平仓盈亏
	TThostFtdcMoneyType	OptionCloseProfit;
	///期权市值
	TThostFtdcMoneyType	OptionValue;
} ;

struct StockOptionMarketData_s
{	
  ///合约标的
   char ContractTarget[20];
  ///合约代码
   char ContractID[50];
  ///合约结算月份
   char ContractEndDate[5];
  ///合约月份系数
   int	month_ratio; 
  /// Call or Put
  char CallPut;
  /// 执行价格
  double  StrikePrice;
  /// at the money
  bool ATM;
  /// delta ratio
  double delta_ratio;

  ///价格
   double LastPrice;
   ///上次结算价
   double PreSettlementPrice;
   ///涨跌
   double UpDown;
   /// 溢价
   double	premium;
	/// 偏差
	double	deviation;
    /// 操作建议
    int		Suggestion;
    /// 建议操作的价格
    double SuggestPrice;
   ///  建议操作的数量
   unsigned int SuggestVolume;
    ///  建议操作的单批次数量
   unsigned int SuggestBatchVolume;
   ///   是否已操作   
   bool bOperation;
   ///最后修改时间
   char UpdateTime;
   ///申买价一
   double BidPrice1;
   ///申买量一
   unsigned int BidVolume1;
   ///申卖价一
   double AskPrice1;
   ///申卖量一
   unsigned int AskVolume1;
   /// time_t 时间计算
   time_t ElapsedTime;
   /// local time
   char LocalTime[6];
  ///更新状态
  char status;
  /// 列表中行号
  int item;

  /// 排序编号
  int SortNumber;

} ;

typedef StockOptionMarketData_s StockOptionMarketData[1000];