/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2011.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Central storage and processing of all gamecode client side 
					   monitoring

-------------------------------------------------------------------------
History:
- 09:11:2011: Created by Stewart Needham

*************************************************************************/
#include "StdAfx.h"
#include "AntiCheat/ClientCheatMonitor.h"
#include "GameCVars.h"
#include "GameRules.h"
#include "MedeaUtils.h"
#include "LocalPlayerComponent.h"

#if CLIENT_CHEAT_MONITOR_ENABLED
//========================================================================
// Construction/Destruction
//========================================================================
CClientCheatMonitor::CClientCheatMonitor()
	:m_pFramework(NULL)
{
#if MEDEA_TELEMETRY_ENABLED
	m_records.reserve(100);
#endif

	m_MonitorAccessOffset = cry_rand();
	m_pMedeaMonitorConsistency		= (float*)m_MonitorAccessOffset;
	m_pMedeaMonitorSecurityTicker = (TMaskedUInt*)m_MonitorAccessOffset;
}

CClientCheatMonitor::~CClientCheatMonitor()
{
	m_pFramework->UnregisterListener(this);
}

//========================================================================
// Init
//========================================================================
void CClientCheatMonitor::Init(IGameFramework *pFramework)
{
	pFramework->RegisterListener(this,"CClientCheatMonitor", FRAMEWORKLISTENERPRIORITY_DEFAULT);

	m_pFramework = pFramework;
}

//========================================================================
// IOnPostUpdate
//========================================================================
void CClientCheatMonitor::OnPostUpdate(float fDeltaTime)
{
	CheckMedeaRunning();
}

//========================================================================
// OnSaveGame
//========================================================================
void CClientCheatMonitor::OnSaveGame(ISaveGame* pSaveGame)
{
}

//========================================================================
// OnLoadGame
//========================================================================
void CClientCheatMonitor::OnLoadGame(ILoadGame* pLoadGame)
{
}

//========================================================================
// OnLevelEnd
//========================================================================
void CClientCheatMonitor::OnLevelEnd(const char* nextLevel)
{
}

//========================================================================
// OnActionEvent
//========================================================================
void CClientCheatMonitor::OnActionEvent(const SActionEvent& event)
{
}

//========================================================================
// UploadTelemetry
//========================================================================
void CClientCheatMonitor::UploadTelemetry()
{
#if MEDEA_TELEMETRY_ENABLED

	if(m_records.size() == 0)
		return;

	CryStringT<char> uploadString;
	uploadString.reserve(40 * 1024);	//40Kb should give us enough room.
	uploadString.Format("Record, Since Prev Target, Time On Target, Ang Change from Prev, Deg/sec from Prev, Deg/sec last frame, Aim Consistency, Average Speed, Munged Consistency, Target ID, Talos\n");

	ITelemetryCollector * pTelemetry = g_pGame->GetITelemetryCollector();
	if(pTelemetry)
	{
		float fPrevAng = 0.0f;
		for(int i = 0, size = m_records.size(); i < size; i++)
		{
			const SMedeaRecord& rRecord = m_records[i];
			CryStackStringT<char,256> recordString;
			recordString.Format("%d,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%08X,%d\n",	i + 1, rRecord.fTimeSincePreviousTarget, rRecord.fTimeOnTarget, RAD2DEG(::AngleDifference(fPrevAng, rRecord.fStartAngle)),
				rRecord.fTimeSincePreviousTarget > 0.00001f ? RAD2DEG(::AngleDifference(fPrevAng, rRecord.fStartAngle)) / rRecord.fTimeSincePreviousTarget : 0.0f, RAD2DEG(rRecord.fLastRotSpeed), rRecord.fAimConsistency, rRecord.fAverageSpeed,
				Medea::GetMungedConsistency(rRecord.fAimConsistency, rRecord.fAverageSpeed, rRecord.fLastRotSpeed), /* Munged Consistency */
				rRecord.TargetId, (int)rRecord.bCheating);
			uploadString.append(recordString.c_str());
			fPrevAng = rRecord.fEndAngle;
		}

		pTelemetry->SubmitFromMemory("aimstats_1_1.csv", uploadString.c_str(), uploadString.length(), ITelemetryCollector::k_tf_none);
	}

	m_records.clear();
#endif

}

//========================================================================
// CheckMedeaRunning
//========================================================================
void CClientCheatMonitor::CheckMedeaRunning()
{
	TMaskedUInt * pMedeaMonitorSecurityTicker = static_cast<TMaskedUInt*>(GetRealMonitorPointer(m_pMedeaMonitorSecurityTicker));
	if(pMedeaMonitorSecurityTicker && g_pGame->GetIGameFramework()->GetClientActor())
	{
		uint32 uRealVal = *pMedeaMonitorSecurityTicker;
		if(uRealVal != 0 && uRealVal != (m_nMedeaMonitorSecurityLast + 3))
		{
			g_pGame->GetGameRules()->MedeaTampered();
		}

		m_nMedeaMonitorSecurityLast = *pMedeaMonitorSecurityTicker;
	}	
}

//========================================================================
// CheckMedeaConsistencyUpdating
//========================================================================
void CClientCheatMonitor::CheckMedeaConsistencyUpdating()
{
	float * pfMedeaMonitorConsistency = static_cast<float *>(GetRealMonitorPointer(m_pMedeaMonitorConsistency));
	if(*pfMedeaMonitorConsistency != m_fMedeaMonitorConsistencyLast)
	{
		m_fMedeaMonitorConsistencyLast = *pfMedeaMonitorConsistency;
	}
	else
	{
		//They're the same. Suspicious.
	}
}

void CClientCheatMonitor::MarkAimInvalidation()
{
	if(CPlayer * pPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor()))
	{
#if MEDEA_MONITOR_ENABLED
		CLocalPlayerComponent * pLocalPlayerComponent = pPlayer->GetLocalPlayerComponent();

		pLocalPlayerComponent->MarkAimInvalidation();
#endif
	}
}

#endif
