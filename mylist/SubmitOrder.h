#pragma once
#include "afxdialogex.h"
#include "resource.h"
#include "OptionTraderSpi.h"

class CSubmitOrderDlg : public CDialogEx
{
public:
	CSubmitOrderDlg(CWnd* pParent = NULL);	// 标准构造函数
	virtual ~CSubmitOrderDlg(void);

    enum { IDD = IDD_ORDER_DIALOG };

	
protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持
	virtual BOOL OnInitDialog();

//	DECLARE_MESSAGE_MAP()

public:
	CTabCtrl  m_order_tab;
	TThostFtdcInstrumentIDType m_InstrumentID;
	CString m_strInstrumentID;
	TThostFtdcPriceType	m_LimitPrice;
	TThostFtdcVolumeType	m_Volume;
	TThostFtdcDirectionType	m_Direction;
	int m_OperRadio;
	int m_DirRadio;
//	TThostFtdcCombOffsetFlagType m_CombOffsetFlag;

	DECLARE_MESSAGE_MAP()
	afx_msg void OnBnClickedSubmitbutton();
//	afx_msg void OnBnClickedRadio1();
//	afx_msg void OnBnClickedRadio2();
//	afx_msg void OnBnClickedRadio3();
};

