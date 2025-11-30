#include "StdAfx.h"
#include "ToSDownloader.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "DownloadMgr.h"
#include "HUD/HUDUtils.h"

static const char *k_myCrysisToSResourceName="mycrysistos";

CMenuToSDownloader	*CMenuToSDownloader::s_single=NULL;

CMenuToSDownloader::CMenuToSDownloader() :
	m_currentToSSetting(eToS_Shipped),
	m_tosVersion(MYCRYSIS_TOS_VERSION)
{
	if (!s_single)
	{
		s_single=this;
	}
}

CMenuToSDownloader::~CMenuToSDownloader()
{
	RemoveListener();
	
	if (s_single==this)
	{
		s_single=NULL;
	}
}

void CMenuToSDownloader::AddListener()
{
	if (CDownloadableResourcePtr pRes=GetResource())
	{
		pRes->AddDataListener(this);
	}
}

void CMenuToSDownloader::RemoveListener()
{
	if (CDownloadableResourcePtr pRes=GetResource())
	{
		pRes->RemoveDataListener(this);
	}
}

CDownloadableResourcePtr CMenuToSDownloader::GetResource()
{
	CDownloadableResourcePtr		result;

	if (CDownloadMgr *pDL=g_pGame->GetDownloadMgr())
	{
		result=pDL->FindLocalizedResourceByName(k_myCrysisToSResourceName);

	}

	return result;
}

void CMenuToSDownloader::Announce(IFlashPlayer *pInPlayer)
{
	if (pInPlayer)
	{
		pInPlayer->Advance(0.0f);
	}

	AddListener();
	SetMyCrysisToS();
}

void CMenuToSDownloader::Close()
{
	if (CDownloadMgr *pMgr=g_pGame->GetDownloadMgr())
	{
		pMgr->PurgeLocalizedResourceByName(k_myCrysisToSResourceName);			// no point in having this text hanging around in memory
	}
	RemoveListener();
}

void CMenuToSDownloader::DataDownloaded(
	CDownloadableResourcePtr		inResource)
{
	SetMyCrysisToS();
}

void CMenuToSDownloader::DataFailedToDownload(
	CDownloadableResourcePtr		inResource)
{
	SetMyCrysisToS();
}

void CMenuToSDownloader::SetMyCrysisToS()
{
	CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu();
	IFlashPlayer	 *pFlashPlayer = pFlashMenu ? pFlashMenu->GetFlash() : NULL;

	if (pFlashPlayer)
	{
		EToSSettings			setTo=eToS_Shipped;
		char							*pDownloadedData=NULL;
		int								downloadedDataLen=0;

		if (CDownloadableResourcePtr pRes=GetResource())
		{
			const int bufferSize = 200*1024;	// Support up to 200 kb uncompressed
			pDownloadedData = new char[bufferSize];
			if (pDownloadedData)
			{
				downloadedDataLen = bufferSize;
				CDownloadableResource::TState			state=pRes->GetDecryptedData(pDownloadedData,&downloadedDataLen, NULL, 0, NULL, 0);
				if (state==CDownloadableResource::k_dataAvailable && downloadedDataLen > 0)
				{
					setTo=eToS_Downloaded;
					CryLog("setting MyCrysis ToS to downloaded txt");
				}
				else if (state&CDownloadableResource::k_callbackInProgressMask)
				{
					setTo=eToS_Downloading;
				}
				else
				{
					// failed or unknown state
					setTo=eToS_Shipped;
					CryLog("setting MyCrysis ToS to shipped, as download failed");
				}
			}
		}

		IFlashVariableObject *pSubScreen = NULL;
		FE_FLASHVAROBJ_REG( pFlashPlayer, FRONTEND_SUBSCREEN_PATH_NO_POSTFIX, pSubScreen );

		switch (setTo)
		{
			case eToS_Downloading:
				{
					pSubScreen->SetMember("TOSText",CHUDUtils::LocalizeString("@ui_downloading_tos"));
				}
				break;

			case eToS_Downloaded:
				{
					char *pTextStart = pDownloadedData;
					// if downloaded data starts with a 'VERSION' tag, then extra the version of the ToS from it and then skip the tag
					if (strncmp(pDownloadedData,"VERSION ",8)==0)
					{
						char					*pEnd=pTextStart+downloadedDataLen;
						char					*pPostNum=NULL;

						m_tosVersion=strtol(pTextStart+8,&pPostNum,10);
						if (pPostNum>=pTextStart && pPostNum<=pEnd)			// paranoia, not 100% certain of treatment of endPtr in error cases on different implementations of strtol
						{
							pTextStart=pPostNum;
						}
						while (pTextStart<pEnd && strchr(" \r\n\t",*pTextStart))			// skip to end of line to where ToS starts proper
						{
							pTextStart++;
						}
						downloadedDataLen=int(pEnd-pTextStart);
					}
					else
					{
						m_tosVersion=20+MYCRYSIS_TOS_VERSION;												// in the unlikely event that we deploy a ToS and forget to put the version number in, at least we'll be able to tell it was a downloaded ToS and not shipped one
					}

					string UberTOSString(pTextStart,downloadedDataLen);			// lame - duplicating str to get null termination on end. could rework download mgr to add it but this is only in front end so not worth the work
					pSubScreen->SetMember("TOSText", UberTOSString.c_str());
				}
				break;

			default:
			case eToS_Shipped:
				{
					wstring UberTOSString;
					UberTOSString.reserve(64*1024);

#if defined(XENON)
					const char *pFirstTOSString = "@ui_mycrysis_terms_of_service_xbox";
					const char *pNumberedTOSString = "@ui_mycrysis_terms_of_service_xbox_%d";
#elif defined(PS3)
					const char *pFirstTOSString = "@ui_mycrysis_terms_of_service_ps3";
					const char *pNumberedTOSString = "@ui_mycrysis_terms_of_service_ps3_%d";
#else
					const char *pFirstTOSString = "@ui_mycrysis_terms_of_service_pc";
					const char *pNumberedTOSString = "@ui_mycrysis_terms_of_service_pc_%d";
#endif

					// Because EA translator's databases can't handle uber long strings, the TOS has been split in the strings table.
					UberTOSString = CHUDUtils::LocalizeStringW(pFirstTOSString);

					wstring tempStr;
					tempStr.reserve(64*1024);

					CryFixedStringT<64> stringId;
					ILocalizationManager	*pLocMgr=GetISystem()->GetLocalizationManager();
					SLocalizedInfoGame		dontCare;

					for (int i = 2; i <= 100; ++ i)
					{
						stringId.Format(pNumberedTOSString, i);

						// check if string exists, then we don't need to keep code in sync with assets as ToS is updated
						if (pLocMgr->GetLocalizedInfoByKey(stringId.c_str()+1,dontCare))
						{
							tempStr = CHUDUtils::LocalizeStringW(stringId.c_str());
							UberTOSString += tempStr;
						}
						else
						{
							CryLog("Tos had %d strings",i-1);
							break;
						}
					}

					pSubScreen->SetMember("TOSText", UberTOSString.c_str());
				}
				break;
		}

		m_currentToSSetting=setTo;

		if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
		{
			if (IsAcceptButtonEnabled())
			{
				pPadButtonDisplay->AddTemporaryButton("confirm","@menu_nav_caption_accept_tos", true);
			}
			else
			{
				pPadButtonDisplay->AddTemporaryButton("confirm","", true);
			}
		}

#if defined(WIN32)
		IFlashVariableObject		*pAcceptButton=NULL;
		FE_FLASHVAROBJ_REG(pFlashPlayer, FRONTEND_SUBSCREEN_PATH_SET("PCButtons.PCAcceptBtn"), pAcceptButton); 
		pAcceptButton->SetVisible(IsAcceptButtonEnabled());
		FE_FLASHOBJ_SAFERELEASE(pAcceptButton);
#endif

		FE_FLASHOBJ_SAFERELEASE(pSubScreen);

		SAFE_DELETE_ARRAY(pDownloadedData);
	}
}

