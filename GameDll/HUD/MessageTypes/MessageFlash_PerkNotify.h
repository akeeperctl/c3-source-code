#ifndef ___HUD_PERK_NOTIFY_FLASH___
#define ___HUD_PERK_NOTIFY_FLASH___

//----------------------------------------------------------------------------------------------

#include "IMessageFlash.h"
#include "PerkManager.h"

//----------------------------------------------------------------------------------------------

struct IFlashVariableObject;

//----------------------------------------------------------------------------------------------

struct SMessageFlash_PerkNotify : IMessageFlash
{
	SMessageFlash_PerkNotify();
	virtual ~SMessageFlash_PerkNotify();
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
	virtual void SetData(const IMessageData* messageData);
	virtual void UpdateFlash();
	virtual void Update(float frameTime);
	virtual void SetVisible(const bool show);
	virtual const EHUDMessageType GetType() const { return eHMPM_Perk; }
	void SetDataPerk( const EPerks inPerk );
	void CopyData(const SMessageFlash_PerkNotify *inFrom);

public :
	IFlashVariableObject* m_pRoot;	
	int8									m_visible;

	//		IFlashVariableObject* m_voMainPerk;
	IFlashVariableObject* m_voPerkLoader;
	IFlashVariableObject* m_voPerkNameText;

	TFixed32String					m_perkIDName;			// for selecting perk icon to display in flash
	TFixed32String					m_perkName;				// for displaying as text in flash
	int										m_perkTier;
};

//----------------------------------------------------------------------------------------------

#endif // ___HUD_PERK_NOTIFY_FLASH___
