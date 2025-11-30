/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2005.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: header for HUD_Serializer namespace - used for caching events to be sent to HUD during post-serialization,
	after it's reloaded and re-initialized

-------------------------------------------------------------------------
History:
- 10:11:2010: Created by Luciano Morpurgo

*************************************************************************/

#ifndef __HUD_SERIALIZER_H__
#define __HUD_SERIALIZER_H__


namespace HUD_Serializer
{
	struct SInteractionRequest
	{
		CryFixedStringT<64> message;
		CryFixedStringT<32> action;
		CryFixedStringT<32> actionMap;
		float duration;
		bool isGameRuleRequest;
	};

	typedef std::vector<SInteractionRequest> TInteractionRequestList;

	void AddInteractionRequest(const char* message, const char* action, const char* actionMap, const float duration, const bool isGameRuleRequest);
	void PreSerialize();
	void Serialize(TSerialize ser);
	void PostSerialize();
	
};

#endif