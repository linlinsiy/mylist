
// mylist.cpp : 定义应用程序的类行为。
//

#include "stdafx.h"
#include "mylist.h"
#include "mylistDlg.h"
#include ".\ThostTraderApi\ThostFtdcTraderApi.h"
#include ".\ThostTraderApi\ThostFtdcMdApi.h"
#include "OptionTraderSpi.h"
#include "OptionMdSpi.h"


#ifdef _DEBUG
#define new DEBUG_NEW
#endif

static void GetCurDir(void);
static void ReadString(char *in_str, char *out_str);

CThostFtdcMdApi* g_pMDUserApi;
CThostFtdcTraderApi* g_pTXUserApi;

/*
char g_mdFRONT_ADDR[] = "tcp://101.231.96.18:51213";		// 前置地址
TThostFtdcBrokerIDType	g_mdBROKER_ID = "66666";			// 经纪公司代码
TThostFtdcInvestorIDType g_mdINVESTOR_ID = "60001011";		// 投资者代码
TThostFtdcPasswordType  g_mdPASSWORD = "202459";			// 用户密码

char g_txFRONT_ADDR[] = "tcp://101.231.96.18:51205";		// 前置地址
TThostFtdcBrokerIDType	g_txBROKER_ID = "66666";			// 经纪公司代码
TThostFtdcInvestorIDType g_txINVESTOR_ID = "60001011";		// 投资者代码
TThostFtdcPasswordType  g_txPASSWORD = "202459";			// 用户密码
TThostFtdcInstrumentIDType g_txINSTRUMENT_ID = "IF1512";	// 合约代码
*/

char g_mdFRONT_ADDR[100];		// 前置地址
TThostFtdcBrokerIDType g_mdBROKER_ID;			// 经纪公司代码
TThostFtdcInvestorIDType g_mdINVESTOR_ID;		// 投资者代码
TThostFtdcPasswordType  g_mdPASSWORD;			// 用户密码

bool g_bTrade;

char g_txFRONT_ADDR[100];		// 前置地址
TThostFtdcBrokerIDType	g_txBROKER_ID;			// 经纪公司代码
TThostFtdcInvestorIDType g_txINVESTOR_ID ;		// 投资者代码
TThostFtdcPasswordType  g_txPASSWORD;			// 用户密码
TThostFtdcInstrumentIDType g_txINSTRUMENT_ID ;	// 合约代码
TThostFtdcAuthCodeType g_authcode;				// 验证码
TThostFtdcAppIDType g_AppID;					// APPID

char g_sCurPath[512];
int g_iRequestID = 0;
int g_iPairID = 1;

CPosition gInvestorPosition;
int gPosition_num ;
//int gQueryPos_cnt;

COrder  gInvestorOrder;
int gOrder_num ;
//int gQueryOrder_cnt;

CurrentMarketData gCurrentMarketData;
OptionContract gOptionContract;

int gMarketData_num = 0;
int gFutureData_num = 0;
int gOptionData_num = 0;
int gOptionContract_num = 0;

StockOptionMarketData gStockOptionMarketData;
int gStockOptionMarketData_num;

CTypedPtrList<CPtrList, CTFDelta*> g_TFDelta;
CTypedPtrList<CPtrList, COrderReq*> g_OrderReq;
CTypedPtrList<CPtrList, Ctickdata*> g_tickdata;

int g_numInstrumentID = 0;		
int g_mdRequestID = 0;
int gNextOrderRef = 1;
TThostFtdcFrontIDType g_FrontID = 0;
TThostFtdcSessionIDType g_SessionID = 0;

char *gInstrumentIDs[200];

CRITICAL_SECTION g_csInstrumentIDs[200];
CRITICAL_SECTION g_csTickData;
CRITICAL_SECTION g_csInvestorPosition;
CRITICAL_SECTION g_csOrderReq;
CRITICAL_SECTION g_csInvestorOrder;
CRITICAL_SECTION g_csRequestID;
CRITICAL_SECTION g_csOrderRef;
CRITICAL_SECTION g_csMarketData_num;
CRITICAL_SECTION g_csAccountInfo;
CRITICAL_SECTION g_csPairID;

struct AccountInfo_s gAccountInfo;

HANDLE g_hEvent = CreateEvent(NULL, true, false, NULL);


// CmylistApp

BEGIN_MESSAGE_MAP(CmylistApp, CWinApp)
	ON_COMMAND(ID_HELP, &CWinApp::OnHelp)
END_MESSAGE_MAP()


// CmylistApp 构造

CmylistApp::CmylistApp()
{
	// 支持重新启动管理器
	m_dwRestartManagerSupportFlags = AFX_RESTART_MANAGER_SUPPORT_RESTART;

	// TODO: 在此处添加构造代码，
	// 将所有重要的初始化放置在 InitInstance 中
}


// 唯一的一个 CmylistApp 对象

CmylistApp theApp;


// CmylistApp 初始化

BOOL CmylistApp::InitInstance()
{
	// 如果一个运行在 Windows XP 上的应用程序清单指定要
	// 使用 ComCtl32.dll 版本 6 或更高版本来启用可视化方式，
	//则需要 InitCommonControlsEx()。否则，将无法创建窗口。
	INITCOMMONCONTROLSEX InitCtrls;
	InitCtrls.dwSize = sizeof(InitCtrls);
	// 将它设置为包括所有要在应用程序中使用的
	// 公共控件类。
	InitCtrls.dwICC = ICC_WIN95_CLASSES;
	InitCommonControlsEx(&InitCtrls);

	CWinApp::InitInstance();


	AfxEnableControlContainer();

	// 创建 shell 管理器，以防对话框包含
	// 任何 shell 树视图控件或 shell 列表视图控件。
	CShellManager *pShellManager = new CShellManager;

	// 激活“Windows Native”视觉管理器，以便在 MFC 控件中启用主题
	CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManagerWindows));

	// 标准初始化
	// 如果未使用这些功能并希望减小
	// 最终可执行文件的大小，则应移除下列
	// 不需要的特定初始化例程
	// 更改用于存储设置的注册表项
	// TODO: 应适当修改该字符串，
	// 例如修改为公司或组织名
	SetRegistryKey(_T("应用程序向导生成的本地应用程序"));


//	struct CPosition_s postion;
	int i = 0;
    for ( i = 0 ; i < 1000; i++ ){
		memset(&gStockOptionMarketData[i], 0, sizeof(StockOptionMarketData_s));
	}

	for ( i = 0 ; i < 2000; i++ ){
		memset(&gCurrentMarketData[i], 0, sizeof(CurrentMarketData_s));
	}

	for ( i = 0 ; i < 200; i++ ){
		memset(&gOptionContract[i], 0, sizeof(OptionContract_s));
	}

	InitConfig();
/*
	CString filename;
    CString strFile = L"trader.log";
    filename.Format(L".\\%s", strFile);
	 g_logfile.Open( filename,  CFile::modeWrite |CFile::typeBinary);
*/

	for ( i = 0 ; i < 200; i++ ){
		memset(&gInvestorPosition[i], 0, sizeof(CPosition_s));
	}
	gPosition_num = 0;

	for ( i = 0 ; i < 2000; i++ ){
		memset(&gInvestorOrder[i], 0, sizeof(COrder_s));
	}
	gOrder_num = 0;	

	memset(&gAccountInfo,0x0,sizeof(AccountInfo_s));

	for( i =0; i<gMarketData_num; i++)
		 gCurrentMarketData[i].bOperation = false;

	InitializeCriticalSection(&g_csTickData);
	InitializeCriticalSection(&g_csInvestorPosition);
	InitializeCriticalSection(&g_csOrderReq);
	InitializeCriticalSection(&g_csInvestorOrder);
	InitializeCriticalSection(&g_csRequestID);
	InitializeCriticalSection(&g_csOrderRef);
	InitializeCriticalSection(&g_csMarketData_num);
	InitializeCriticalSection(&g_csAccountInfo);
	InitializeCriticalSection(&g_csPairID);

	for ( i = 0 ; i < g_numInstrumentID; i++ )
		 InitializeCriticalSection(&g_csInstrumentIDs[i]);


	// 初始化UserApi

	g_pTXUserApi = CThostFtdcTraderApi::CreateFtdcTraderApi();			// 创建UserApi
	COptionTraderSpi*  pUserSpi = new COptionTraderSpi();
	g_pTXUserApi->RegisterSpi((CThostFtdcTraderSpi*) pUserSpi);			// 注册事件类
	g_pTXUserApi->SubscribePublicTopic(THOST_TERT_QUICK);				// 注册公有流
	g_pTXUserApi->SubscribePrivateTopic(THOST_TERT_QUICK);				// 注册私有流
	g_pTXUserApi->RegisterFront(g_txFRONT_ADDR);						// connect
	g_pTXUserApi->Init();



	g_pMDUserApi = CThostFtdcMdApi::CreateFtdcMdApi();			// 创建UserApi
//	CThostFtdcMdSpi* pmdUserSpi = new CThostFtdcMdSpi();
	CThostFtdcMdSpi* pmdUserSpi = new  COptionMdSpi();
	g_pMDUserApi->RegisterSpi(pmdUserSpi);						// 注册事件类
	g_pMDUserApi->RegisterFront(g_mdFRONT_ADDR);					// connect
	g_pMDUserApi->Init();



//	g_pMDUserApi->Join();

	CmylistDlg dlg;
	m_pMainWnd = &dlg;
	INT_PTR nResponse = dlg.DoModal();

	if (nResponse == IDOK)
	{

		// TODO: 在此放置处理何时用
		//  “确定”来关闭对话框的代码
	}
	else if (nResponse == IDCANCEL)
	{
		// TODO: 在此放置处理何时用
		//  “取消”来关闭对话框的代码
/*		Sleep(5000);
		DeleteCriticalSection(&g_csInvestorPosition); 
		DeleteCriticalSection(&g_csInvestorOrder); 
		DeleteCriticalSection(&g_csOrderReq); 
		for ( i = 0 ; i < g_numInstrumentID; i++ )
			DeleteCriticalSection(&g_csInstrumentIDs[i]);
*/
	}
	else if (nResponse == -1)
	{
		TRACE(traceAppMsg, 0, "警告: 对话框创建失败，应用程序将意外终止。\n");
		TRACE(traceAppMsg, 0, "警告: 如果您在对话框上使用 MFC 控件，则无法 #define _AFX_NO_MFC_CONTROLS_IN_DIALOGS。\n");
	}
	
	
	// 删除上面创建的 shell 管理器。
	if (pShellManager != NULL)
	{
		delete pShellManager;
	}

	// 由于对话框已关闭，所以将返回 FALSE 以便退出应用程序，
	//  而不是启动应用程序的消息泵。
	return FALSE;
}

void CmylistApp::InitConfig( void )
{

   char filename[120]; 
   char trader_file[30]= "mytrader.ini";
   char future_file[30] = "future.ini";
   char option_file[30]= "option.ini";
   char option_contract[50]= "option_contract.ini";
   char ETFfile[30] = "ETF.ini";

   char in_str[120], out_str[100];
   char sTrade[2];
   struct {
	   char para[25];
	   char *value;
   } conf[11] = 
   {

	   "MARKET_FRONT=",		g_mdFRONT_ADDR,
       "MARKET_BROKERID=",	g_mdBROKER_ID,
       "MARKET_INVESTORID=",g_mdINVESTOR_ID,
       "MARKET_PASSWORD=",  g_mdPASSWORD, 
       "TRADER_FRONT=",		g_txFRONT_ADDR,
       "TRADER_BROKERID=",	g_txBROKER_ID,
       "TRADER_INVESTORID=",g_txINVESTOR_ID,
       "TRADER_PASSWORD=",  g_txPASSWORD,
	   "AUTH_CODE=", g_authcode,
	   "APPID=", g_AppID,
	   "TRADER_FLAG=",  sTrade
   };



   unsigned int len=0, i, j;
   bool bEnd=false;
   char *comma=NULL, *begin=NULL, *str;
   FILE *stream;
 
   GetCurDir();
   memset(filename, 0x0, 120);
   strcpy_s(filename, g_sCurPath);
   strcat_s(filename, trader_file);
  
   errno_t err = fopen_s( &stream,filename, "rb" );
   if( err != 0 ){
	   return;
   }
   
    for(j=0; j < 11; j ++){
      fgets(in_str,120,stream);
	  ReadString(in_str, out_str);
      if( strstr( out_str, conf[j].para ) != 0 ){
		 len = strlen(conf[j].para);
		 ReadString(&out_str[len],conf[j].value);
	  }
     }
 
   fclose (stream);

   if( sTrade[0] == 'T' || sTrade[0] == 'Y')
	   g_bTrade = true;
   else
	   g_bTrade = false;

   // read option_contract.ini
   memset(filename, 0x0, 120);
   strcpy_s(filename, g_sCurPath);
   strcat_s(filename, option_contract);

   err = fopen_s( &stream,filename, "rb" );
   if ( err != 0)
	   return;
   
   bEnd=false;
   i = 0;

   while(!bEnd){
	   if( fgets(in_str,120,stream) != NULL){

		   begin = in_str;
		   if( *begin == '#')
			   continue;

		   comma = strchr(in_str,',');
	       if(comma){
			   strncpy_s(gOptionContract[i].OptionContract, begin, comma-begin);
			   gOptionContract[i].OptionContract[comma-begin]=0;
		   }
		   else{
			   bEnd = true;
			   break;
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char OffsetPrice[6];
			   strncpy_s(OffsetPrice, begin, comma-begin);
			   OffsetPrice[comma-begin]=0;
			   gOptionContract[i].OffsetPrice = atof(OffsetPrice);
		   }
		   
		   comma ++;
		   begin = comma ;
		   str = comma;
		   ReadString(str, out_str);
		   gOptionContract[i].OffsetPrice2 = atof(out_str);

		   i ++;
	   }
	   else
		   bEnd  = true;
   }
   gOptionContract_num = i ;
   fclose (stream);


   // read future.ini
   memset(filename, 0x0, 120);
   strcpy_s(filename, g_sCurPath);
   strcat_s(filename, future_file);

   err = fopen_s( &stream,filename, "rb" );
   if ( err != 0)
	   return;


   bEnd=false;

   j = 0;
   while(!bEnd){
	   if( fgets(in_str,120,stream) != NULL){
	       gInstrumentIDs[j] = (char *)malloc(50);
	       ReadString(in_str,gInstrumentIDs[j]);

		   ReadString(in_str,gCurrentMarketData[j].InstrumentID);
		   char group[3], *ptr;

		   if( in_str[0] != 'r')
		     { group[0] = in_str[0]; group[1] = 'G'; group[2] = 0;}
		   else
		     { group[0] = 'C'; group[1] = 'M'; group[2] = 0;}
		   strcpy_s(gCurrentMarketData[j].InstrumentGroup,group);
		   len = strlen(gCurrentMarketData[j].InstrumentID)- 4;
		   ptr = gCurrentMarketData[j].InstrumentID + len;
		   strcpy_s(gCurrentMarketData[j].YearMonth,ptr);
		   gCurrentMarketData[j].bOption = false;
		   j ++;

		   gFutureData_num ++;
	   }
	   else
		   bEnd  = true;
   }


   g_numInstrumentID = j ;
   gMarketData_num = g_numInstrumentID ;
   fclose (stream);


   // read option.ini
   memset(filename, 0x0, 120);
   strcpy_s(filename, g_sCurPath);
   strcat_s(filename, option_file);

   err = fopen_s( &stream,filename, "rb" );
   if ( err != 0)
	   return;


   bEnd=false;
   comma=NULL;
   begin=NULL;
   while(!bEnd){
	   if( fgets(in_str,120,stream) != NULL){

		   begin = in_str;
		   if( *begin == '#')
			   continue;

		   comma = strchr(in_str,',');
	       if(comma){
			   strncpy_s(gCurrentMarketData[j].InstrumentID, begin, comma-begin);
			   gCurrentMarketData[j].InstrumentID[comma-begin]=0;
		   }
		   else{
			   bEnd = true;
			   break;
		   }

		   gCurrentMarketData[j].bOption = true;
		   
		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   strncpy_s(gCurrentMarketData[j].InstrumentGroup, begin, comma-begin);
			   gCurrentMarketData[j].InstrumentGroup[comma-begin]=0;
		   }
		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   strncpy_s(gCurrentMarketData[j].YearMonth, begin, comma-begin);
			   gCurrentMarketData[j].YearMonth[comma-begin]=0;
		   }
		   strcat_s(gCurrentMarketData[j].Underlying_Asset,gCurrentMarketData[j].InstrumentGroup);
		   strcat_s(gCurrentMarketData[j].Underlying_Asset,gCurrentMarketData[j].YearMonth);

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char ratio[3];
			   strncpy_s(ratio, begin, comma-begin);
			   ratio[comma-begin]=0;
			   gCurrentMarketData[j].month_ratio=atoi(ratio);
		   }
		   comma ++;
		   begin = comma ;
		   gCurrentMarketData[j].CallPut=*begin;
		   comma ++;

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char StrikePrice[6];
			   strncpy_s(StrikePrice, begin, comma-begin);
			   StrikePrice[comma-begin]=0;
			   gCurrentMarketData[j].StrikePrice=atof(StrikePrice);
		   }


		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char ExeInterval[5];
			   strncpy_s(ExeInterval, begin, comma-begin);
			   ExeInterval[comma-begin]=0;
			   gCurrentMarketData[j].ExeInterval=atoi(ExeInterval);
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char OpenShortDeviation1[5];
			   strncpy_s(OpenShortDeviation1, begin, comma-begin);
			   OpenShortDeviation1[comma-begin]=0;
			   gCurrentMarketData[j].OpenShortDeviation1=atof(OpenShortDeviation1);

			   for(i=0; i<=gOptionContract_num;i ++)
				   if( strstr(gCurrentMarketData[j].InstrumentID, gOptionContract[i].OptionContract) != NULL ){
					   gCurrentMarketData[j].OpenShortDeviation1 += gOptionContract[i].OffsetPrice;
				       break;
					}
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char OpenShortVolume1[5];
			   strncpy_s(OpenShortVolume1, begin, comma-begin);
			   OpenShortVolume1[comma-begin]=0;
			   gCurrentMarketData[j].OpenShortVolume1 = atoi(OpenShortVolume1);
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char OpenShortDeviation2[5];
			   strncpy_s(OpenShortDeviation2, begin, comma-begin);
			   OpenShortDeviation2[comma-begin]=0;
			   gCurrentMarketData[j].OpenShortDeviation2=atof(OpenShortDeviation2);


			   for(i=0; i<=gOptionContract_num;i ++)
				   if( strstr(gCurrentMarketData[j].InstrumentID, gOptionContract[i].OptionContract) != NULL ){
					   gCurrentMarketData[j].OpenShortDeviation1 += gOptionContract[i].OffsetPrice;
				       break;
					}

		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char OpenShortVolume2[5];
			   strncpy_s(OpenShortVolume2, begin, comma-begin);
			   OpenShortVolume2[comma-begin]=0;
			   gCurrentMarketData[j].OpenShortVolume2 = atoi(OpenShortVolume2);
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char OpenLongDeviation1[5];
			   strncpy_s(OpenLongDeviation1, begin, comma-begin);
			   OpenLongDeviation1[comma-begin]=0;
			   gCurrentMarketData[j].OpenLongDeviation1=atof(OpenLongDeviation1);
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char OpenLongVolume1[5];
			   strncpy_s(OpenLongVolume1, begin, comma-begin);
			   OpenLongVolume1[comma-begin]=0;
			   gCurrentMarketData[j].OpenLongVolume1 = atoi(OpenLongVolume1);
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char OpenLongDeviation2[5];
			   strncpy_s(OpenLongDeviation2, begin, comma-begin);
			   OpenLongDeviation2[comma-begin]=0;
			   gCurrentMarketData[j].OpenLongDeviation2=atof(OpenLongDeviation2);
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char OpenLongVolume2[5];
			   strncpy_s(OpenLongVolume2, begin, comma-begin);
			   OpenLongVolume2[comma-begin]=0;
			   gCurrentMarketData[j].OpenLongVolume2=atoi(OpenLongVolume2);
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char MaxOpenShortVolume[5];
			   strncpy_s(MaxOpenShortVolume, begin, comma-begin);
			   MaxOpenShortVolume[comma-begin]=0;
			   gCurrentMarketData[j].MaxOpenShortVolume=atoi(MaxOpenShortVolume);
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char MaxOpenLongVolume[5];
			   strncpy_s(MaxOpenLongVolume, begin, comma-begin);
			   MaxOpenLongVolume[comma-begin]=0;
			   gCurrentMarketData[j].MaxOpenLongVolume=atoi(MaxOpenLongVolume);
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   ReadString(str, out_str);
		   gCurrentMarketData[j].OrderWaitTime = atoi(out_str);


		   gInstrumentIDs[g_numInstrumentID] = (char *)malloc(50);
		   ReadString(gCurrentMarketData[j].InstrumentID,gInstrumentIDs[g_numInstrumentID]);
		   g_numInstrumentID ++;
		   gOptionData_num ++;

		   j ++;
	   }
	   else
		   bEnd  = true;
   }
   gMarketData_num = g_numInstrumentID ;
   fclose (stream);

   int k, iSortNumber;
	for( i =0; i<gMarketData_num; i++){

		if(gCurrentMarketData[i].CallPut == 'C')
			iSortNumber = 1 + gCurrentMarketData[i].month_ratio * 100;
		else if(gCurrentMarketData[i].CallPut == 'P')
		    iSortNumber = -1 - gCurrentMarketData[i].month_ratio * 100;

//		if(strcmp(gCurrentMarketData[i].InstrumentGroup,"IO") == 0){
		if( gCurrentMarketData[i].bOption == true ){
		   for( k = 0 ; k < gMarketData_num; k ++){

//			   if(strcmp(gCurrentMarketData[k].InstrumentGroup,"IO") == 0){
			   if(gCurrentMarketData[k].bOption == true){
				   if(  gCurrentMarketData[i].CallPut == 'C' && gCurrentMarketData[k].CallPut == 'C' &&
					   strcmp(gCurrentMarketData[i].YearMonth,gCurrentMarketData[k].YearMonth) == 0 &&
					   strcmp(gCurrentMarketData[i].Underlying_Asset,gCurrentMarketData[k].Underlying_Asset) == 0 &&
					   ( gCurrentMarketData[i].StrikePrice >  gCurrentMarketData[k].StrikePrice ) )
				       iSortNumber ++;
			      else if(  gCurrentMarketData[i].CallPut == 'P' &&  gCurrentMarketData[k].CallPut == 'P' &&
					   strcmp(gCurrentMarketData[i].YearMonth,gCurrentMarketData[k].YearMonth) == 0 &&
					   strcmp(gCurrentMarketData[i].Underlying_Asset,gCurrentMarketData[k].Underlying_Asset) == 0 &&
					  ( gCurrentMarketData[i].StrikePrice >  gCurrentMarketData[k].StrikePrice ) )
				       iSortNumber --;
			   }

		   }
		}
		gCurrentMarketData[i].SortNumber = iSortNumber;
			
	}


   // read ETF.ini
   memset(filename, 0x0, 120);
   strcpy_s(filename, g_sCurPath);
   strcat_s(filename, ETFfile);

   err = fopen_s( &stream,filename, "rb" );
   if ( err != 0)
	   return;

   j = 0;
   bEnd=false;
//   char *comma=NULL, *begin=NULL, *str;
   while(!bEnd){
	   if( fgets(in_str,120,stream) != NULL){

		   begin = in_str;
		   comma = strchr(in_str,',');
	       if(comma){
			   strncpy_s(gStockOptionMarketData[j].ContractID, begin, comma-begin);
			   gStockOptionMarketData[j].ContractID[comma-begin]=0;
		   }
		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   strncpy_s(gStockOptionMarketData[j].ContractEndDate, begin, comma-begin);
			   gStockOptionMarketData[j].ContractEndDate[comma-begin]=0;
		   }

		   comma ++;
		   begin = comma ;
		   str = comma;
		   comma = strchr(str,',');
	       if(comma){
			   char ratio[3];
			   strncpy_s(ratio, begin, comma-begin);
			   ratio[comma-begin]=0;
			   gStockOptionMarketData[j].month_ratio=atoi(ratio);
		   }

		   comma ++;
		   begin = comma ;
		   gStockOptionMarketData[j].CallPut=*begin;
		   comma ++;comma ++;
		   begin = comma ;
		   str = comma;
		   ReadString(str, out_str);
		   gStockOptionMarketData[j].StrikePrice = atof(out_str);

		   strcpy_s(gStockOptionMarketData[j].ContractTarget, "50ETF");
		   gStockOptionMarketData[j].bOperation = false;
		   j ++;
	   }
	   else
		   bEnd  = true;
   }
   gStockOptionMarketData_num = j ;
   fclose (stream);


	for( i =0; i<gStockOptionMarketData_num; i++){

		if(gStockOptionMarketData[i].CallPut == 'C')
			iSortNumber = 1 + gStockOptionMarketData[i].month_ratio * 100;
		else if(gStockOptionMarketData[i].CallPut == 'P')
		    iSortNumber = -1 - gStockOptionMarketData[i].month_ratio * 100;

		if(strcmp(gStockOptionMarketData[i].ContractTarget,"50ETF") == 0){
		   for( k = 0 ; k < gStockOptionMarketData_num; k ++){

			   if(strcmp(gStockOptionMarketData[k].ContractTarget,"50ETF") == 0){
				   if(  gStockOptionMarketData[i].CallPut == 'C' && gStockOptionMarketData[k].CallPut == 'C' &&
					   strcmp(gStockOptionMarketData[i].ContractEndDate,gStockOptionMarketData[k].ContractEndDate) == 0 &&
					   ( gStockOptionMarketData[i].StrikePrice >  gStockOptionMarketData[k].StrikePrice ) )
				       iSortNumber ++;
			      else if(  gStockOptionMarketData[i].CallPut == 'P' &&  gStockOptionMarketData[k].CallPut == 'P' &&
					   strcmp(gStockOptionMarketData[i].ContractEndDate,gStockOptionMarketData[k].ContractEndDate) == 0 &&
					  ( gStockOptionMarketData[i].StrikePrice >  gStockOptionMarketData[k].StrikePrice ) )
				       iSortNumber --;
			   }

		   }
		}
		gStockOptionMarketData[i].SortNumber = iSortNumber;
			
	}

	bEnd  = true;
	return;
}

static void GetCurDir(void)
{
   char *ptr, *str;
   TCHAR CurPath[256];

   GetModuleFileName( NULL, CurPath, 256 );

   INT len = WideCharToMultiByte(CP_UTF8, 0, CurPath, lstrlen(CurPath), 0, 0, 0, 0);
   memset(g_sCurPath,0x0,256);
   WideCharToMultiByte(CP_UTF8, 0, CurPath, lstrlen(CurPath), g_sCurPath,len+1, 0, 0);

   str = &g_sCurPath[0];
   while( TRUE ){
          ptr = strchr(str, '\\');
	      if(ptr != NULL)
			 str = ptr+1;
		  else{
             *str = '\0';
		     break;
		  }
   }
}

static void ReadString(char *in_str, char *out_str)
{

	unsigned int i,j;
	char ch;
    for( i = 0, j = 0; i < strlen(in_str); i ++){
		 ch = in_str[i]; 

		 if( ch != 0x20 && ch != '\r' && ch != '\n'  && ch != '\t' )
			 out_str[j++] = ch;
	}

	out_str[j] = 0;
}

/*
void log_state(char *str)
{
	FILE *stream;
	char string[1000], dirstr[120];
	char filename[20]= "comm.log";

	if( _log_flag == FALSE)return;

    strcpy(dirstr, _CurPath);
    strcat(dirstr, filename);

	if( (stream = fopen(dirstr, "a+")) == NULL ){
//		printf("open comm.log error \n");
		return ;
    }

	sprintf(string, "\n%s\n", str);
    fprintf(stream, string);

    fclose( stream );

}
*/

/* trim the right space of the special string */
/*
void rtrim(char *string)
{
   int i=0, len;

   len = strlen(string);
   if( string[len-1] != 0x20)return;
   for(i = len; i > 0;  i --){
       if( string[i] == 0x20 && string[i-1] != 0x20){
		   string[i] = 0;
	       break;
	   }
   }
}
*/