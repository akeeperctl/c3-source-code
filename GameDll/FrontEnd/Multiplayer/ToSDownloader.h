#ifndef __MENUITEM_TOSDOWNLOADER___
#define __MENUITEM_TOSDOWNLOADER___

#include "FrontEnd/MenuData.h"
#include "DownloadMgr.h"

class CMenuToSDownloader : public CMenuObject, public IDataListener
{
public:

													CMenuToSDownloader();
	virtual									~CMenuToSDownloader();

	static CMenuToSDownloader	*Get()				{ return s_single; }
	int											GetToSVersion()	{ return m_tosVersion; }
	bool										IsAcceptButtonEnabled()		{ return m_currentToSSetting!=eToS_Downloading; } 

private:
	enum EToSSettings
	{
		eToS_Downloading,
		eToS_Shipped,
		eToS_Downloaded
	};

	static CMenuToSDownloader	*s_single;

	// CMenuObject
	virtual void							Announce(IFlashPlayer* pPlayer);
	virtual void							Close();
	// ~CMenuObject

	// IDataListener
	virtual void							DataDownloaded( CDownloadableResourcePtr inResource );
	virtual void							DataFailedToDownload( CDownloadableResourcePtr inResource );
	// ~IDataListener

	void											SetMyCrysisToS();
	void											AddListener();
	void											RemoveListener();
	CDownloadableResourcePtr	GetResource();

	EToSSettings							m_currentToSSetting;
	int												m_tosVersion;
};

#endif // __MENUITEM_TOSDOWNLOADER___
