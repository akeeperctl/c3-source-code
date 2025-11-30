#ifndef __HUD_KILLCAM_H__
#define __HUD_KILLCAM_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/Objects/DogTagFlashObject.h"
#include "HUD/Objects/HUD_Notify_FanfareTeamMessage.h"
#include "BasePerk.h"

//////////////////////////////////////////////////////////////////////////

#define MAX_KILLCAM_PERKS 4

class CHUD_KillCam : public CHUDObject
{
private:
	typedef CHUDObject inherited;

public:
	CHUD_KillCam();
	virtual ~CHUD_KillCam();

	virtual void Update	(float frameTime);
	virtual void Draw	();
	virtual void Init();
	virtual void PreDelete();
	virtual void StateActivated( const bool active );

	virtual void OnHUDEvent( const SHUDEvent& event );

private:
	typedef CryFixedStringT<32> TDisplayString;
	typedef CryFixedWStringT<32> TDisplayWString;

	void UpdateKiller(EntityId killer, const CDogtag::STagInfo* pShowDogTag);
	void UpdateWeapon(const EntityId weaponId, const bool bStealthKill);
	void UpdateSuitMode(const SHUDEvent& event);
	void UpdatePerk(int slot, EPerks perk, CBasePerk::EPerkTier tier, const SPerkData* pPerkData);
	bool GetItemDisplayName(const IItem* pItem, TDisplayWString &sDisplayName);
	bool GetClassDisplayName(const IEntityClass* pClass, TDisplayWString &sDisplayName);
	void Snap3dHud();
	void RequestAdvance();

	IFlashVariableObject* m_voModeTitle;
	IFlashVariableObject* m_voPlayerName;

	IFlashVariableObject* m_voWeaponName;
	IFlashVariableObject* m_voWeaponIcon;
	IFlashVariableObject* m_voWeaponUpdate;

	IFlashVariableObject* m_voWeaponAttachmentName[3];
	IFlashVariableObject* m_voWeaponAttachmentIcon[3];
	IFlashVariableObject* m_voWeaponAttachmentUpdate[3];

	IFlashVariableObject* m_voSuitModeName;
	IFlashVariableObject* m_voSuitModeIcon;
	IFlashVariableObject* m_voSuitModeUpdate;

	IFlashVariableObject* m_voSuitModeTitle;
	IFlashVariableObject* m_voSuitModulesTitle;

	IFlashVariableObject* m_voPerkName[MAX_KILLCAM_PERKS];
	IFlashVariableObject* m_voPerkIcon[MAX_KILLCAM_PERKS];
	IFlashVariableObject* m_voPerkUpdate[MAX_KILLCAM_PERKS];

	std::auto_ptr<CDogTagFlashObject> m_dogTagsFlashVars;

	float m_frameAdvanceRemainder;
	int	 m_winningKillTeam;
	bool m_startPlayEventIsAwaitingUpdate;
	bool m_advance;
	bool m_highlights;
};


//////////////////////////////////////////////////////////////////////////

#endif

