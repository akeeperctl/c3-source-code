#include <StdAfx.h>
#include "FakeTagNameManager.h"
#include "Player.h"
#include "HUD/HUDEventWrapper.h"
#include "Network/Lobby/SessionNames.h"
#include "Network/Lobby/GameLobby.h"

CFakeTagNameManager::CFakeTagNameManager()
{

}

CFakeTagNameManager::~CFakeTagNameManager()
{

}

void CFakeTagNameManager::RegisterTagPointEntity( EntityId entityId )
{
	if(m_registeredTagPointEntities.size() < MAX_PLAYER_LIMIT)
	{
		if(std::find(m_registeredTagPointEntities.begin(), m_registeredTagPointEntities.end(), entityId) == m_registeredTagPointEntities.end())
		{
			m_registeredTagPointEntities.push_back(entityId); 
		}
	}
}

void CFakeTagNameManager::BindRemotePlayersToTagPointEntities()
{
	if(!m_registeredTagPointEntities.empty())
	{
		
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		const SSessionNames &sessionNames = pGameLobby->GetSessionNames();
		unsigned int numPlayers	= sessionNames.Size();
		CRY_ASSERT(!sessionNames.m_sessionNames.empty()); 

		uint32 tagPointIdx = 0; 
		for (unsigned int i = 1; i < numPlayers; ++i) // Start at 1 - zero is local player
		{
			const SSessionNames::SSessionName &sessionName = sessionNames.m_sessionNames[i];
			if(sessionName.m_userDataReceived)
			{
				// Get the next free tag point we have and use it to display this player's information
				EntityId tagPointEntityId = m_registeredTagPointEntities[tagPointIdx]; 

				SHUDEventWrapper::OnStartTrackFakePlayerTagname(tagPointEntityId, i );

				// prepare for next
				++tagPointIdx;
				if(tagPointIdx >= m_registeredTagPointEntities.size())
				{
					// No more tag points remain.. done as much as we can.
					return;
				}
			}
		}
	}
}

void CFakeTagNameManager::ClearRemotePlayerBindings()
{
		TTagPointEntityList::iterator iter = m_registeredTagPointEntities.begin();
		TTagPointEntityList::iterator endIter = m_registeredTagPointEntities.end();
		while(iter != endIter)
		{
			EntityId tagPointEntityId = *iter; 
			SHUDEventWrapper::OnStopTrackFakePlayerTagname(tagPointEntityId);
			++iter;
		}
}
