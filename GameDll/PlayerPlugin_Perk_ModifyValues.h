#ifndef __PLAYERPLUGIN_PERK_MODIFYVALUES_H__
#define __PLAYERPLUGIN_PERK_MODIFYVALUES_H__

#include "BasePerk.h"

class CPlayerPlugin_Perk_WeaponPro : public CBasePerk
{
	public:
	SET_PLAYER_PLUGIN_NAME(CPlayerPlugin_Perk_WeaponPro);

	private:
	void InformActiveHasChanged();
};

class CPlayerPlugin_Perk_Mobility : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CPlayerPlugin_Perk_Mobility);

private:
	void InformActiveHasChanged();
};

class CPlayerPlugin_Perk_PointFireEnhance : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CPlayerPlugin_Perk_PointFireEnhance);

private:
	void InformActiveHasChanged();
};

class CPlayerPlugin_Perk_RapidFire : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CPlayerPlugin_Perk_RapidFire);

private:
	void InformActiveHasChanged();
};

class CPlayerPlugin_Perk_AimEnhance : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CPlayerPlugin_Perk_AimEnhance);

private:
	void InformActiveHasChanged();
};

class CPlayerPlugin_Perk_HeavyWeaponPro : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CPlayerPlugin_Perk_HeavyWeaponPro);

private:
	void InformActiveHasChanged();
};

#endif	// __PLAYERPLUGIN_PERK_MODIFYVALUES_H__
