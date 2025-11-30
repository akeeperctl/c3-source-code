#include "StdAfx.h"
#include "HUD/Objects/HUD_CinematicScanning.h"

#include "HUD/Objects/CinematicScanningObject.h"

#include "GameXmlParamReader.h"

IMPLEMENT_TYPE(CHUD_CinematicScanning);


#if !defined(_RELEASE)
bool CHUD_CinematicScanning::s_reloadInfo = false;
#endif //!defined(_RELEASE)


//////////////////////////////////////////////////////////////////////////


CHUD_CinematicScanning::CHUD_CinematicScanning()
: m_dirty(eDF_None)
, m_pAsset(NULL)
{
	ReloadScanningObjectData();
}



CHUD_CinematicScanning::~CHUD_CinematicScanning()
{
	ClearScanningObjectData();
}



void CHUD_CinematicScanning::Init()
{
	IHUDAsset* pAsset = GetAsset("scanning");

	const size_t numObjects = m_objects.size();
	for(size_t i=0; i<numObjects; ++i)
	{
		m_objects[i]->InitFlash(pAsset);
	}

	m_pAsset = pAsset;
}



void CHUD_CinematicScanning::PreDelete()
{
	const size_t numObjects = m_objects.size();
	for(size_t i=0; i<numObjects; ++i)
	{
		m_objects[i]->ClearFlash();
	}

	m_pAsset = NULL;
}



void CHUD_CinematicScanning::StateActivated(const bool active)
{
	const bool isPlaying = IsPlaying();
	SetVisible(isPlaying && active);
}



void CHUD_CinematicScanning::OnHUDEvent(const SHUDEvent& event)
{
	switch(event.eventType)
	{
	case eHUDEvent_CinematicScanning:
		{
			const bool start = event.GetData(0).GetBool();
			const char* objectName = static_cast<const char*>(event.GetData(1).GetPtr());
			const EntityId source = (EntityId)event.GetData(2).GetInt();
			const float time = event.GetData(3).GetFloat();
			const Vec2 screenPos(event.GetData(4).GetFloat(), event.GetData(5).GetFloat());

			CCinematicScanningObject* pObject = GetScanningObjectByName(objectName);

			if(pObject)
			{
				if (start)
				{
					pObject->Start(source, screenPos, time);
					g_pGame->GetHUD()->SetCinematicScanningPlaying(true);
				}
				else
				{
					pObject->Stop();
					if (!IsPlaying())
					{
						g_pGame->GetHUD()->SetCinematicScanningPlaying(false);
					}
				}
			}
		}
		break;
	case eHUDEvent_OnLocalPlayerDeath:
	case eHUDEvent_OnHUDReload : // When dead, ensure cinematic hud is stopped, nolonger destroy / recreate whole hud
		{
			StopAll();
		}
		break;
	}
}
 


void CHUD_CinematicScanning::Update(float frameTime)
{
#if !defined(_RELEASE)
	if(s_reloadInfo==true)
	{
		ReloadScanningObjectData();
		s_reloadInfo = false;
	}
#endif //!defined(_RELEASE)

	const size_t numObjects = m_objects.size();
	for(size_t i=0; i<numObjects; ++i)
	{
		m_objects[i]->Update(frameTime);
	}

	m_dirty = eDF_None;
}



void CHUD_CinematicScanning::ReloadScanningObjectData()
{
	ClearScanningObjectData();
	const char* xmlPath = "libs/ui/config/scanning_objects.xml";
	XmlNodeRef xml = gEnv->pSystem->LoadXmlFromFile(xmlPath);
	if(!xml)
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "CHUD_CinematicScanning: Unable to load '%s'!", xmlPath);
		return;
	}

	CGameXmlParamReader reader(xml);

	const int objectCount = reader.GetUnfilteredChildCount();
	m_objects.reserve(objectCount);

	for (int i = 0; i < objectCount; ++i)
	{
		const XmlNodeRef childRef = reader.GetFilteredChildAt(i);
		if(childRef)
		{
			CCinematicScanningObject* pObject = new CCinematicScanningObject();
			if(pObject->InitXML(childRef))
			{
				if(m_pAsset)
				{
					pObject->InitFlash(m_pAsset);
				}
				m_objects.push_back(pObject);
			}
		}
	}
}



void CHUD_CinematicScanning::ClearScanningObjectData()
{
	const size_t numObjects = m_objects.size();
	for(size_t i=0; i<numObjects; ++i)
	{
		CCinematicScanningObject* pObject = m_objects[i];
		SAFE_DELETE(pObject);
	}
	stl::free_container(m_objects);

	g_pGame->GetHUD()->SetCinematicScanningPlaying(false);
}



void CHUD_CinematicScanning::StopAll()
{
	if (IsPlaying())
	{
		const size_t numObjects = m_objects.size();
		for(size_t i=0; i<numObjects; ++i)
		{
			m_objects[i]->Stop();
		}

		g_pGame->GetHUD()->SetCinematicScanningPlaying(false);
	}
}



bool CHUD_CinematicScanning::IsPlaying() const
{
	bool isPlaying = false;

	const size_t numObjects = m_objects.size();
	for(size_t i=0; i<numObjects; ++i)
	{
		if(m_objects[i]->IsPlaying())
		{
			isPlaying = true;
			break;
		}
	}

	return isPlaying;
}



CCinematicScanningObject* CHUD_CinematicScanning::GetScanningObjectByName(const char* objectName)
{
	if(objectName && objectName[0])
	{
		const size_t numObjects = m_objects.size();
		for(size_t i=0; i<numObjects; ++i)
		{
			CCinematicScanningObject* pObject = m_objects[i];
			if(!pObject->GetName().compare(objectName))
			{
				return pObject;
			}
		}
	}
	return NULL;
}



#if !defined(_RELEASE)
void CHUD_CinematicScanning::CmdReload(IConsoleCmdArgs *pArgs)
{
	s_reloadInfo = true;
}
void CHUD_CinematicScanning::RegisterReloadCmd()
{
	REGISTER_COMMAND("hud_cinematicScanning_reload", CmdReload, 0, "Reloads cinematic scanning objects information");
}

#endif //!defined(_RELEASE)

//////////////////////////////////////////////////////////////////////////
