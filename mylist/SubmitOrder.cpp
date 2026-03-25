#include "stdafx.h"
#include "SubmitOrder.h"
#include "OptionTraderSpi.h"


extern CTypedPtrList<CPtrList, COrderReq*> g_OrderReq;
extern CRITICAL_SECTION g_csOrderReq;

BEGIN_MESSAGE_MAP(CSubmitOrderDlg, CDialogEx)
	ON_BN_CLICKED(IDC_SUBMITBUTTON, &CSubmitOrderDlg::OnBnClickedSubmitbutton)
//	ON_BN_CLICKED(IDC_RADIO1, &CSubmitOrderDlg::OnBnClickedRadio1)
//	ON_BN_CLICKED(IDC_RADIO2, &CSubmitOrderDlg::OnBnClickedRadio2)
//	ON_BN_CLICKED(IDC_RADIO3, &CSubmitOrderDlg::OnBnClickedRadio3)
END_MESSAGE_MAP()

CSubmitOrderDlg::CSubmitOrderDlg(CWnd* pParent /*=NULL*/)
	: CDialogEx(CSubmitOrderDlg::IDD, pParent)
{
}


CSubmitOrderDlg::~CSubmitOrderDlg(void)
{
}

void CSubmitOrderDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);

	DDX_Control(pDX, IDC_ORDER_TAB, m_order_tab);
	DDX_Text(pDX, IDC_InstrumentID, m_strInstrumentID);
	DDX_Text(pDX, IDC_PRICE,m_LimitPrice);
	DDX_Text(pDX, IDC_VOLUME,m_Volume);
	DDX_Radio(pDX, IDC_RADIO1,m_OperRadio);
	DDX_Radio(pDX, IDC_RADIO4,m_DirRadio);
}


BOOL CSubmitOrderDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	((CButton *)GetDlgItem(IDC_RADIO1))->SetCheck(TRUE);
    ((CButton *)GetDlgItem(IDC_RADIO2))->SetCheck(FALSE);
    ((CButton *)GetDlgItem(IDC_RADIO3))->SetCheck(FALSE);

    ((CButton *)GetDlgItem(IDC_RADIO4))->SetCheck(TRUE);
    ((CButton *)GetDlgItem(IDC_RADIO5))->SetCheck(FALSE);
	
	 m_OperRadio = 0;
	 m_DirRadio = 0;

	 TCITEM newitem;
	 CString name;

	 name = _T("IO1601");
	 newitem.mask = TCIF_TEXT|TCIF_IMAGE;
	 newitem.pszText = const_cast<LPTSTR>((LPCTSTR)name);
	 newitem.iImage = 0;
	 m_order_tab.InsertItem(m_order_tab.GetItemCount(), &newitem);

	 name = _T("IO1602");
	 newitem.mask = TCIF_TEXT|TCIF_IMAGE;
	 newitem.pszText = const_cast<LPTSTR>((LPCTSTR)name);
	 newitem.iImage = 0;
	 m_order_tab.InsertItem(m_order_tab.GetItemCount(), &newitem);

	 return TRUE;
}




void CSubmitOrderDlg::OnBnClickedSubmitbutton()
{
	// TODO: 在此添加控件通知处理程序代码
	COrderReq *pOrderReq;

	UpdateData(TRUE);

	INT len = WideCharToMultiByte(CP_UTF8,NULL, m_strInstrumentID,-1,0,0,0,0);
    
	memset(m_InstrumentID,0x0,31);
	WideCharToMultiByte(CP_UTF8, 0,  m_strInstrumentID, -1, m_InstrumentID, len+1, 0, 0);

	EnterCriticalSection(&g_csOrderReq);
	pOrderReq = new COrderReq ;
	strcpy_s(pOrderReq->InstrumentID, m_InstrumentID);
	pOrderReq->LimitPrice = m_LimitPrice;


	pOrderReq->TotalVolume  = m_Volume;
	pOrderReq->BatchVolume  =(int) m_Volume/3;

	if(m_OperRadio == 0)
	    pOrderReq->CombOffsetFlag[0] = THOST_FTDC_OF_Open;
	else if(m_OperRadio == 1)
		pOrderReq->CombOffsetFlag[0] = THOST_FTDC_OF_Close;
	else if(m_OperRadio == 2)
		pOrderReq->CombOffsetFlag[0] = THOST_FTDC_OF_CloseToday;

	if ( m_DirRadio == 0)
		pOrderReq->Direction = THOST_FTDC_D_Buy;
	else if( m_DirRadio == 1)
		 pOrderReq->Direction = THOST_FTDC_D_Sell;

	pOrderReq->AskPrice1 = 0;
	pOrderReq->AskVolume1 = 0;
	pOrderReq->BidPrice1 = 0;
	pOrderReq->BidVolume1 =  0;
	pOrderReq->TradedVolume = 0;
	pOrderReq->PairID = 0;

	pOrderReq->ElapsedTime = time(NULL);

	pOrderReq->OrderStatus = BatchOrderReady;
	memset(pOrderReq->OrderSysID, 0x0, 20);
	memset(pOrderReq->OrderRef, 0x0, 10);
	memset(pOrderReq->ExchangeID,0x0, 5);

	g_OrderReq.AddTail(pOrderReq);
    LeaveCriticalSection(&g_csOrderReq);

	UpdateData(FALSE);
}
/*

void CSubmitOrderDlg::OnBnClickedRadio1()
{
	// TODO: 在此添加控件通知处理程序代码
	m_OperRadio = 0;

}


void CSubmitOrderDlg::OnBnClickedRadio2()
{
	// TODO: 在此添加控件通知处理程序代码
	m_OperRadio = 1;

}


void CSubmitOrderDlg::OnBnClickedRadio3()
{
	// TODO: 在此添加控件通知处理程序代码
	m_OperRadio = 2;

}
*/