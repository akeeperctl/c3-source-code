#include "StdAfx.h"
#include "LoadoutProPerk.h"

#include "TypeInfo_impl.h"

CLoadoutProPerk::CLoadoutProPerk()
{
	m_initialised = false;
	m_tierAmmo.clear();
	m_JAWClass = NULL;
}

CLoadoutProPerk::~CLoadoutProPerk()
{
	m_tierAmmo.clear();
}

void CLoadoutProPerk::Initialise()
{
	m_initialised = true;

	IEntityClassRegistry* pClassRegistry = gEnv->pEntitySystem->GetClassRegistry();

	const char* extraAmmoClassName[] = 
	{
		"explosivegrenade",
		"flashbang",
		"smokegrenade",
		"c4explosive"
	};

	const int extraAmmoClassCount = ARRAY_COUNT(extraAmmoClassName);

	m_tierAmmo.reserve(extraAmmoClassCount);
	for(int i = 0 ; i < extraAmmoClassCount; i++)
	{
		IEntityClass* pClass = pClassRegistry->FindClass(extraAmmoClassName[i]);
		if(pClass)
		{
			m_tierAmmo.push_back(pClass);
		}
		else
		{
			CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "Unable to find class %s", extraAmmoClassName[i]);
		}
	}

	m_JAWClass = pClassRegistry->FindClass("JAW");
}

int CLoadoutProPerk::ExtraAmmoProvided(IEntityClass* pAmmoClass)
{
	if(!m_initialised)
	{
		Initialise();
	}

	if(FindAmmo(pAmmoClass))
	{
		return 1;
	}
	
	return 0;
}

bool CLoadoutProPerk::ExtraItemProvided(IEntityClass* pItemClass)
{
	return m_JAWClass == pItemClass;
}

bool CLoadoutProPerk::FindAmmo(IEntityClass* pAmmoClass)
{
	int numInTier = m_tierAmmo.size();

	for (int i = 0; i < numInTier; i++)
	{
		if(m_tierAmmo[i] == pAmmoClass)
		{
			return true;
		}
	}

	return false;
}
