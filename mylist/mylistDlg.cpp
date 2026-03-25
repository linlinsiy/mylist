
// mylistDlg.cpp : 实现文件
//

#include "stdafx.h"
#include "mylist.h"
#include "mylistDlg.h"
#include "afxdialogex.h"
#include "UserMsgs.h"
#include "OptionTraderSpi.h"

#include "PostionList.h"
#include "OrderList.h"
#include "workproc.h"

#include "SubmitOrder.h"


#define	SPLITTER_RANGE_MIN		100
#define	SPLITTER_RANGE_MAX		350


//#include ".\ThostTraderApi\ThostFtdcTraderApi.h"
//#include ".\ThostTraderApi\ThostFtdcMdApi.h"

//extern CThostFtdcMdApi* g_pMDUserApi;

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

static int cx_account_splitter = 0;
static int cy_pos_splitter = 0;
extern CFile g_logfile;

// CmylistDlg 对话框

//IMPLEMENT_DYNAMIC(CmylistDlg, CDialogEx)



//BEGIN_MESSAGE_MAP(CmylistDlg, CDialog)
BEGIN_MESSAGE_MAP(CmylistDlg, CResizableDialog)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_MESSAGE(UM_QUERY_POSITION,OnQueryPosition)
	ON_MESSAGE(UM_REFRESH_POSITION,OnRefreshPosition)
	ON_MESSAGE(UM_QUERY_ORDER,OnQueryOrder)
	ON_MESSAGE(UM_QUERY_MARKETDATA,OnQueryMarketData)
	ON_MESSAGE(UM_DISPLAY_INFO,OnDisplayInfo)
	ON_MESSAGE(UM_QUERY_ACCOUNT,OnQueryAccount)
	ON_MESSAGE(UM_QUERY_STOCKMARKETDATA,OnQueryStockMarketData)
	ON_NOTIFY(TCN_SELCHANGE, IDC_TRADER_TAB, OnSelTraderTab)
	ON_NOTIFY(TCN_SELCHANGE, IDC_MARKETVIEW_TAB, OnSelMarketViewTab)
	ON_BN_CLICKED(IDC_MANUALORDER, &CmylistDlg::OnBnClickedManualorder)
END_MESSAGE_MAP()

CmylistDlg::CmylistDlg(CWnd* pParent /*=NULL*/) 
//	: CDialog(CmylistDlg::IDD, pParent)
: CResizableDialog(CmylistDlg::IDD, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);

	m_postion_list = new CPostionList;
	m_order_list   = new COrderList;
	m_account_list   = new CAccountList;
}

CmylistDlg::~CmylistDlg(void)
{
	delete m_postion_list;
	delete m_order_list;
	delete m_account_list;


	CMarketView* pMarketView;


    POSITION pos = m_lstMarketView.GetHeadPosition();
	while (pos != NULL){
	   pMarketView = m_lstMarketView.GetAt(pos);
	   delete pMarketView;
	   m_lstMarketView.GetNext(pos);
	}

    m_lstMarketView.RemoveAll();
}

void CmylistDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
//	DDX_Control(pDX, IDC_MYLIST, m_mylist);
	DDX_Control(pDX, IDC_TRADER_TAB, m_trader_tab);
	DDX_Control(pDX, IDC_MARKETVIEW_TAB, m_marketview_tab);
	DDX_Control(pDX, IDC_BATCHORDER,m_batchorder_button);
	DDX_Control(pDX, IDC_MANUALORDER, m_manualorder_button);
	DDX_Control(pDX, IDC_AUTOTRADERID, m_autotrader_button);
	DDX_Control(pDX, IDC_CLOSEALL, m_closeall_button);
}


void CmylistDlg::LoadMarketView()
{

	TCITEM newitem;
	UINT index;
	CRect rect;

//  ===========  当月期权
	CMarketView* pMarketView = new CMarketView;
	index = m_marketview_tab.GetItemCount();
    pMarketView->Title = _T("豆粕期权");
//	_tcscpy( (LPTSTR)(LPCTSTR)pEditPad->Title, utitle_buf );
//	_stprintf( (LPTSTR)(LPCTSTR)pEditPad->Title, L"%s%d",  (LPTSTR)(LPCTSTR)pEditPad->Title, ++m_nCount);

	pMarketView->BoxID = IDC_MARKETVIEW_BOX + index + 1;
	pMarketView->PaneItem = index;
	pMarketView->bActive = true;
	pMarketView->m_eType = pMarketView->vtListView;

	GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rect);
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);

	pMarketView->MKListView.Create(WS_CHILD | WS_VISIBLE|WS_BORDER|LVS_REPORT|LVS_OWNERDRAWFIXED, rect, this, pMarketView->BoxID);


	pMarketView->MKListView.ModifyStyle(0,LVS_SINGLESEL|LVS_REPORT);
	pMarketView->MKListView.ModifyStyle(LVS_SINGLESEL|LVS_LIST|LVS_ICON|LVS_SMALLICON|LVS_OWNERDRAWFIXED ,LVS_REPORT); 
//    pMarketView->MKListView.SetExtendedStyle(pMarketView->MKListView.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES |LVS_EX_CHECKBOXES |LVS_EDITLABELS ); 
    pMarketView->MKListView.SetExtendedStyle(pMarketView->MKListView.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES  ); 
	pMarketView->MKListView.InsertColumn(0, _T("合约"),LVCFMT_LEFT, 150);
	pMarketView->MKListView.InsertColumn(1, _T("价格"),LVCFMT_LEFT, 150);
	pMarketView->MKListView.InsertColumn(2, _T("涨跌"),LVCFMT_LEFT, 150);
	pMarketView->MKListView.InsertColumn(3, _T("溢价"),LVCFMT_LEFT, 150);
	pMarketView->MKListView.InsertColumn(4, _T("偏差"),LVCFMT_LEFT, 150);

	strncpy_s(pMarketView->MKListView.m_InstrumentGroup,"m",1);
	strncpy_s(pMarketView->MKListView.m_YearMonth,"1709",4);

	 m_lstMarketView.AddTail(pMarketView);


	newitem.mask = TCIF_TEXT|TCIF_IMAGE;;
	newitem.pszText = const_cast<LPTSTR>((LPCTSTR)pMarketView->Title);
	newitem.iImage = 0;
	m_marketview_tab.InsertItem(m_marketview_tab.GetItemCount(), &newitem);

    pMarketView->MKListView.ShowWindow(SW_SHOW);

//  ===========  当月期权
	pMarketView = new CMarketView;
	index = m_marketview_tab.GetItemCount();
    pMarketView->Title = _T("白糖期权");


	pMarketView->BoxID = IDC_MARKETVIEW_BOX + index + 1;
	pMarketView->PaneItem = index;
	pMarketView->bActive = true;
	pMarketView->m_eType = pMarketView->vtListView;

	GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rect);
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);

	pMarketView->MKListView.Create(WS_CHILD | WS_VISIBLE|WS_BORDER|LVS_REPORT|LVS_OWNERDRAWFIXED, rect, this, pMarketView->BoxID);


	pMarketView->MKListView.ModifyStyle(0,LVS_SINGLESEL|LVS_REPORT);
	pMarketView->MKListView.ModifyStyle(LVS_SINGLESEL|LVS_LIST|LVS_ICON|LVS_SMALLICON|LVS_OWNERDRAWFIXED ,LVS_REPORT); 
//    pMarketView->MKListView.SetExtendedStyle(pMarketView->MKListView.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES |LVS_EX_CHECKBOXES |LVS_EDITLABELS ); 
    pMarketView->MKListView.SetExtendedStyle(pMarketView->MKListView.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES  ); 
	pMarketView->MKListView.InsertColumn(0, _T("合约"),LVCFMT_LEFT, 150);
	pMarketView->MKListView.InsertColumn(1, _T("价格"),LVCFMT_LEFT, 150);
	pMarketView->MKListView.InsertColumn(2, _T("涨跌"),LVCFMT_LEFT, 150);
	pMarketView->MKListView.InsertColumn(3, _T("溢价"),LVCFMT_LEFT, 150);
	pMarketView->MKListView.InsertColumn(4, _T("偏差"),LVCFMT_LEFT, 150);

	strncpy_s(pMarketView->MKListView.m_InstrumentGroup,"SR",2);
	strncpy_s(pMarketView->MKListView.m_YearMonth,"709",4);

	 m_lstMarketView.AddTail(pMarketView);


	newitem.mask = TCIF_TEXT|TCIF_IMAGE;;
	newitem.pszText = const_cast<LPTSTR>((LPCTSTR)pMarketView->Title);
	newitem.iImage = 0;
	m_marketview_tab.InsertItem(m_marketview_tab.GetItemCount(), &newitem);

    pMarketView->MKListView.ShowWindow(SW_HIDE);

//  ===========
	pMarketView = new CMarketView;
	index = m_marketview_tab.GetItemCount();
    pMarketView->Title = _T("商品");

	pMarketView->BoxID = IDC_MARKETVIEW_BOX + index + 1;
	pMarketView->PaneItem = index;
	pMarketView->bActive = false;
	pMarketView->m_eType = pMarketView->vtListView;

	GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rect);
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);

	pMarketView->MKListView.Create(WS_CHILD | WS_VISIBLE|WS_BORDER|LVS_REPORT|LVS_OWNERDRAWFIXED, rect, this, pMarketView->BoxID);


	pMarketView->MKListView.ModifyStyle(0,LVS_SINGLESEL|LVS_REPORT);
	pMarketView->MKListView.ModifyStyle(LVS_SINGLESEL|LVS_LIST|LVS_ICON|LVS_SMALLICON|LVS_OWNERDRAWFIXED ,LVS_REPORT); 
//    pMarketView->MKListView.SetExtendedStyle(pMarketView->MKListView.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES |LVS_EX_CHECKBOXES |LVS_EDITLABELS ); 
    pMarketView->MKListView.SetExtendedStyle(pMarketView->MKListView.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES  ); 
	pMarketView->MKListView.InsertColumn(0, _T("合约"),LVCFMT_LEFT, 80);
	pMarketView->MKListView.InsertColumn(1, _T("价格"),LVCFMT_LEFT, 120);
	pMarketView->MKListView.InsertColumn(2, _T("涨跌"),LVCFMT_LEFT, 120);
	pMarketView->MKListView.InsertColumn(3, _T("涨跌价差"),LVCFMT_LEFT, 120);
	pMarketView->MKListView.InsertColumn(4, _T("操作建议"),LVCFMT_LEFT, 150);

	strncpy_s(pMarketView->MKListView.m_InstrumentGroup,"m",1);
	strncpy_s(pMarketView->MKListView.m_YearMonth,"1709",4);

	 m_lstMarketView.AddTail(pMarketView);


	newitem.mask = TCIF_TEXT|TCIF_IMAGE;;
	newitem.pszText = const_cast<LPTSTR>((LPCTSTR)pMarketView->Title);
	newitem.iImage = 0;
	m_marketview_tab.InsertItem(m_marketview_tab.GetItemCount(), &newitem);

    pMarketView->MKListView.ShowWindow(SW_HIDE);

//  ===========

	pMarketView = new CMarketView;
	index = m_marketview_tab.GetItemCount();
    pMarketView->Title = _T("国债");

	pMarketView->BoxID = IDC_MARKETVIEW_BOX + index + 1;
	pMarketView->PaneItem = index;
	pMarketView->bActive = false;
	pMarketView->m_eType = pMarketView->vtListView;

	GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rect);
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);

	pMarketView->MKListView.Create(WS_CHILD | WS_VISIBLE|WS_BORDER|LVS_REPORT|LVS_OWNERDRAWFIXED, rect, this, pMarketView->BoxID);


	pMarketView->MKListView.ModifyStyle(0,LVS_SINGLESEL|LVS_REPORT);
	pMarketView->MKListView.ModifyStyle(LVS_SINGLESEL|LVS_LIST|LVS_ICON|LVS_SMALLICON|LVS_OWNERDRAWFIXED ,LVS_REPORT); 
//    pMarketView->MKListView.SetExtendedStyle(pMarketView->MKListView.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES |LVS_EX_CHECKBOXES |LVS_EDITLABELS ); 
    pMarketView->MKListView.SetExtendedStyle(pMarketView->MKListView.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES  ); 
	pMarketView->MKListView.InsertColumn(0, _T("合约"),LVCFMT_LEFT, 80);
	pMarketView->MKListView.InsertColumn(1, _T("价格"),LVCFMT_LEFT, 120);
	pMarketView->MKListView.InsertColumn(2, _T("涨跌"),LVCFMT_LEFT, 120);
	pMarketView->MKListView.InsertColumn(3, _T("涨跌价差"),LVCFMT_LEFT, 120);
	pMarketView->MKListView.InsertColumn(4, _T("操作建议"),LVCFMT_LEFT, 150);

	strncpy_s(pMarketView->MKListView.m_InstrumentGroup,"TG",2);
	strncpy_s(pMarketView->MKListView.m_YearMonth,"1706",4);

	 m_lstMarketView.AddTail(pMarketView);


	newitem.mask = TCIF_TEXT|TCIF_IMAGE;;
	newitem.pszText = const_cast<LPTSTR>((LPCTSTR)pMarketView->Title);
	newitem.iImage = 0;
	m_marketview_tab.InsertItem(m_marketview_tab.GetItemCount(), &newitem);

    pMarketView->MKListView.ShowWindow(SW_HIDE);

//  ===========



	pMarketView = new CMarketView;

	index = m_marketview_tab.GetItemCount();
    pMarketView->Title = _T("信息");

	pMarketView->BoxID = IDC_MARKETVIEW_BOX + index + 1;
	pMarketView->PaneItem = index;
	pMarketView->bActive = false;
	pMarketView->m_eType = pMarketView->vtInfoView;

	GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rect);
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);

//	pMarketView->InfoView.Create(WS_CHILD | WS_VISIBLE |  ES_READONLY ,rect, this,pMarketView->BoxID);
	pMarketView->InfoView.Create(WS_CHILD | WS_VISIBLE|WS_BORDER |WS_VSCROLL|ES_AUTOVSCROLL|   ES_MULTILINE | ES_WANTRETURN  | ES_READONLY  ,rect, this,pMarketView->BoxID);


//	pMarketView->InfoView.ModifyStyleEx(0, WS_EX_STATICEDGE, SWP_FRAMECHANGED);
	 m_lstMarketView.AddTail(pMarketView);


	newitem.mask = TCIF_TEXT|TCIF_IMAGE;;
	newitem.pszText = const_cast<LPTSTR>((LPCTSTR)pMarketView->Title);
	newitem.iImage = 0;
	m_marketview_tab.InsertItem(m_marketview_tab.GetItemCount(), &newitem);

//	pMarketView->InfoView.SetSel(1,1);
//	pMarketView->InfoView.ReplaceSel(_T("Hello world\r"));

    pMarketView->InfoView.ShowWindow(SW_HIDE);

//  ===========


	pMarketView = new CMarketView;

	index = m_marketview_tab.GetItemCount();
    pMarketView->Title = _T("ETF期权");

	pMarketView->BoxID = IDC_MARKETVIEW_BOX + index + 1;
	pMarketView->PaneItem = index;
	pMarketView->bActive = false;
	pMarketView->m_eType = pMarketView->vtStockListView;

	GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rect);
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);


	pMarketView->StockMKListView.Create(WS_CHILD | WS_VISIBLE|WS_BORDER|LVS_REPORT|LVS_OWNERDRAWFIXED, rect, this, pMarketView->BoxID);


	pMarketView->StockMKListView.ModifyStyle(0,LVS_SINGLESEL|LVS_REPORT);
	pMarketView->StockMKListView.ModifyStyle(LVS_SINGLESEL|LVS_LIST|LVS_ICON|LVS_SMALLICON|LVS_OWNERDRAWFIXED ,LVS_REPORT); 
//    pMarketView->MKListView.SetExtendedStyle(pMarketView->MKListView.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES |LVS_EX_CHECKBOXES |LVS_EDITLABELS ); 
    pMarketView->StockMKListView.SetExtendedStyle(pMarketView->StockMKListView.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES  ); 
	pMarketView->StockMKListView.InsertColumn(0, _T("合约代码"),LVCFMT_LEFT, 80);
	pMarketView->StockMKListView.InsertColumn(1, _T("合约"),LVCFMT_LEFT, 150);
	pMarketView->StockMKListView.InsertColumn(2, _T("价格"),LVCFMT_LEFT, 120);
	pMarketView->StockMKListView.InsertColumn(3, _T("涨跌"),LVCFMT_LEFT, 120);
	pMarketView->StockMKListView.InsertColumn(4, _T("溢价"),LVCFMT_LEFT, 120);
	pMarketView->StockMKListView.InsertColumn(5, _T("偏差"),LVCFMT_LEFT, 120);
	pMarketView->StockMKListView.InsertColumn(6, _T("买一"),LVCFMT_LEFT, 120);
	pMarketView->StockMKListView.InsertColumn(7, _T("卖一"),LVCFMT_LEFT, 120);


	 m_lstMarketView.AddTail(pMarketView);


	newitem.mask = TCIF_TEXT|TCIF_IMAGE;;
	newitem.pszText = const_cast<LPTSTR>((LPCTSTR)pMarketView->Title);
	newitem.iImage = 0;
	m_marketview_tab.InsertItem(m_marketview_tab.GetItemCount(), &newitem);


    pMarketView->StockMKListView.ShowWindow(SW_HIDE);


}


// CmylistDlg 消息处理程序

BOOL CmylistDlg::OnInitDialog()
{
//	CDialog::OnInitDialog();
	CResizableDialog::OnInitDialog();

	// 设置此对话框的图标。当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	// TODO: 在此添加额外的初始化代码

	    // TODO: Add extra initialization here   

	LoadMarketView();

    CRect rect;   

	/*
	m_mylist.GetClientRect(&rect);   
  
    // 为列表视图控件添加全行选中和栅格风格   
    m_mylist.SetExtendedStyle(m_mylist.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);   
  
    // 为列表视图控件添加三列   
    m_mylist.InsertColumn(0, _T("语言"), LVCFMT_CENTER, rect.Width()/3, 0);   
    m_mylist.InsertColumn(1, _T("2012.02排名"), LVCFMT_CENTER, rect.Width()/3, 1);   
    m_mylist.InsertColumn(2, _T("2011.02排名"), LVCFMT_CENTER, rect.Width()/3, 2);   
  
    // 在列表视图控件中插入列表项，并设置列表子项文本   
    m_mylist.InsertItem(0, _T("Java"));   
    m_mylist.SetItemText(0, 1, _T("1"));   
    m_mylist.SetItemText(0, 2, _T("1"));   
    m_mylist.InsertItem(1, _T("C"));   
    m_mylist.SetItemText(1, 1, _T("2"));   
    m_mylist.SetItemText(1, 2, _T("2"));   
    m_mylist.InsertItem(2, _T("C#"));   
    m_mylist.SetItemText(2, 1, _T("3"));   
    m_mylist.SetItemText(2, 2, _T("6"));   
	*/

	GetDlgItem(IDC_POSITION_BOX)->GetWindowRect(rect);
	GetDlgItem(IDC_POSITION_BOX)->DestroyWindow();
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);
	 m_postion_list->Create(WS_CHILD | WS_VISIBLE|WS_BORDER|LVS_REPORT|LVS_OWNERDRAWFIXED, rect, this, IDC_POSITION_BOX);
	 m_postion_list->Init();


	GetDlgItem(IDC_ORDER_BOX)->GetWindowRect(rect);
	GetDlgItem(IDC_ORDER_BOX)->DestroyWindow();
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);
	 m_order_list->Create(WS_CHILD | WS_VISIBLE|WS_BORDER|LVS_REPORT|LVS_OWNERDRAWFIXED, rect, this, IDC_ORDER_BOX);
	 m_order_list->Init();

	 m_order_list->ShowWindow(SW_HIDE);
     m_postion_list->ShowWindow(SW_SHOW);
//	 m_postion_list->ShowWindow(SW_HIDE);
//	 m_order_list->ShowWindow(SW_SHOW);

	 TCITEM newitem;
	 CString name;

	 name = _T("持仓");
	 newitem.mask = TCIF_TEXT|TCIF_IMAGE;
	 newitem.pszText = const_cast<LPTSTR>((LPCTSTR)name);
	 newitem.iImage = 0;
	 m_trader_tab.InsertItem(m_trader_tab.GetItemCount(), &newitem);

	 name = _T("委托");
	 newitem.mask = TCIF_TEXT|TCIF_IMAGE;
	 newitem.pszText = const_cast<LPTSTR>((LPCTSTR)name);
	 newitem.iImage = 0;
	 m_trader_tab.InsertItem(m_trader_tab.GetItemCount(), &newitem);

	GetDlgItem(IDC_SPLITTER_POSITION)->GetWindowRect(rect);
	GetDlgItem(IDC_SPLITTER_POSITION)->DestroyWindow();
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);
	m_pos_wndSplitter.Create(WS_CHILD | WS_VISIBLE, rect, this, IDC_SPLITTER_POSITION);

	GetDlgItem(IDC_SPLITTER_ACCOUNT)->GetWindowRect(rect);
	GetDlgItem(IDC_SPLITTER_ACCOUNT)->DestroyWindow();
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);
	m_account_wndSplitter.Create(WS_CHILD | WS_VISIBLE, rect, this,IDC_SPLITTER_ACCOUNT);

	GetDlgItem(IDC_ACCOUNT_BOX)->GetWindowRect(rect);
	GetDlgItem(IDC_ACCOUNT_BOX)->DestroyWindow();
	::MapWindowPoints(NULL, m_hWnd, (LPPOINT)&rect, 2);
	 m_account_list->Create(WS_CHILD | WS_VISIBLE|WS_BORDER|LVS_REPORT|LVS_OWNERDRAWFIXED, rect, this, IDC_ACCOUNT_BOX);
	 m_account_list->Init();

	AfxBeginThread(DataProcThread, _T("Data Proc for future" )); 

	AfxBeginThread(TraderThread, _T("Trader" )); 

///!	AfxBeginThread(StockOptionThread, _T("StockOption" )); 

//	ShowWindow(SW_MAXIMIZE);
	ReattachAnchors();

	// allow any size
	ResetMinTrackSize();

	// enable transparent grip
	SetSizeGripBkMode(TRANSPARENT);

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CmylistDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();

	}
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CmylistDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

LRESULT  CmylistDlg::OnQueryPosition(WPARAM wParam, LPARAM lParam)
{
	SetRedraw(FALSE);
	m_postion_list->QueryPosition();
	
	//redraw
	SetRedraw(TRUE);
	Invalidate(FALSE);

	return TRUE;
}

LRESULT  CmylistDlg::OnRefreshPosition(WPARAM wParam, LPARAM lParam)
{
	struct CPosition_s *Position = NULL;

	Position = (struct CPosition_s *)lParam;
	SetRedraw(FALSE);
	if (Position != NULL )
	    m_postion_list->RefreshPosition(Position);
	
	//redraw
	SetRedraw(TRUE);
	Invalidate(FALSE);

	return TRUE;
}

LRESULT  CmylistDlg::OnQueryOrder(WPARAM wParam, LPARAM lParam)

{

	SetRedraw(FALSE);
	m_order_list->QueryOrder();

	//redraw
	SetRedraw(TRUE);
	Invalidate(FALSE);

	return TRUE;
}

LRESULT  CmylistDlg::OnQueryAccount(WPARAM wParam, LPARAM lParam)

{

	SetRedraw(FALSE);
	m_account_list->QueryAccountInfo();

	//redraw
	SetRedraw(TRUE);
	Invalidate(FALSE);

	return TRUE;
}

LRESULT  CmylistDlg::OnQueryMarketData(WPARAM wParam, LPARAM lParam)

{
	CMarketView* pMarketView;

	SetRedraw(FALSE);
	POSITION pos = m_lstMarketView.GetHeadPosition();
	while (pos != NULL){
	   pMarketView = m_lstMarketView.GetAt(pos);
	   if(pMarketView->bActive == true &&  pMarketView->m_eType == pMarketView->vtListView)
          pMarketView->MKListView.QueryMarketData();
	   m_lstMarketView.GetNext(pos);
	}

	//redraw
	SetRedraw(TRUE);
	Invalidate(FALSE);

	return TRUE;
}

LRESULT  CmylistDlg::OnDisplayInfo(WPARAM wParam, LPARAM lParam)
{
	TCHAR *info;

	CMarketView* pMarketView;
	SetRedraw(FALSE);

	info = (TCHAR *)lParam;

	POSITION pos = m_lstMarketView.GetHeadPosition();
	while (pos != NULL){
	   pMarketView = m_lstMarketView.GetAt(pos);
	   if( pMarketView->m_eType == pMarketView->vtInfoView ){
//		   pMarketView->InfoView.SetSel(0, -1);

		   pMarketView->InfoView.ReplaceSel(info);
	   }
	   m_lstMarketView.GetNext(pos);
	}

	//redraw
	SetRedraw(TRUE);
	Invalidate(FALSE);

	INT nText = _tcslen(info);
	INT content_len = WideCharToMultiByte(CP_ACP, 0, info, nText, 0, 0, 0, 0);
	char *content_buf = new char[content_len+1];
	memset(content_buf,0x0,content_len+1);
	WideCharToMultiByte(CP_ACP, 0, info, nText, content_buf, content_len+1, 0, 0);


	FILE *stream;
	char filename[20]= "transaction.log";
	fopen_s( &stream,filename, "a+" );
    fprintf(stream,content_buf);
	fclose(stream);

	delete content_buf;
	return TRUE;
}

LRESULT  CmylistDlg::OnQueryStockMarketData(WPARAM wParam, LPARAM lParam)

{
	CMarketView* pMarketView;

	SetRedraw(FALSE);
	POSITION pos = m_lstMarketView.GetHeadPosition();
	while (pos != NULL){
	   pMarketView = m_lstMarketView.GetAt(pos);
	   if(pMarketView->bActive == true &&  pMarketView->m_eType == pMarketView->vtStockListView)
          pMarketView->StockMKListView.QueryMarketData();
	   m_lstMarketView.GetNext(pos);
	}

	//redraw
	SetRedraw(TRUE);
	Invalidate(FALSE);

	return TRUE;
}

void CmylistDlg::OnSelTraderTab(NMHDR *pNMHDR, LRESULT *pResult)
{
	int cur_sel = m_trader_tab.GetCurSel();

	if (cur_sel == -1)
		return;

	if (cur_sel == 0)
	{

		m_order_list->ShowWindow(SW_HIDE);
		m_postion_list->ShowWindow(SW_SHOW);
		m_postion_list->Invalidate();
		m_trader_tab.HighlightItem(cur_sel, FALSE);
	}
	if (cur_sel == 1)
	{
		m_postion_list->ShowWindow(SW_HIDE);
		m_order_list->ShowWindow(SW_SHOW);
		m_order_list->Invalidate();
		m_trader_tab.HighlightItem(cur_sel, FALSE);
	}

	*pResult = 0;
}

void CmylistDlg::OnSelMarketViewTab(NMHDR *pNMHDR, LRESULT *pResult)
{
	int cur_sel = m_marketview_tab.GetCurSel();
	int i = 0;
		
	if (cur_sel == -1)
		return;

	CMarketView* pMarketView;

	POSITION pos = m_lstMarketView.GetHeadPosition();
	while (pos != NULL){
	   pMarketView = m_lstMarketView.GetAt(pos);
	   if( cur_sel == i &&  pMarketView->m_eType == pMarketView->vtListView){
		   pMarketView->bActive = true;
		   pMarketView->MKListView.ShowWindow(SW_SHOW);
		   pMarketView->MKListView.Invalidate();
	   }
	   else if ( cur_sel == i &&  pMarketView->m_eType == pMarketView->vtInfoView){
	      pMarketView->bActive = true;
		  pMarketView->InfoView.ShowWindow(SW_SHOW);
		  pMarketView->InfoView.Invalidate();
	   }
	   else if ( cur_sel == i &&  pMarketView->m_eType == pMarketView->vtStockListView){
	      pMarketView->bActive = true;
		  pMarketView->StockMKListView.ShowWindow(SW_SHOW);
		  pMarketView->StockMKListView.Invalidate();
	   }
	   else if ( cur_sel != i &&  pMarketView->m_eType == pMarketView->vtListView){
	      pMarketView->bActive = false;
		  pMarketView->MKListView.ShowWindow(SW_HIDE);
		  pMarketView->MKListView.Invalidate();
	   }
	   else if ( cur_sel != i &&  pMarketView->m_eType == pMarketView->vtInfoView){
	      pMarketView->bActive = false;
		  pMarketView->InfoView.ShowWindow(SW_HIDE);
		  pMarketView->InfoView.Invalidate();
	   }
	   else if ( cur_sel != i &&  pMarketView->m_eType == pMarketView->vtStockListView){
	      pMarketView->bActive = false;
		  pMarketView->StockMKListView.ShowWindow(SW_HIDE);
		  pMarketView->StockMKListView.Invalidate();
	   }
	   m_lstMarketView.GetNext(pos);
	   i ++;
	}

	m_marketview_tab.HighlightItem(cur_sel, FALSE);

	*pResult = 0;
}



void CmylistDlg::OnBnClickedManualorder()
{
	// TODO: 在此添加控件通知处理程序代码

	m_wndSubmitOrder = new CSubmitOrderDlg(NULL);
	m_wndSubmitOrder->DoModal();
}


LRESULT CmylistDlg::DefWindowProc(UINT message, WPARAM wParam, LPARAM lParam) 
{

	switch (message)
	{
		// arrange transferwindow layout

	case WM_PAINT:
		SetRedraw(FALSE);
		if (m_trader_tab)
		{
			CRect rcW;
			GetWindowRect(rcW);
			ScreenToClient(rcW);
			if (rcW.Height() > 0)
			{
				CRect rcpos;
				GetDlgItem(IDC_POSITION_BOX)->GetWindowRect(rcpos);
				ScreenToClient(rcpos);
				CRect rctab;
				GetDlgItem(IDC_TRADER_TAB)->GetWindowRect(rctab);
				ScreenToClient(rctab);
				rctab.top = (rctab.top - rctab.bottom)+rcpos.top;
				rctab.bottom = rcpos.top;
				m_trader_tab.MoveWindow(rctab, TRUE);
			}
		}

		if(m_pos_wndSplitter){
			CRect rcW;
			GetWindowRect(rcW);
			ScreenToClient(rcW);
			if (rcW.Height() > 0)
			{
				CRect rc;
				GetDlgItem(IDC_TRADER_TAB)->GetWindowRect(rc);
				ScreenToClient(rc);
				CRect rcspl;
				GetDlgItem(IDC_SPLITTER_POSITION)->GetWindowRect(rcspl);
				ScreenToClient(rcspl);
				rcspl.top = (rcspl.top - rcspl.bottom)+rc.top - 5;
				rcspl.bottom = rc.top - 5;
				m_pos_wndSplitter.MoveWindow(rcspl, TRUE);
			}
		}

		if(m_account_wndSplitter){
			CRect rcW;
			GetWindowRect(rcW);
			ScreenToClient(rcW);
			if (rcW.Width() > 0)
			{
				CRect rcmk;
				GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rcmk);
				ScreenToClient(rcmk);
				CRect rcspl;
				GetDlgItem(IDC_SPLITTER_ACCOUNT)->GetWindowRect(rcspl);
				ScreenToClient(rcspl);
				rcspl.left = rcmk.right+5;
				rcspl.right = rcmk.right+10;
				m_account_wndSplitter.MoveWindow(rcspl, TRUE);
			}
		}
		if(m_batchorder_button){
			CRect rcW;
			GetWindowRect(rcW);
			ScreenToClient(rcW);
			if (rcW.Height() > 0)
			{
				CRect rcmk;
				GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rcmk);
				ScreenToClient(rcmk);
				CRect rcbut;
				GetDlgItem(IDC_BATCHORDER)->GetWindowRect(rcbut);
				ScreenToClient(rcbut);
				rcbut.bottom = rcmk.bottom + 5 + ( rcbut.bottom - rcbut.top );
				rcbut.top = rcmk.bottom + 5;
				m_batchorder_button.MoveWindow(rcbut, TRUE);
			}
		}

		if(m_manualorder_button){
			CRect rcW;
			GetWindowRect(rcW);
			ScreenToClient(rcW);
			if (rcW.Height() > 0)
			{
				CRect rcmk;
				GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rcmk);
				ScreenToClient(rcmk);
				CRect rcbut;
				GetDlgItem(IDC_MANUALORDER)->GetWindowRect(rcbut);
				ScreenToClient(rcbut);
				rcbut.bottom = rcmk.bottom + 5 + ( rcbut.bottom - rcbut.top );
				rcbut.top = rcmk.bottom + 5;
				m_manualorder_button.MoveWindow(rcbut, TRUE);
			}
		}

		if( m_autotrader_button ){
			CRect rcW;
			GetWindowRect(rcW);
			ScreenToClient(rcW);
			if (rcW.Height() > 0)
			{
				CRect rcmk;
				GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rcmk);
				ScreenToClient(rcmk);
				CRect rcbut;
				GetDlgItem(IDC_AUTOTRADERID)->GetWindowRect(rcbut);
				ScreenToClient(rcbut);
				rcbut.bottom = rcmk.bottom + 5 + ( rcbut.bottom - rcbut.top );
				rcbut.top = rcmk.bottom + 5;
				m_autotrader_button.MoveWindow(rcbut, TRUE);
			}
		}
		if(m_closeall_button){
			CRect rcW;
			GetWindowRect(rcW);
			ScreenToClient(rcW);
			if (rcW.Height() > 0)
			{
				CRect rc;
				GetDlgItem(IDC_POSITION_BOX)->GetWindowRect(rc);
				ScreenToClient(rc);
				CRect rcbut;
				GetDlgItem(IDC_CLOSEALL)->GetWindowRect(rcbut);
				ScreenToClient(rcbut);
				rcbut.bottom = rc.bottom + 5 + ( rcbut.bottom - rcbut.top );
				rcbut.top = rc.bottom + 5;
				m_closeall_button.MoveWindow(rcbut, TRUE);
			}
		}
			//redraw
	    SetRedraw(TRUE);
	    Invalidate(FALSE);
		break;

	case WM_NOTIFY:
		if (wParam == IDC_SPLITTER_ACCOUNT)
		{ 
			SPC_NMHDR* pHdr = (SPC_NMHDR*)lParam;
			DoResize(pHdr->delta);
		}
		if (wParam == IDC_SPLITTER_POSITION)
		{ 
			SPC_NMHDR* pHdr = (SPC_NMHDR*)lParam;
			DoRehigh(pHdr->delta);
		}

	    break;



	case WM_COMMAND:
		break;

	case WM_WINDOWPOSCHANGED:
		{
			CRect rcW;
			GetWindowRect(rcW);
			ScreenToClient(rcW);
			if (m_account_wndSplitter && rcW.Width()>0)
				Invalidate();
			break;
		}
	
	case WM_SIZE:

		if (m_account_wndSplitter)
		{
			CRect rcWnd;
			GetWindowRect(rcWnd);
			ScreenToClient(rcWnd);
//			m_wndSplitter.SetRange(rc.left+SPLITTER_RANGE_MIN, rc.left+SPLITTER_RANGE_MAX);
	        m_account_wndSplitter.SetRange(rcWnd.left+500,rcWnd.right-100);
		}
		if (m_pos_wndSplitter)
		{
/*
			CRect rcpos;
			GetDlgItem(IDC_POSITION_BOX)->GetWindowRect(rcpos);
			ScreenToClient(rcpos);
			
			CRect rcspl;
			GetDlgItem(IDC_SPLITTER_POSITION)->GetWindowRect(rcspl);
			ScreenToClient(rcspl);
			rcspl.right = rcpos.right - 10;
			m_pos_wndSplitter.MoveWindow(rcspl, TRUE);
*/

			CRect rcWnd;
			GetWindowRect(rcWnd);
			ScreenToClient(rcWnd);
			m_pos_wndSplitter.SetRange(rcWnd.top+200,rcWnd.bottom-200); 
		}
		break;




	}

	return CResizableDialog::DefWindowProc(message, wParam, lParam);
}



void CmylistDlg::UpdateSplitterRange()
{
	CRect rcWnd;
	LONG splitpos;

	GetWindowRect(rcWnd);
	ScreenToClient(rcWnd);

	CRect rcDlgItem;

	m_pos_wndSplitter.SetRange(rcWnd.top+200,rcWnd.bottom-200); 
	m_account_wndSplitter.SetRange(rcWnd.left+500,rcWnd.right-100);

	GetDlgItem(IDC_MARKETVIEW_BOX)->GetWindowRect(rcDlgItem);
	ScreenToClient(rcDlgItem);

	splitpos = rcDlgItem.bottom + 30;
	cy_pos_splitter = (splitpos  * 100) / rcWnd.Height();

	splitpos = rcDlgItem.right + 10;
	cx_account_splitter = (splitpos  * 100) / rcWnd.Width();

}

void CmylistDlg::ReattachAnchors()
{

	UpdateSplitterRange();

	RemoveAnchor(IDC_MARKETVIEW_BOX);
	AddAnchor(IDC_MARKETVIEW_BOX,TOP_LEFT,CSize(cx_account_splitter, cy_pos_splitter));

	CMarketView* pMarketView;
	POSITION pos = m_lstMarketView.GetHeadPosition();
	while (pos != NULL){
	   pMarketView = m_lstMarketView.GetAt(pos);
	   RemoveAnchor(pMarketView->BoxID);
	   AddAnchor(pMarketView->BoxID,TOP_LEFT,CSize(cx_account_splitter, cy_pos_splitter));
	   m_lstMarketView.GetNext(pos);
	}
	
	RemoveAnchor(IDC_POSITION_BOX);
	RemoveAnchor(IDC_ORDER_BOX);

	AddAnchor(IDC_POSITION_BOX,CSize(0, cy_pos_splitter), CSize(cx_account_splitter, 100));
	AddAnchor(IDC_ORDER_BOX,CSize(0, cy_pos_splitter), CSize(cx_account_splitter, 100));


	RemoveAnchor(m_pos_wndSplitter);
	AddAnchor(m_pos_wndSplitter, CSize(0, cy_pos_splitter), CSize(cx_account_splitter, cy_pos_splitter));

	RemoveAnchor(m_account_wndSplitter);
	AddAnchor(m_account_wndSplitter, CSize(cx_account_splitter,0), BOTTOM_RIGHT);

	RemoveAnchor(IDC_ACCOUNT_BOX);
	AddAnchor(IDC_ACCOUNT_BOX, CSize(cx_account_splitter,0), BOTTOM_RIGHT);

	Invalidate();
	UpdateWindow();
}



void CmylistDlg::DoRehigh(int delta)
{

	CMarketView* pMarketView;
	POSITION pos = m_lstMarketView.GetHeadPosition();
	while (pos != NULL){
	   pMarketView = m_lstMarketView.GetAt(pos);
	   CSplitterControl::ChangeHeight( GetDlgItem(pMarketView->BoxID) , delta);
	   m_lstMarketView.GetNext(pos);
	}

	CSplitterControl::ChangeHeight( GetDlgItem(IDC_MARKETVIEW_BOX) , delta);

	CSplitterControl::ChangeHeight( GetDlgItem(IDC_POSITION_BOX) , -delta,CW_BOTTOMALIGN);
	CSplitterControl::ChangeHeight( GetDlgItem(IDC_ORDER_BOX) , -delta,CW_BOTTOMALIGN);
	
	ReattachAnchors();
}


void CmylistDlg::DoResize(int delta)
{

	CMarketView* pMarketView ;
	POSITION pos = m_lstMarketView.GetHeadPosition();
	while (pos != NULL){
	   pMarketView = m_lstMarketView.GetAt(pos);
//      CSplitterControl::ChangePos(GetDlgItem(pMarketView->BoxID), delta, 0)
	    CSplitterControl::ChangeWidth(GetDlgItem(pMarketView->BoxID), delta);
	   m_lstMarketView.GetNext(pos);
	}
	CSplitterControl::ChangeWidth( GetDlgItem(IDC_MARKETVIEW_BOX) , delta);

	CSplitterControl::ChangeWidth(GetDlgItem(IDC_POSITION_BOX), delta);
	CSplitterControl::ChangeWidth(GetDlgItem(IDC_ORDER_BOX), delta);

	CSplitterControl::ChangePos(GetDlgItem(IDC_ACCOUNT_BOX), -delta, 0);
	CSplitterControl::ChangeWidth(GetDlgItem(IDC_ACCOUNT_BOX), -delta);

	ReattachAnchors();
}


