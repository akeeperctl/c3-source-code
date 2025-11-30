
#include "StdAfx.h"
#include "FrontEnd/Multiplayer/PersistantStatsDebugScreen.h"
#include "PersistantStats.h"
#include "Network/Lobby/GameLobby.h"
#include "PlaylistManager.h"
#include "Utility/CryWatch.h"

#if PERSISTANTS_STATS_DEBUG_SCREEN

#define GET_PERSISTANT_DESCRIPTION(a,b,c) c,

const static char* s_intStatsDescriptions[EIPS_Max] = 
{
	IntPersistantStats(GET_PERSISTANT_DESCRIPTION)
};

const static char* s_floatStatsDescriptions[EFPS_Max] = 
{
	FloatPersistantStats(GET_PERSISTANT_DESCRIPTION)
};

const static char* s_streakIntStatsDescriptions[ESIPS_Max] = 
{
	StreakIntPersistantStats(GET_PERSISTANT_DESCRIPTION)
};

const static char* s_streakFloatStatsDescriptions[ESFPS_Max] = 
{
	StreakFloatPersistantStats(GET_PERSISTANT_DESCRIPTION)
};

const static char* s_mapStatsDescriptions[EMPS_Max] = 
{
	MapPersistantStats(GET_PERSISTANT_DESCRIPTION)
};

#undef GET_PERSISTANT_DESCRIPTION

//this is a lazy way to get the flags, but it's just debug 
#define GET_PERSISTANT_FLAGS(a,b,c) b,

const static uint32 s_mapStatsFlags[EMPS_Max] = 
{
	MapPersistantStats(GET_PERSISTANT_FLAGS)
};

#undef GET_PERSISTANT_FLAGS

const int CPersistantStatsDebugScreen::kStatsDrawCount = 16;
const float CPersistantStatsDebugScreen::kDrawStartX = 100.0f;
const float CPersistantStatsDebugScreen::kDrawStartY = 200.0f;
const float CPersistantStatsDebugScreen::kDrawStepY = 20.0f;
const float CPersistantStatsDebugScreen::kDrawTextSize = 1.4f;

#define DrawDebugStatsMessage(color, ...) DrawMessageInternal(color, string().Format(__VA_ARGS__))

//---------------------------------------
CPersistantStatsDebugScreen::CPersistantStatsDebugScreen()
	:	m_statsDrawStart(0)
	, m_mapStatsCount(0)
	, m_statsCount(0)
	, m_drawY(0)
	, m_drawMode(eDDM_Random)
{
}

//---------------------------------------
CPersistantStatsDebugScreen::~CPersistantStatsDebugScreen()
{
}

//---------------------------------------
void CPersistantStatsDebugScreen::Announce( IFlashPlayer* pPlayer )
{
	CMenuObject::Announce(pPlayer);

	CPersistantStats* pPersistantStats = CPersistantStats::GetInstance();
	m_mapStatsCount = 0;

	for(int i = 0; i < EMPS_Max; i++)
	{
		const int mapParamCount = pPersistantStats->MapParamCount(s_mapStatsFlags[i]);
		m_mapStatsCount += mapParamCount;
	}

	m_statsCount = EIPS_Max + EFPS_Max + ESIPS_Max + ESFPS_Max + m_mapStatsCount;

	m_statsDrawStart = 0;
	
	m_statsToDraw.clear();
	for(int i = 0; i < m_statsCount; i++)
	{
		m_statsToDraw.push_back(i);
	}

	std::random_shuffle(m_statsToDraw.begin(), m_statsToDraw.end());
}

//---------------------------------------
void CPersistantStatsDebugScreen::Update( float frameTime )
{
	m_drawY = 0;

	if (g_pGame->GetGameLobby()->IsPrivateGame() || g_pGame->GetPlaylistManager()->IsUsingCustomVariant())
	{
		DrawDebugStatsMessage(Col_Red, "Private game or using custom variant - no stats should be changed");
	}

	switch (m_drawMode)
	{
	case eDDM_Random:
		DrawDebugStatsMessage(Col_Green, "Drawing random stats (numpad* to cycle mode, +/- to browse)");
		break;
	case eDDM_Sequential:
		DrawDebugStatsMessage(Col_Green, "Drawing sequential stats (numpad* to cycle mode, +/- to browse)");
		break;
	case eDDM_SequentialChanged:
		DrawDebugStatsMessage(Col_Green, "Drawing sequential changed stats (numpad* to cycle mode, +/- to browse)");
		break;
	}

	CPersistantStats* pPersistantStats = CPersistantStats::GetInstance();
	const SSessionStats* pSessionStats = pPersistantStats->GetClientPersistantStats();
	const SSessionStats* pStartSessionStats = pPersistantStats->GetClientPersistantStatsAtSessionStart();
	if(pSessionStats)
	{
		DrawDebugStatsMessage(Col_Green, "Could you please check over these stats and see if you think they are correct");
		DrawDebugStatsMessage(Col_Green, "");

		int statCounter = 0;
		for(int i = 0; i < EIPS_Max; i++)
		{
			EIntPersistantStats stat = (EIntPersistantStats) i;
			int value = pSessionStats->GetStat(stat) - pStartSessionStats->GetStat(stat);
			if(ShouldDrawStat(statCounter, value != 0))
			{
				DrawDebugStatsMessage(GetColor(value), "%s %d - %s", CPersistantStats::GetNameFromIntStat(stat), value, s_intStatsDescriptions[i]);
			}
		}

		for(int i = 0; i < EFPS_Max; i++)
		{
			EFloatPersistantStats stat = (EFloatPersistantStats) i;
			float value = pSessionStats->GetStat(stat);
			float previous = pStartSessionStats->GetStat(stat);
			if(ShouldDrawStat(statCounter, value != previous))
			{
				float diff = value - previous;
				DrawDebugStatsMessage(GetColor(diff), "%s %.2f - %s", CPersistantStats::GetNameFromFloatStat(stat), diff, s_floatStatsDescriptions[i]);
			}
		}

		for(int i = 0; i < ESIPS_Max; i++)
		{
			EStreakIntPersistantStats stat = (EStreakIntPersistantStats) i;
			int value = pSessionStats->GetStat(stat);
			int previous = pStartSessionStats->GetStat(stat);
			if(ShouldDrawStat(statCounter, value != previous))
			{
				DrawDebugStatsMessage(GetColor(value - previous), "%s %d (previous:%d) - %s", CPersistantStats::GetNameFromStreakIntStat(stat), value, previous, s_streakIntStatsDescriptions[i]);
			}
		}

		for(int i = 0; i < ESFPS_Max; i++)
		{
			EStreakFloatPersistantStats stat = (EStreakFloatPersistantStats) i;
			float value = pSessionStats->GetStat(stat);
			float previous = pStartSessionStats->GetStat(stat);
			if(ShouldDrawStat(statCounter, value != previous))
			{
				DrawDebugStatsMessage(GetColor(value - previous), "%s %.2f (previous:%.2f) - %s", CPersistantStats::GetNameFromStreakFloatStat(stat), value, previous, s_streakFloatStatsDescriptions[i]);
			}
		}

		for(int i = 0; i < EMPS_Max; i++)
		{
			const int mapParamCount = pPersistantStats->MapParamCount(s_mapStatsFlags[i]);
			for(int j = 0; j < mapParamCount; j++)
			{
				const char* pParamName = pPersistantStats->MapParamName(s_mapStatsFlags[i], j);
				EMapPersistantStats stat = (EMapPersistantStats) i;
				int value = pSessionStats->GetStat(pParamName, stat) - pStartSessionStats->GetStat(pParamName, stat);
				if(ShouldDrawStat(statCounter, value != 0))
				{
					DrawDebugStatsMessage(GetColor(value), "%s %s %d - %s", CPersistantStats::GetNameFromMapStat(stat), pParamName, value, s_mapStatsDescriptions[i]);
				}
			}
		}
	}
	else
	{
		DrawDebugStatsMessage(Col_Red, "No session stats available for client");
	}

}

//---------------------------------------
void CPersistantStatsDebugScreen::DrawMessageInternal(ColorF colorF, const char* pMessage)
{
	float color[4] = {colorF.r, colorF.g, colorF.b, colorF.a};
	IFFont* pFont = gEnv->pCryFont->GetFont("default");
	gEnv->pRenderer->Draw2dLabel(kDrawStartX, kDrawStartY + m_drawY, kDrawTextSize, color, false, "%s", pMessage);

	m_drawY += kDrawStepY;
}

//---------------------------------------
bool CPersistantStatsDebugScreen::ShouldDrawStat( int& counter, bool bChanged )
{
	bool draw = false;
	const int count = m_statsDrawStart + kStatsDrawCount;

	switch (m_drawMode)
	{
		case eDDM_Random:
		{
			for(int i = m_statsDrawStart; i < count; i++)
			{
				int index = i % m_statsToDraw.size();
				if(counter == m_statsToDraw[index])
				{
					draw = true;
				}
			}
			counter++;
			break;
		}
		case eDDM_Sequential:
		{
			if ((counter >= m_statsDrawStart) && (counter < count))
			{
				draw = true;
			}
			counter++;
			break;
		}
		case eDDM_SequentialChanged:
		{
			if (bChanged)
			{
				if ((counter >= m_statsDrawStart) && (counter < count))
				{
					draw = true;
				}
				counter++;
			}
			break;
		}
	}

	return draw;
}


//---------------------------------------
void CPersistantStatsDebugScreen::Close()
{
	CMenuObject::Close();
}

//---------------------------------------
bool CPersistantStatsDebugScreen::OnInputEvent( const SInputEvent &inputEvent )
{
	if(inputEvent.state == eIS_Pressed)
	{
		switch(inputEvent.keyId)
		{
		case eKI_PS3_R1:
		case eKI_XI_ShoulderR:
		case eKI_NP_Add:
			{
				IncrementDraw();
			}
			break;
		case eKI_PS3_L1:
		case eKI_XI_ShoulderL:
		case eKI_NP_Substract:
			{
				DecrementDraw();
			}
			break;
		case eKI_NP_Multiply:
			{
				m_drawMode = (EDebugDrawMode)((m_drawMode + 1) % (int)eDDM_NumModes);
			}
			break;
		}
	}

	return false;
}

//---------------------------------------
ColorF CPersistantStatsDebugScreen::GetColor(int value)
{
	return GetColor((float) value);
}

//---------------------------------------
ColorF CPersistantStatsDebugScreen::GetColor( float value )
{
	if(value > 0)
	{
		return Col_LimeGreen;
	}
	else if(value < 0)
	{
		return Col_FireBrick;
	}

	return Col_Thistle;
}

//---------------------------------------
void CPersistantStatsDebugScreen::IncrementDraw()
{
	m_statsDrawStart += kStatsDrawCount;
	if(m_statsDrawStart > m_statsCount)
	{
		m_statsDrawStart = m_statsDrawStart - m_statsCount;
	}
}

//---------------------------------------
void CPersistantStatsDebugScreen::DecrementDraw()
{
	m_statsDrawStart -= kStatsDrawCount;
	if(m_statsDrawStart < 0)
	{
		m_statsDrawStart = m_statsDrawStart + m_statsCount;
	}
}

#undef DrawDebugStatsMessage

#endif //#if PERSISTANTS_STATS_DEBUG_SCREEN
