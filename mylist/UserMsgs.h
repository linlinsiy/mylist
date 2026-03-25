#pragma once

// ALL WM_USER messages are to be declared here *after* 'WM_FIRST_EMULE_USER_MSG'
enum EUserWndMessages
{
	// *) Do *NOT* place any message *before* WM_FIRST_EMULE_USER_MSG !!
	// *) Do *NOT* use any WM_USER messages in the range WM_USER - WM_USER+0x100 !!
	UM_FIRST_EMULE_USER_MSG = (WM_USER + 0x100 + 1),

	UM_QUERY_POSITION,
	UM_REFRESH_POSITION,
	UM_QUERY_ORDER,
	UM_REFRESH_ORDER,
	UM_QUERY_MARKETDATA,
	UM_REFRESH_MARKETDATA,
	UM_DISPLAY_INFO,
	UM_QUERY_ACCOUNT,
	UM_QUERY_STOCKMARKETDATA
};
