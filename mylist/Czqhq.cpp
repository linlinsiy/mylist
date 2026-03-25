#include "stdafx.h"
#include "Czqhq.h"


Czqhq::Czqhq(void)
{
	m_bOpened = false;
}


Czqhq::~Czqhq(void)
{
}


void Czqhq::Open(void)
{
	int	port = 80;
	DWORD dwError;

	if( m_bOpened == true )
        return;

//	Create(0,SOCK_STREAM,FD_READ|FD_WRITE|FD_CLOSE|FD_CONNECT);
	Create(0,SOCK_STREAM,NULL);


	if (!Connect(_T("hq.sinajs.cn"),port)){
		dwError = GetLastError();
		return;
	}

	m_bOpened = true;

	int optVal;
    int optLen = sizeof(int);

 //   getsockopt(this, SOL_SOCKET, SO_RCVBUF, (char*)&optVal,  &optLen);
	GetSockOpt( SO_RCVBUF,(char*)&optVal,&optLen,SOL_SOCKET );
}

void Czqhq::OnReceive(int nErrorCode)
{
	// TODO: 在此添加专用代码和/或调用基类

	char buf[4096];
	memset(buf,0,sizeof(buf));
	int iLen = Receive(buf,sizeof(buf));
	int search_result_len;

	CSocket::OnReceive(nErrorCode);
}