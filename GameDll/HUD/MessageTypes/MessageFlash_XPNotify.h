#ifndef ___HUD_XPNOTIFYFLASH___
#define ___HUD_XPNOTIFYFLASH___

//----------------------------------------------------------------------------------------------

#include "IMessageFlash.h"

//----------------------------------------------------------------------------------------------

struct IFlashVariableObject;

//----------------------------------------------------------------------------------------------

struct SMessageFlash_XPNotify : IMessageFlash
{
	SMessageFlash_XPNotify();
	virtual ~SMessageFlash_XPNotify(){};
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
	virtual void SetData(const IMessageData* messageData);
	virtual void UpdateFlash();
	virtual void Update(float frameTime);
	virtual void SetDataXP( const char* text, const int points );
	virtual void SetVisible(const bool show);
	virtual const EHUDMessageType GetType() const { return eHMPM_XPNotify; }

	void CopyData(const SMessageFlash_XPNotify *inFrom);

public :
	IFlashVariableObject* m_pMainMessage; // Text
	IFlashVariableObject* m_pSubMessage;  // Text
	IFlashVariableObject* m_pRoot;

	TFixed32String          m_title;
	TFixed16String       m_subMsg;
	int8									m_visible;
};

//----------------------------------------------------------------------------------------------

#endif // ___HUD_XPNOTIFYFLASH___
