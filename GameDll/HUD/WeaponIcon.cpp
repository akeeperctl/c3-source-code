#include "StdAfx.h"

#include "HUD/WeaponIcon.h"

#include "IFlashPlayer.h"
#include "Item.h"
#include "ItemSharedParams.h"

#include "HUD/HUD.h"
#include "HUD/HUDAsset.h"
#include "HUD/HUDDefines.h"


//////////////////////////////////////////////////////////////////////////


CWeaponIcon::CWeaponIcon()
: m_object(NULL)
, m_icon(NULL)
{
}



CWeaponIcon::~CWeaponIcon()
{
}



void CWeaponIcon::Setup(IHUDAsset* pAsset, const char* path, const char* objectName)
{
	HUD_FLASHVAROBJ_REG(pAsset, path, m_object);
	
	CryFixedStringT<64> iconPath;
	iconPath.Format("%s.%s.WeaponIcon", path, objectName);
	HUD_FLASHVAROBJ_REG(pAsset, iconPath.c_str(), m_icon);
}



void CWeaponIcon::Clear()
{
	HUD_FLASHOBJ_SAFERELEASE(m_object);
	HUD_FLASHOBJ_SAFERELEASE(m_icon);
}



void CWeaponIcon::SetIcon(const char* icon, const float fAlpha, const char *pDefault/*="None"*/)
{
	if(!m_icon)
		return;

	if (!m_object)
		return;

	m_icon->GotoAndStop(pDefault); // Some icons may not exist in flash, show nothing in this case (none - nothing, empty - no item icon)
	m_object->SetMember("WeaponIconClass", icon);
	m_icon->GotoAndStop(icon);

	SetAlpha(fAlpha);
}



void CWeaponIcon::SetIcon(const EntityId entityId, const float fAlpha, const char *pDefault/*="None"*/)
{
	CItem* pItem = static_cast<CItem*>(g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(entityId));
	if(!pItem)
		return;

	CryFixedStringT<64> className(pDefault);
	CryFixedStringT<64> attachmentCategory("");
	if(IEntity* pEntity = pItem->GetEntity())
	{
		className = pEntity->GetClass()->GetName();
	}

	const CItem::TAccessoryArray& accessories = pItem->GetAccessories();
	const int numAccessories = accessories.size();

	m_object->SetMember("AttachmentIconClass_scope", "None");
	m_object->SetMember("AttachmentIconClass_barrel", "None");
	m_object->SetMember("AttachmentIconClass_bottom", "None");

	for(int i = 0; i < numAccessories; i++)
	{
		const SAccessoryParams* accessoryParams = pItem->GetAccessoryParams(accessories[i].pClass);
		if(accessoryParams)
		{
			attachmentCategory.Format("AttachmentIconClass_%s", accessoryParams->category.c_str());
			m_object->SetMember(attachmentCategory.c_str(), accessories[i].pClass->GetName());
		}
	}

	m_object->SetMember("WeaponIconClass", className.c_str());
	m_icon->GotoAndStop(pDefault); // Some icons may not exist in flash, show nothing in this case (none - nothing, empty - no item icon)
	m_icon->GotoAndStop(className.c_str());
	m_icon->Invoke0("updateAttachements");
	
	SetAlpha(fAlpha);
}

void CWeaponIcon::SetAlpha(const float fAlpha)
{
	SFlashDisplayInfo displayInfo;
	displayInfo.SetAlpha(fAlpha);
	m_object->SetDisplayInfo(displayInfo);
}

//////////////////////////////////////////////////////////////////////////