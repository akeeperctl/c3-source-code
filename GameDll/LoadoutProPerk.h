#ifndef __LOADOUT_PRO_H__
#define __LOADOUT_PRO_H__

#include "BasePerk.h"

class CLoadoutProPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CLoadoutProPerk);

	CLoadoutProPerk();
	virtual ~CLoadoutProPerk();

	int ExtraAmmoProvided(IEntityClass* pAmmoClass);	
	bool ExtraItemProvided(IEntityClass* pItemClass);

protected:
	typedef std::vector<IEntityClass*> TAmmoClassVector;

	bool FindAmmo(IEntityClass* pAmmoClass);
	void Initialise();

private:
	TAmmoClassVector m_tierAmmo;
	IEntityClass* m_JAWClass;
	bool m_initialised;

};

#endif //__LOADOUT_PRO_H__
