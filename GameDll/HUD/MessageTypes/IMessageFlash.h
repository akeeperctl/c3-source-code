#ifndef ___HUD_IMESSAGEFLASH___
#define ___HUD_IMESSAGEFLASH___

//----------------------------------------------------------------------------------------------

#include "HUD/HUDDefines.h"

//----------------------------------------------------------------------------------------------

struct IHUDAsset;
struct IMessageData;

//----------------------------------------------------------------------------------------------

#include "HUD/HUDDefines.h"
#if ENABLE_HUD_EXTRA_DEBUG
#include "Utility/CryWatch.h"
#define MPMESSAGESDEBUG(...) { HUD_CRYDEBUGWATCH(hud_messages_debug, "MPMESSAGES", __VA_ARGS__ ); }
#else // ENABLE_HUD_EXTRA_DEBUG
#define MPMESSAGESDEBUG(...) {}
#endif // ENABLE_HUD_EXTRA_DEBUG

//----------------------------------------------------------------------------------------------

enum EHUDMessageType{
	eHMPM_Empty=0,
	eHMPM_XPNotify,
	eHMPM_PromotedMessage,
	eHMPM_SkillAssessment,
	eHMPM_Dogtag,
	eHMPM_Perk,
};

//----------------------------------------------------------------------------------------------

struct IMessageFlash
{
public : // Types
	typedef CryFixedStringT<16> TFixed16String;
	typedef CryFixedStringT<32> TFixed32String;

public : // Interface
	virtual ~IMessageFlash() {};

	virtual void Init(IHUDAsset* pAsset, const char* root) = 0;
	virtual void PreDelete() = 0;
	virtual void SetData(const IMessageData* messageData) = 0;
	virtual void UpdateFlash() = 0;
	virtual void Update(float frameTime) = 0;
	virtual void SetVisible(const bool show) = 0;

	virtual const EHUDMessageType GetType() const = 0;
};

//----------------------------------------------------------------------------------------------

#endif // ___HUD_IMESSAGEFLASH___
