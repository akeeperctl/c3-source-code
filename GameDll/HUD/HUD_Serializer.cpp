/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2005.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: implementation of HUD_Serializer namespace functions

-------------------------------------------------------------------------
History:
- 10:11:2010: Created by Luciano Morpurgo

*************************************************************************/


#include "StdAfx.h"
#include "HUD_Serializer.h"
#include "HUDEventWrapper.h"
#include "HUD.h"
#include "HUDObjectManager.h"

HUD_Serializer::TInteractionRequestList s_InteractionRequests;

/////////////////////////////////////////////////////////////

void HUD_Serializer::PreSerialize()
{
	s_InteractionRequests.clear();
}

/////////////////////////////////////////////////////////////

void HUD_Serializer::AddInteractionRequest(const char* message, const char* action, const char* actionMap, float duration, bool isGameRuleRequest)
{
	SInteractionRequest newRequest;
	newRequest.action = action;
	newRequest.actionMap = actionMap;
	newRequest.message = message;
	newRequest.duration = duration;
	newRequest.isGameRuleRequest = isGameRuleRequest;

	s_InteractionRequests.push_back(newRequest);
}

/////////////////////////////////////////////////////////////

void HUD_Serializer::Serialize(TSerialize ser)
{
	const CHUD* pHud = g_pGame->GetHUD();
	assert(pHud);

	if(pHud && pHud->GetObjectManager())
		pHud->GetObjectManager()->Serialize(ser);

}

/////////////////////////////////////////////////////////////

void HUD_Serializer::PostSerialize()
{
	TInteractionRequestList::const_iterator itEnd = s_InteractionRequests.end();
	for(TInteractionRequestList::iterator it = s_InteractionRequests.begin(); it != itEnd; ++it)
	{
		SInteractionRequest& req = *it;
		SHUDEventWrapper::InteractionRequest(true,req.message, req.action, req.actionMap, req.duration, 
			req.isGameRuleRequest,false);
	}

	s_InteractionRequests.clear();
}