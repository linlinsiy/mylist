
// mylist.h : PROJECT_NAME 应用程序的主头文件
//

#pragma once

#ifndef __AFXWIN_H__
	#error "在包含此文件之前包含“stdafx.h”以生成 PCH 文件"
#endif

#include "resource.h"		// 主符号


// CmylistApp:
// 有关此类的实现，请参阅 mylist.cpp
//

class CmylistApp : public CWinApp
{
public:
	CmylistApp();
	void InitConfig();

// 重写
public:
	virtual BOOL InitInstance();
	UINT MessageThread(LPVOID pParam) ;


// 实现

	DECLARE_MESSAGE_MAP()
};

extern CmylistApp theApp;
