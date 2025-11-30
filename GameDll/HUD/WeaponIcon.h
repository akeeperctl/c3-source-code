#ifndef __WEAPONICON_H__
#define __WEAPONICON_H__


//////////////////////////////////////////////////////////////////////////


struct IHUDAsset;
struct IFlashVariableObject;


class CWeaponIcon
{

public:

	CWeaponIcon();
	virtual ~CWeaponIcon();

	void Setup(IHUDAsset* pAsset, const char* path, const char* objectName);
	void Clear();
	void SetIcon(const char* icon, const float fAlpha = 100.0f, const char *pDefault="None");
	void SetIcon(const EntityId entityId, const float fAlpha = 100.0f, const char *pDefault="None");

private:
	void SetAlpha(const float fAlpha);

	IFlashVariableObject* m_object;
	IFlashVariableObject* m_icon;

};


//////////////////////////////////////////////////////////////////////////

#endif //__WEAPONICON_H__
