#include "StdAfx.h"

#include "FrontEndAudio.h"
#include "IMusicSystem.h"
#include "TypeInfo_impl.h"
#include "Utility/CryWatch.h"
#include "Utility/DesignerWarning.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"

//////////////////////////////////////////////////////////////////////////

#if !defined(_RELEASE) && !defined(ORBIS)
	#define FRONTEND_AUDIO_DEBUG_LOG(...) \
		if(g_pGame->GetHUD()->GetCVars()->fea_debug >= 1) \
		{ \
			if(g_pGame->GetHUD()->GetCVars()->fea_debug >= 2) \
			{ \
				m_watches.push_back((string().Format("<FEA> " __VA_ARGS__)).c_str());\
			} \
			CryLogAlways((string().Format("<FEA> " __VA_ARGS__)).c_str()); \
		}
#else
	#define FRONTEND_AUDIO_DEBUG_LOG(...) (void)0
#endif


//////////////////////////////////////////////////////////////////////////

#define FRONTEND_AUDIO_INVALID_INDEX -1

static const char* s_audioSignalNames[ CFrontEndAudio::eFES_Last ] =
{
	"Start",
	"Confirm",
	"Cancel",
	"Move",
	"Ambient",
	"EnterMenu",
	"LeaveMenu",
	"EnterScreen", 
	"LeaveScreen",
};

#define FRONTEND_AUDIO_XML_SP "Libs/UI/Config/navigation_audio_singleplayer.xml"
#define FRONTEND_AUDIO_XML_MP "Libs/UI/Config/navigation_audio_multiplayer.xml"

CFrontEndAudio::CFrontEndAudio()
: m_soundListener(INVALID_ENTITYID)
, m_currentAudio(FRONTEND_AUDIO_INVALID_INDEX)
, m_overrideAudio(FRONTEND_AUDIO_INVALID_INDEX)
, m_overrideAudioRefCount(0)
, m_previousMenu(CFlashFrontEnd::eFlM_NotSpecified)
{
	InitGameType(gEnv->bMultiplayer, true);
}



CFrontEndAudio::~CFrontEndAudio()
{
}

void CFrontEndAudio::InitGameType(const bool multiplayer, const bool fromInit)
{
	FRONTEND_AUDIO_DEBUG_LOG("InitGameType %s", (multiplayer ? "Multiplayer" : "Singleplayer") );

	const char* filename = multiplayer ? FRONTEND_AUDIO_XML_MP : FRONTEND_AUDIO_XML_SP;

	XmlNodeRef xml = GetISystem()->LoadXmlFromFile( filename );

	memset(&m_menuSet, FRONTEND_AUDIO_INVALID_INDEX, sizeof(m_menuSet));
	m_sets.clear();

	int defaultAudio = FRONTEND_AUDIO_INVALID_INDEX;

	if(xml)
	{
		const int setCount = xml->getChildCount();

		for (int iSet = 0; iSet < setCount; ++iSet)
		{
			XmlNodeRef setNode = xml->getChild(iSet);

			SAudioSet audioSet;
			audioSet.m_name = setNode->getAttr("name");
		
			FRONTEND_AUDIO_DEBUG_LOG(" - audioSet name=%s i=%d", audioSet.m_name.c_str(), iSet);

			bool stopEnterScreenSignalOnLeave=false;
			if (setNode->getAttr("stopEnterScreenSignalOnLeave", stopEnterScreenSignalOnLeave))
			{
				audioSet.m_stopEnterSignalOnLeave = stopEnterScreenSignalOnLeave;
			}

			bool neverOverrideMe=false;
			if (setNode->getAttr("neverOverrideMe", neverOverrideMe))
			{
				audioSet.m_neverOverrideMe = neverOverrideMe;
			}

			bool isDefaultAudio = false;
			setNode->getAttr("default", isDefaultAudio);
			if(isDefaultAudio)
			{
				defaultAudio = iSet;
			}

			XmlNodeRef menus = setNode->findChild("Menus");
			if(menus)
			{
				const int menuCount = menus->getChildCount();

				for (int iMenu = 0; iMenu < menuCount; ++iMenu)
				{
					XmlNodeRef menuNode = menus->getChild(iMenu);

					const char* menuName = menuNode->getAttr("name");
					if(menuName != NULL && menuName[0])
					{
						CFlashFrontEnd::EFlashMenus menuIndex = CFlashFrontEnd::GetTypeByMenuName(menuName);

						DesignerWarning(menuIndex != CFlashFrontEnd::eFlM_NotSpecified, "Menu name %s unknown", menuName);
						DesignerWarning(m_menuSet[menuIndex] == FRONTEND_AUDIO_INVALID_INDEX, "Setting menu music for %s when it has already been set", menuName);

						m_menuSet[menuIndex] = iSet;
					}
				}
			}

			XmlNodeRef signals = setNode->findChild("Signals");
			if(signals)
			{
				for(int i = 0 ; i < eFES_Last; i++)
				{
					TAudioSignalID signal = INVALID_AUDIOSIGNAL_ID;

					XmlNodeRef signalNode = signals->findChild(s_audioSignalNames[i]);
					if(signalNode)
					{
						const char *signalName=signalNode->getAttr("signal");
						signal = g_pGame->GetGameAudio()->GetSignalID(signalName);

						FRONTEND_AUDIO_DEBUG_LOG(" --- audioSet %d - signal[%d (%s)] signalName=%s; isValid=%d", iSet, i, s_audioSignalNames[i], signalName, signal == INVALID_AUDIOSIGNAL_ID ? false : true );
					}

					audioSet.m_signals[i].SetSignal(signal);
				}
			}

			m_sets.push_back(audioSet);
		}
	}
	else
	{
		GameWarning("Unable to load %s", filename);
	}

	m_currentAudio = FRONTEND_AUDIO_INVALID_INDEX;	// this last set audio is now invalid  
	SetAudio(defaultAudio);

	if(!fromInit)
	{
		PlaySound(eFES_EnterMenu, true);
	}
}

void CFrontEndAudio::SetAudioOverrideFromScreen(const int audioIndex, const EFlashFrontEndScreens screen)
{
	FRONTEND_AUDIO_DEBUG_LOG("SetAudioOverrideFromScreen %s", CMenuScreen::GetScreenNameByType(screen));
	if(audioIndex != FRONTEND_AUDIO_INVALID_INDEX)
	{
		SetAudioOverride(audioIndex);
	}
}

void CFrontEndAudio::UnSetAudioOverride()
{
	FRONTEND_AUDIO_DEBUG_LOG("UnsetAudioOverride refCount from %d to %d", m_overrideAudioRefCount, m_overrideAudioRefCount-1);
	m_overrideAudioRefCount--;

	if (m_overrideAudioRefCount <= 0)
	{
		FRONTEND_AUDIO_DEBUG_LOG("UnsetAudioOverride refCount<=0 actually unsetting override from %s", m_overrideAudio == FRONTEND_AUDIO_INVALID_INDEX ? "FRONTEND_AUDIO_INVALID_INDEX" : m_sets[m_overrideAudio].m_name.c_str());

		CRY_ASSERT(m_overrideAudioRefCount == 0);
		m_overrideAudioRefCount=0;
		m_overrideAudio = FRONTEND_AUDIO_INVALID_INDEX;
	}
}

void CFrontEndAudio::SetAudioOverride(const int audioIndex)
{
	CRY_ASSERT(audioIndex != FRONTEND_AUDIO_INVALID_INDEX);
	FRONTEND_AUDIO_DEBUG_LOG("SetAudioOverride from %s to %s; refCount from %d to %d", m_overrideAudio == FRONTEND_AUDIO_INVALID_INDEX ? "FRONTEND_AUDIO_INVALID_INDEX" : m_sets[m_overrideAudio].m_name.c_str(), m_sets[audioIndex].m_name.c_str(), m_overrideAudioRefCount, m_overrideAudioRefCount+1);
	m_overrideAudio = audioIndex;

	m_overrideAudioRefCount++;
}

void CFrontEndAudio::SetAudioFromScreen(const int audioIndex, const EFlashFrontEndScreens screen)
{
	FRONTEND_AUDIO_DEBUG_LOG("SetAudioFromScreen %s", CMenuScreen::GetScreenNameByType(screen));
	if(audioIndex != FRONTEND_AUDIO_INVALID_INDEX)
	{
		SetAudio(audioIndex);
	}
}

void CFrontEndAudio::SetAudioFromMenu(const CFlashFrontEnd::EFlashMenus menu)
{
	FRONTEND_AUDIO_DEBUG_LOG("SetAudioFromMenu %s", CFlashFrontEnd::GetMenuNameByType(menu));
	if(m_menuSet[menu] != FRONTEND_AUDIO_INVALID_INDEX)
	{
		SetAudio(m_menuSet[menu]);
	}
}

void CFrontEndAudio::SetAudio(const int audioIndex)
{
	if(audioIndex != m_currentAudio)
	{
		FRONTEND_AUDIO_DEBUG_LOG("SetAudio from %s to %s", m_currentAudio == FRONTEND_AUDIO_INVALID_INDEX ? "FRONTEND_AUDIO_INVALID_INDEX" : m_sets[m_currentAudio].m_name.c_str(), audioIndex == FRONTEND_AUDIO_INVALID_INDEX ? "FRONTEND_AUDIO_INVALID_INDEX" : m_sets[audioIndex].m_name.c_str());

		m_currentAudio = audioIndex;
	}
}

int CFrontEndAudio::GetCurrentAudio()
{
	bool neverOverride=false;
	if(m_currentAudio != FRONTEND_AUDIO_INVALID_INDEX)
	{
		neverOverride=m_sets[m_currentAudio].m_neverOverrideMe;
	}

	if (!neverOverride)
	{
		if (m_overrideAudio != FRONTEND_AUDIO_INVALID_INDEX)
		{
			CRY_ASSERT(m_overrideAudioRefCount > 0);
			return m_overrideAudio;
		}
	}

	return m_currentAudio;
}

int CFrontEndAudio::GetAudioIndex(const char* name)
{
	if(name)
	{
		const int count = m_sets.size();
		for(int i = 0; i < count; i++)
		{
			if(strcmpi(name, m_sets[i].m_name) == 0)
			{
				return i;
			}
		}
	}

	return FRONTEND_AUDIO_INVALID_INDEX;
}


void CFrontEndAudio::EnterMenu(const bool gameRunning, const CFlashFrontEnd::EFlashMenus menu)
{
	/*if(!gameRunning && m_soundListener == INVALID_ENTITYID)
	{
		m_soundListener = gEnv->pAudioSystem->CreateListener();

		if (m_soundListener != INVALID_ENTITYID)
		{
			IAudioListener* const pListener = gEnv->pAudioSystem->GetListener(m_soundListener);

			if (pListener != NULL)
			{
				pListener->SetRecordLevel(1.0f);
				pListener->SetActive(true);
			}
		}
	}*/

	if(ShouldSetAudioFromMenu(menu) || gameRunning)
	{
		if(!gameRunning)
		{
			PlaySound(eFES_LeaveMenu, true );
		}

		SetAudioFromMenu(menu);

		PlaySound( eFES_EnterMenu, true );
	}
}

const bool CFrontEndAudio::ShouldSetAudioFromMenu(const CFlashFrontEnd::EFlashMenus menu)
{
	CRY_ASSERT(menu >= 0 && menu < CFlashFrontEnd::eFlM_Last);
	bool differentMenuSounds = (m_previousMenu != CFlashFrontEnd::eFlM_NotSpecified) ? (m_menuSet[menu] != m_menuSet[m_previousMenu]) : true;
	if (m_previousMenu == CFlashFrontEnd::eFlM_Showroom)
	{
		differentMenuSounds = true;
	}
	m_previousMenu = menu;
	return differentMenuSounds;
}

void CFrontEndAudio::LeaveMenu(const bool gameRunning, const bool wasSerializing)
{
	if(gameRunning && !wasSerializing)
	{
		PlaySound(eFES_LeaveMenu, true );
	}

	/*if(m_soundListener != INVALID_ENTITYID)
	{
		gEnv->pAudioSystem->RemoveListener(m_soundListener);
		m_soundListener = INVALID_ENTITYID;
	}*/
}



void CFrontEndAudio::PlaySound(const EFrontEndSound eSound, const bool bPlay)
{
	/*int currentAudio = GetCurrentAudio();
	if(currentAudio != FRONTEND_AUDIO_INVALID_INDEX)
	{
		CRY_ASSERT( eSound < eFES_Last );
		CRY_ASSERT( currentAudio >= 0 && currentAudio < (int)m_sets.size() );

		CAudioSignalPlayer& signal = m_sets[currentAudio].m_signals[eSound];

		if(signal.HasValidSignal())
		{
			FRONTEND_AUDIO_DEBUG_LOG("PlaySound %s - %d", m_sets[currentAudio].m_signals[eSound].GetSignalName(), bPlay);
			signal.Stop();

			if (bPlay)
			{
				signal.Play();
			}
		}
	}*/
}



bool CFrontEndAudio::HandleCommand(const char* sound)
{
	if (!sound || !sound[0])
		return false;

	TAudioSignalID signal = g_pGame->GetGameAudio()->GetSignalID(sound, false);
	if(signal != INVALID_AUDIOSIGNAL_ID)
	{
		int currentAudio = GetCurrentAudio();

		if(currentAudio != FRONTEND_AUDIO_INVALID_INDEX)
		{
			for(int i=0; i<eFES_Last; ++i)
			{
				if(m_sets[currentAudio].m_signals[i].GetSignalID() == signal)
				{
					PlaySound((EFrontEndSound)i, true);
					return true;
				}
			}
		}
	}
	return false;
}

void CFrontEndAudio::CleanupPlayingSounds()
{
	TAudioSetVector::iterator it = m_sets.begin();
	TAudioSetVector::iterator end = m_sets.end();
	for ( ; it != end; ++it )
	{
		for ( int i = 0; i < eFES_Last; ++i )
		{
			it->m_signals[i].Reset();
		}
	}
}

bool CFrontEndAudio::ShouldStopEnterScreenSignalOnLeave()
{
	bool result=false;

	int currentAudio = GetCurrentAudio();
	if (currentAudio != FRONTEND_AUDIO_INVALID_INDEX)
	{
		result = m_sets[currentAudio].m_stopEnterSignalOnLeave;
	}

	return result;
}

//////////////////////////////////////////////////////////////////////////

#if !defined(_RELEASE)
void CFrontEndAudio::DebugWatches()
{
	const int k_watchListSize = 7;

	while(m_watches.size() > k_watchListSize)
	{
		m_watches.pop_front();
	}

	if(g_pGame->GetHUD()->GetCVars()->fea_debug >= 2)
	{
		CryWatch("GetCurrentAudio()=%d (%s); m_currentAudio=%d (%s); m_overrideAudio=%d (%s)", GetCurrentAudio(), GetCurrentAudio() == FRONTEND_AUDIO_INVALID_INDEX ? "FRONTEND_AUDIO_INVALID_INDEX" : m_sets[GetCurrentAudio()].m_name.c_str(), m_currentAudio, m_currentAudio == FRONTEND_AUDIO_INVALID_INDEX ? "INVALID_INDEX" : m_sets[m_currentAudio].m_name.c_str(), m_overrideAudio, m_overrideAudio == FRONTEND_AUDIO_INVALID_INDEX ? "INVALID_INDEX" : m_sets[m_overrideAudio].m_name.c_str());
	}

	for(int i = 0; i < (int)m_watches.size(); i++)
	{
		CryWatch(m_watches[i].c_str());
	}
}
#endif

//////////////////////////////////////////////////////////////////////////
