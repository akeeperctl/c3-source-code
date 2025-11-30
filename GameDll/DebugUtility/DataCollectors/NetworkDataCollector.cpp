#include <StdAfx.h>
#include "NetworkDataCollector.h"

#if ENABLE_RELEASE_DEBUG_INFO_SCREEN
#include "ICryLobby.h"
#include "ICrysis3Lobby.h"
#include "Network/Lobby/GameLobbyManager.h"
#include "Network/Lobby/GameBrowser.h"
#include "HUD/HUDUtils.h"
#include "Network/Lobby/GameLobbyData.h"

void CNetworkDataCollector::Init()
{

}

const bool CNetworkDataCollector::Enabled() const
{
	return true; 
}

void CNetworkDataCollector::GetCollectedData(TTextBuffer& buffer)
{

	ICryLobbyService *pOnlineService = gEnv->pLobby->GetLobbyService(eCLS_Online);
	ICrysis3Lobby *pC3Lobby = pOnlineService ? pOnlineService->GetCrysis3Lobby() : NULL;

	if(pC3Lobby)
	{
		buffer.append("[---- USER ----]");
		buffer.append("\n");

		// USER DETAILS 
		buffer.append("[Persona Name] ");
		const char* pName = pC3Lobby->GetCurrentPersonaName();
		if( pName )
		{
			buffer.append(pName);
		}
		else
		{
			buffer.append("No Local Persona");
		}
		buffer.append("\n");

		buffer.append("[User Id] ");
		CryUserID localUserId = pC3Lobby->GetCurrentUser(); 
		if(localUserId.get())
		{
			CryFixedStringT<CRYLOBBY_USER_GUID_STRING_LENGTH> uidString;
			uidString = localUserId.get()->GetGUIDAsString(); 
			buffer.append(uidString); 
		}
		else
		{
			buffer.append("No CryUser signed in"); 
		}
		buffer.append("\n");

		// ONLINE STATE 
		const char* pOnlineStateStr = "unknown";
		unsigned int localUserIndex = g_pGame->GetExclusiveControllerDeviceIndex();
		CGameLobbyManager* pLobbyManager = g_pGame->GetGameLobbyManager();
		if(pLobbyManager)
		{
			switch(pLobbyManager->GetOnlineState( localUserIndex ))
			{
			case	eOS_Unknown:		pOnlineStateStr = "eOS_Unknown";
				break;																 
			case	eOS_SignedOut:	pOnlineStateStr = "eOS_SignedOut";
				break;																 
			case	eOS_SigningIn:	pOnlineStateStr = "eOS_SigningIn";
				break;																
			case	eOS_SignedIn:		pOnlineStateStr = "eOS_SignedIn";
				break;
			}
		}

		buffer.append("[Online state] ");
		buffer.append(pOnlineStateStr);
		buffer.append("\n");
		
		// NAT 
		CGameBrowser* pGameBrowser = g_pGame->GetGameBrowser(); 
		if (pGameBrowser)
		{
			const char* pNatString = pGameBrowser->GetNatTypeString(); 
			if(pNatString && pNatString[0])
			{
				buffer.append("[");
				buffer.append(CHUDUtils::LocalizeString(pNatString));
				buffer.append("]");
				buffer.append("\n");
			}
		}

		// Protocol version
		const uint32 protocol = GameLobbyData::GetVersion();
		buffer.append("[Game protocol version]");
		CryFixedStringT<32> tempStr;
		tempStr.Format(" %d ", protocol); 
		buffer.append(tempStr.c_str()); 
		tempStr.Format(" %x ", protocol); 
		buffer.append(tempStr.c_str()); 
		buffer.append("\n");

		// Blaze Specific
		pC3Lobby->GetStateInfo(buffer); 

		// ERROR CODES
		buffer.append("\n");
		buffer.append("[---- ERROR HISTORY ----]");
		buffer.append("\n");
		SErrorInfo errorInfos[5]; 
		int numErrors = 0; 
		pC3Lobby->GetLast5ErrorInfos(errorInfos, numErrors); 
		for(int i = 0; i < numErrors; ++i)
		{
			int errorCode = errorInfos[i].m_errorCode; 
			tempStr.Format("[%s] - 0x%X - ", errorInfos[i].m_strError.c_str(), errorCode);
			buffer.append(tempStr.c_str());
			tempStr.clear(); 

			int diff = static_cast<int>(gEnv->pTimer->GetFrameStartTime().GetSeconds() - errorInfos[i].m_timeStampSecs); 
			if(diff >= 60)
			{
				tempStr.Format(" %d min %d sec ago", static_cast<int>(diff / 60), diff % 60);
			}
			else
			{
				tempStr.Format("%d sec ago", diff);
			}
			buffer.append(tempStr.c_str()); 
			buffer.append("\n");
		}
		if(numErrors == 0)
		{
			buffer.append(("NO RECORDED ERRORS"));
		}
		buffer.append("\n");
	}
}

CNetworkDataCollector::CNetworkDataCollector()
{

}

CNetworkDataCollector::~CNetworkDataCollector()
{

}

const char* CNetworkDataCollector::GetIdentifier() const
{
	return "NETWORK";
}

#endif // ENABLE_RELEASE_DEBUG_INFO_SCREEN
