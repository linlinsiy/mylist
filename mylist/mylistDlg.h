
// mylistDlg.h : 头文件
//

#pragma once
#include "afxcmn.h"
#include "PostionList.h"
#include "OrderList.h"
#include "AccountList.h"
#include "MarketView.h"
#include "ResizableDialog.h"
#include "SplitterControl.h"


class CSubmitOrderDlg;

// CmylistDlg 对话框
//class CmylistDlg : public CDialog
class CmylistDlg :	public CResizableDialog
{
// 构造
public:
	CmylistDlg(CWnd* pParent = NULL);	// 标准构造函数
	virtual ~CmylistDlg(void);
	void   ReattachAnchors();
	void   UpdateSplitterRange();
	void   DoRehigh(int delta);
	void   DoResize(int delta);

// 对话框数据
	enum { IDD = IDD_MYLIST_DIALOG };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持
	virtual LRESULT DefWindowProc(UINT message, WPARAM wParam, LPARAM lParam);


// 实现
protected:
	HICON m_hIcon;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
	afx_msg LRESULT OnQueryPosition(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnRefreshPosition(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnQueryOrder(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnQueryMarketData(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnDisplayInfo(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnQueryAccount(WPARAM wParam, LPARAM lParam);
	afx_msg LRESULT OnQueryStockMarketData(WPARAM wParam, LPARAM lParam);
	afx_msg void OnSelTraderTab(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnSelMarketViewTab(NMHDR *pNMHDR, LRESULT *pResult);

public:

//	CListCtrl m_mylist;
	CPostionList* m_postion_list;
	COrderList* m_order_list;
	CAccountList* m_account_list;

	CTabCtrl m_marketview_tab;
	CTabCtrl m_trader_tab;
	CButton  m_batchorder_button;
	CButton  m_manualorder_button;
	CButton  m_autotrader_button;
	CButton  m_closeall_button;
	CSplitterControl m_pos_wndSplitter;
	CSplitterControl m_account_wndSplitter;



	CTypedPtrList<CPtrList, CMarketView*> m_lstMarketView;

	CSubmitOrderDlg *m_wndSubmitOrder;
	void LoadMarketView();

//	afx_msg void OnLvnItemchangedMylist(NMHDR *pNMHDR, LRESULT *pResult);

	afx_msg void OnBnClickedManualorder();
	afx_msg void OnBnClickedButton1();
};
