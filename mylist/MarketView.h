#include "MKListView.h"
#include "StockMKListView.h"

class CMarketView
{
public:

   CMKListView MKListView;
   CRichEditCtrl InfoView;
//   CEdit InfoView;
   CStockMKListView StockMKListView;
   CString Title;
   UINT BoxID;
   UINT PaneItem;
   bool bActive;
//  bool bNewView;
//  bool bExist;

   enum EType {
        vtListView = 1,
        vtInfoView = 2,
        vtStockListView = 3
   } m_eType;

};


typedef CTypedPtrList<CPtrList, CMarketView*> CMarketViewList;

