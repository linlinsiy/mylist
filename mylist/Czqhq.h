#pragma once
#include "afxsock.h"
#include <afxinet.h>

class Czqhq :
	public CSocket
{
public:
	Czqhq(void);
	~Czqhq(void);
	bool m_bOpened;

	void Open(void);
	
	virtual void OnReceive(int nErrorCode);
};

