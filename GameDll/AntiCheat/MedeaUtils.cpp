#include "StdAfx.h"
#include "MedeaUtils.h"
#include "Player.h"
#include "ClientCheatMonitor.h"
#include "ServerCheatMonitor.h"
#include "RecordingSystemPackets.h"
#include "RecordingSystem.h"
#include "GameRulesModules/IGameRulesSpawningModule.h"
#include "AntiCheatManager.h"

#if MEDEA_MONITOR_ENABLED

void Medea::MedeaTargetSwitch(const STrackingData& rTrackingData, MedeaData& rMedeaData, float fCurrentAngle, Medea::EMedeaAnalysisType analysisType)
{
	if(rMedeaData.LastClosestTarget)
	{
		const float fTimeOnTarget = rTrackingData.fFrameTime - rMedeaData.fTimeStartedAim;
		const static float	kMinTOT = 0.1f;
		const static int		kMinTOTFrames = 3;

		int nFrameNum = gEnv->pRenderer->GetFrameID();
		
		//Don't log when flicking over targets or if you're aiming at a target that has just spawned
		if(fTimeOnTarget > kMinTOT && (nFrameNum - rMedeaData.nFrameStartedAim) >= kMinTOTFrames && !rMedeaData.bTargetWasOnSpawn)
		{
			const float fTimeSincePreviousTarget = rMedeaData.fTimeStartedAim - rMedeaData.fTimeStoppedAim;
			const float fConsistency = rMedeaData.fAimConsistency / fTimeOnTarget;
			
			if(analysisType == Medea::eMAT_Client && gEnv->IsClient())
			{
				if(CPlayer * pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor()))
				{
					bool bCheating = false;
#if TALOS
					const char * pPlayerName = pClientPlayer->GetEntity()->GetName();
					bCheating = stricmp(g_pGameCVars->pl_talos->GetString(), pPlayerName) == 0;
#endif

#if MEDEA_TELEMETRY_ENABLED
					if(CClientCheatMonitor * pClientCheatMonitor = g_pGame->GetClientSideCheatMonitor())
						pClientCheatMonitor->AddMedeaRecord(SMedeaRecord(fTimeOnTarget, fTimeSincePreviousTarget, rMedeaData.fStartAngle, fCurrentAngle, rMedeaData.fLastRotSpeed, fConsistency, rMedeaData.fAverageSpeed, rMedeaData.LastClosestTarget, bCheating));
#endif
					CHANGED_NETWORK_STATE(pClientPlayer, CPlayer::ASPECT_MEDEA);
				}
			}

			rMedeaData.fTimeStoppedAim = rTrackingData.fFrameTime;

			rMedeaData.fLastTargetMungedConsistency = GetMungedConsistency(fConsistency, rMedeaData.fAverageSpeed, rMedeaData.fLastRotSpeed);

		}
	}
}

//Identify the best current target and how close our aim is to them
void Medea::GetTargetTrackingInfo( const TAutoaimTargets& rTargets, int nPlayerTeam, STrackingData& rTrackingResults)
{
	Lineseg playerAim(rTrackingResults.vViewPosn, rTrackingResults.vViewPosn + Vec3(rTrackingResults.vViewFwd * kMaxDistance));
	float fMinDistSq = FLT_MAX;
	int nBestIdx = -1;

	CGameRules * pGameRules = g_pGame->GetGameRules();

	for(int i = 0, nNumTargets = rTargets.size(); i < nNumTargets; i++)
	{
		const SAutoaimTarget& rTarget = rTargets[i];
		if(nPlayerTeam == -1 || (pGameRules->GetTeam(rTarget.entityId) != nPlayerTeam))
		{
			Lineseg targetBone(rTarget.primaryAimPosition, rTarget.secondaryAimPosition);
			float fTargetT;
			float fDistSq = Distance::Lineseg_LinesegSq(playerAim, targetBone, (float*)NULL, &fTargetT);

			if(fDistSq < fMinDistSq)
			{
				Vec3 vAimPoint = targetBone.start + (fTargetT * (targetBone.end - targetBone.start));
				const float fDot = rTrackingResults.vViewFwd.Dot( (vAimPoint - rTrackingResults.vViewPosn).GetNormalized() );
				if(fDot > kRequiredDot)
				{
#if !defined(_RELEASE)
					if(CActorPtr pActor = rTarget.pActorWeak.lock())
						if(pActor->GetEntity()->GetClass() == gEnv->pEntitySystem->GetClassRegistry()->FindClass("DummyPlayer"))
							continue;
#endif
					rTrackingResults.fDistSq = fDistSq;
					rTrackingResults.pBestTarget = &rTarget;
				}				
			}
		}
	}
}

void Medea::UpdateSpawnValues(const STrackingData& rTrackingData, MedeaData& rMedeaData)
{
	if(CGameRules * pGameRules = g_pGame->GetGameRules())
	{
		if(IGameRulesSpawningModule * pSpawningModule = pGameRules->GetSpawningModule())
		{
			const IGameRulesSpawningModule::TPlayerDataMap* playerData = pSpawningModule->GetPlayerValuesMap();

			IGameRulesSpawningModule::TPlayerDataMap::const_iterator it = playerData->find(rTrackingData.pBestTarget->entityId);
			if (it != playerData->end())
			{
				CActorPtr pActor = rTrackingData.pBestTarget->pActorWeak.lock();
				const Vec3& vTargetEntityPos = pActor->GetEntity()->GetWorldPos();

				if(IEntity * pSpawnEntity = gEnv->pEntitySystem->GetEntity(it->second.lastSpawnLocationId))
				{
					if(vTargetEntityPos.GetSquaredDistance(pSpawnEntity->GetWorldPos()) < 0.01f)
					{
						rMedeaData.bTargetWasOnSpawn = true;
					}
				}						
			}
		}
	}
}

void Medea::FlagAimInvalidation(MedeaData& rMedeaData)
{
	if(rMedeaData.nTarget == rMedeaData.nCurrent)
		rMedeaData.nTarget = rMedeaData.nTarget + 1;
}

void Medea::AssessTargetTracking( float fFrameTime, const STrackingData& rTrackingData, MedeaData& rMedeaData, Medea::EMedeaAnalysisType analysisType)
{
	Ang3 RotLastFrame = Ang3(rTrackingData.qViewQuat) - Ang3(rMedeaData.qLastRot);
	RotLastFrame.RangePI();
	float fLastRotSpeed = 0.0f;
	
	if(fFrameTime > 0.0f)
		fLastRotSpeed = ((Vec3)RotLastFrame).GetLength() / fFrameTime;

	const float fCurrentAngle = atan2f(-rTrackingData.vViewFwd.y, rTrackingData.vViewFwd.x);

	if(rTrackingData.fDistSq < Medea::kMedeaDistance) //Check we are aiming within sqr(x) of the line linking primary and secondary aim positions
	{
		Vec3 vTargetDir = (rTrackingData.pBestTarget->secondaryAimPosition - rTrackingData.vViewPosn).GetNormalized();

		Vec3 vProjectedTargetHorz = rTrackingData.vViewUp.cross(vTargetDir.cross(rTrackingData.vViewUp));
		Vec3 vProjectedTargetVert = rTrackingData.vViewRgt.cross(vTargetDir.cross(rTrackingData.vViewRgt));

		float horzDot = vProjectedTargetHorz.GetNormalized().dot(rTrackingData.vViewFwd);
		float vertDot = vProjectedTargetVert.GetNormalized().dot(rTrackingData.vViewFwd);

		const float directionDotHorz = vTargetDir.dot(rTrackingData.vViewRgt);
		const float directionDotVert = vTargetDir.dot(rTrackingData.vViewUp);

		const float angle						= acos_tpl(horzDot);
		const float angleToTargetV	= acos_tpl(vertDot);		

		const float fHorzFinalAngle = (float)__fsel(directionDotHorz, -angle, angle);
		const float fVertFinalAngle = (float)__fsel(directionDotVert, angleToTargetV, -angleToTargetV);
		Vec2 vNewAimOffset(fHorzFinalAngle, fVertFinalAngle);

		EntityId NewClosestTarget = rTrackingData.pBestTarget->entityId;
		if( NewClosestTarget != rMedeaData.LastClosestTarget )
		{
			MedeaTargetSwitch(rTrackingData, rMedeaData, fCurrentAngle, analysisType);
			rMedeaData.LastClosestTarget = NewClosestTarget;
			rMedeaData.fTimeStartedAim = rTrackingData.fFrameTime;
			rMedeaData.nFrameStartedAim = gEnv->pRenderer->GetFrameID();
			rMedeaData.fStartAngle = fCurrentAngle;
			rMedeaData.fAimConsistency = 0.0f;

			rMedeaData.fLastRotSpeed = fLastRotSpeed;
			rMedeaData.fAverageSpeed = rTrackingData.fTangentialEntitySpeed;
			rMedeaData.bTargetWasOnSpawn	= false;

			if(analysisType == Medea::eMAT_Client)
				UpdateSpawnValues(rTrackingData, rMedeaData);
		}
		else
		{
			//Targets are the same. Monitor consistency of aim.
			const float fAimDiff = (rMedeaData.vAimOffset - vNewAimOffset).GetLength();
			rMedeaData.fAimConsistency += fAimDiff * (fFrameTime * 30.f);	//Should now be framerate-independent but multiplied up to try and keep compatibility with old values
			rMedeaData.fAverageSpeed = (rMedeaData.fAverageSpeed * 0.9f) + (0.1f * rTrackingData.fTangentialEntitySpeed);
		}

		rMedeaData.vAimOffset = vNewAimOffset;
	}
	else if(rMedeaData.LastClosestTarget)
	{
		MedeaTargetSwitch(rTrackingData, rMedeaData, fCurrentAngle, analysisType);
		rMedeaData.LastClosestTarget = 0;
		rMedeaData.fAimConsistency = 0.0f;
	}

	//Server-side code will do this manually to avoid issues with repeated calls to this function
	if(analysisType == eMAT_Client)
		rMedeaData.qLastRot = rTrackingData.qViewQuat;
}

#if SERVER_CHEAT_MONITOR_ENABLED
static float GetTangentialEntitySpeed(const SRecording_VictimPosition * pVictimPosn, const SRecording_VictimPosition * pVictimPosn_Last, const Vec3& vCurrentVictimPosn, const SRecording_FPChar * pFPCurrent, const SRecording_FPChar * pFPLast, const Vec3& vCurrentFPPosn)
{
	Vec3 vTargetDir = (vCurrentVictimPosn - vCurrentFPPosn).GetNormalized();

	Vec3 vVictimVel = (pVictimPosn->victimPosition	- pVictimPosn_Last->victimPosition)	/ (pVictimPosn->frametime - pVictimPosn_Last->frametime);
	Vec3 vFPVel			= (pFPCurrent->camlocation.t		- pFPLast->camlocation.t)						/ (pFPCurrent->frametime	- pFPLast->frametime);

	Vec3 vSpeedDiff = (vFPVel - vVictimVel);
	float fSpeed = vSpeedDiff.len();
	Vec3 vMoveDir = fSpeed > 0.0001f ? vSpeedDiff / fSpeed : Vec3Constants<float>::fVec3_OneZ;
	return (1.0f - fabsf(vMoveDir.dot(vTargetDir))) * fSpeed;
}

static Vec3 GetVictimPosnAtTime(const SRecording_VictimPosition* pVictimCurrent, const SRecording_VictimPosition * pVictimLast, float fFrameTime)
{
	const float fTimeDiff = pVictimCurrent->frametime - pVictimLast->frametime;
	const float fTimeFromStart = fFrameTime - pVictimLast->frametime;
	const float fFractionOfCurrent = clamp_tpl(fTimeFromStart / fTimeDiff, 0.0f, 1.0f);	//Clamp to avoid float error putting us out of bounds

	return Vec3::CreateLerp(pVictimLast->victimPosition, pVictimCurrent->victimPosition, fFractionOfCurrent);
}

//TODO: Find out what is going on with the relative position
static QuatT GetFPAtTime(const SRecording_FPChar* pFPCurrent, const SRecording_FPChar * pFPLast, float fFrameTime)
{
	const float fTimeDiff = pFPCurrent->frametime - pFPLast->frametime;
	const float fTimeFromStart = fFrameTime - pFPLast->frametime;
	const float fFractionOfCurrent = clamp_tpl(fTimeFromStart / fTimeDiff, 0.0f, 1.0f);	//Clamp to avoid float error putting us out of bounds
	QuatT oldPosition(pFPLast->camlocation.q,	pFPLast->camlocation.t);
	QuatT newPosition(pFPCurrent->camlocation.q, pFPCurrent->camlocation.t);

	return QuatT::CreateNLerp(oldPosition, newPosition, fFractionOfCurrent);
}

void Medea::AnalyzeKillcamData(IActor * pActor, SFirstPersonDataContainer * pFirstPersonDataContainer, EntityId victimId, const Vec3& vKillDirection )
{
	float fVictimDeathTime = FLT_MAX;

	if(IGameRulesSpawningModule * pSpawningModule = g_pGame->GetGameRules()->GetSpawningModule())
	{
		const IGameRulesSpawningModule::TPlayerDataMap* playerData = pSpawningModule->GetPlayerValuesMap();

		IGameRulesSpawningModule::TPlayerDataMap::const_iterator it = playerData->find(victimId);
		if (it != playerData->end())
		{
			fVictimDeathTime = it->second.deathTime / 1000.f; //death time is frame start time in MS
		}
	}

	CServerCheatMonitor * pServerCheatMonitor = g_pGame->GetServerSideCheatMonitor();

	float fRemoteKillTime = 0.0f;
	const SRecording_Packet * pPacket = CRecordingSystem::GetFirstFPActionPacketOfType(*pFirstPersonDataContainer, pServerCheatMonitor->GetPlaybackInstanceData(), eFPP_KillHitPosition);

	Vec3 vKillHitRelativePos(0.0f, 0.0f, 1.8f);

	if(pPacket)
	{
		SRecording_KillHitPosition* pHitPos = (SRecording_KillHitPosition*)pPacket;
		fRemoteKillTime			= pHitPos->fRemoteKillTime;
		vKillHitRelativePos	= pHitPos->hitRelativePos;

		if(vKillHitRelativePos.GetLengthSquared() > sqr(2.5))
		{
			if (CAntiCheatManager * pAntiCheatManager = static_cast<CAntiCheatManager*>(g_pGame->GetAntiCheatManager()))
			{
				pAntiCheatManager->FlagActivity(eCT_TamperedKillCam, pActor->GetChannelId(), 1.0f, vKillHitRelativePos.GetLength(), "Relative distance to hit far too high");
			}
		}
	}

	const INetChannel*  pNetChannel = gEnv->pGame->GetIGameFramework()->GetNetChannel(pActor->GetChannelId());
	float fNetLagSeconds = ((pActor->IsClient() || !pNetChannel) ? 0 : pNetChannel->GetPing(true));  // GetPing() is the round journey but we're giving some leeway
	float fEstimatedKillShotTime = fRemoteKillTime - (fNetLagSeconds + gEnv->pTimer->GetFrameTime());
	
	SRecording_VictimPosition* pVictimData_Last = (SRecording_VictimPosition*)(pFirstPersonDataContainer->m_firstPersonData + pServerCheatMonitor->GetPlaybackInstanceData().m_victimPositionsOffset);
	SRecording_VictimPosition* pVictimData = pVictimData_Last + 1;
	SRecording_FPChar* pFPCharData_Last = (SRecording_FPChar*)pFirstPersonDataContainer->m_firstPersonData;
	SRecording_FPChar* pFPCharData = pFPCharData_Last + 1;

	QuatT qFPShot;
	Vec3 vVictimShot(0.f, 0.f, 0.f);
	float fDiffFromKillTime = FLT_MAX;

	static const float kSimulationFrameTime = 0.01666666f;

	float fLastTime = max(pVictimData_Last->frametime, pFPCharData_Last->frametime);

	MedeaData medeaData;
	MedeaData shotFramesMedeaData;

	TAutoaimTargets targets;
	SAutoaimTarget target;
	target.entityId = victimId;
	targets.push_back(target);

	bool	bFinished = false, bFirstShotFired = false;
	int		nTargetFoundOnLoop = -1, nLoopNumber = 0;
	float fCurrentTime = max(pVictimData_Last->frametime, pFPCharData_Last->frametime) + kSimulationFrameTime;

	while(!bFinished)
	{
		//Get the interpolated positions and rotations for this point in time;
		Vec3	vVictimPosn = GetVictimPosnAtTime(pVictimData, pVictimData_Last, fCurrentTime);
		QuatT qFP					= GetFPAtTime(pFPCharData, pFPCharData_Last, fCurrentTime);

		SAutoaimTarget& killCamTarget = targets[0];
		killCamTarget.primaryAimPosition		= vVictimPosn;
		killCamTarget.secondaryAimPosition	= vVictimPosn + vKillHitRelativePos;

		//////////////

		Medea::STrackingData TrackingData(qFP.t, qFP.q, fCurrentTime);

		Medea::GetTargetTrackingInfo(targets, -1, TrackingData);

		if(TrackingData.pBestTarget != NULL)
		{
			//This needs to be split out as different inputs to Medea have different
			//	 methods of getting the speeds of entities
			TrackingData.fTangentialEntitySpeed = GetTangentialEntitySpeed(pVictimData, pVictimData_Last, vVictimPosn, pFPCharData, pFPCharData_Last, qFP.t);

			if(nTargetFoundOnLoop == -1)
				nTargetFoundOnLoop = nLoopNumber;
		}
		else
		{
			//Allow us to lose and then re-acquire the target and track it correctly
			nTargetFoundOnLoop = -1;
		}

		//Assess how well the player is tracking the target
		Medea::AssessTargetTracking(fCurrentTime - fLastTime, TrackingData, medeaData, Medea::eMAT_Server);

		//If we are using the shot frame as the keyframe, and we're right on it, run the parallel target tracking
		//	analysis that only looks at shot frames

		if(((pFPCharData_Last->playerFlags & eFPF_FiredShot) && fCurrentTime == pFPCharData_Last->frametime) || TrackingData.pBestTarget == NULL || !bFirstShotFired)
		{
			Medea::AssessTargetTracking(fCurrentTime - fLastTime, TrackingData, shotFramesMedeaData, Medea::eMAT_Server);

			if(pFPCharData_Last->playerFlags & eFPF_FiredShot)
			{
				float fDiff = fabsf(fEstimatedKillShotTime - fCurrentTime);
				if(fDiff < fDiffFromKillTime)
				{
					fDiffFromKillTime = fDiff;
					qFPShot = qFP;
					vVictimShot = vVictimPosn;
				}
				
				bFirstShotFired = true;
			}
		}

		//If this is the frame the target was killed on, and we've just processed that data
		//	force the target tracking 'off' to emulate the tracking of live targets only.
		if(fCurrentTime >= fRemoteKillTime)
		{
			TrackingData.pBestTarget	= NULL;
			TrackingData.fDistSq			= FLT_MAX;

			Medea::AssessTargetTracking(fCurrentTime - fLastTime, TrackingData, medeaData, Medea::eMAT_Server);

			//Only close off the shot fired tracking if we did any
			if(bFirstShotFired)
			{
				Medea::AssessTargetTracking(fCurrentTime - fLastTime, TrackingData, shotFramesMedeaData, Medea::eMAT_Server);

				if (CAntiCheatManager * pAntiCheatManager = static_cast<CAntiCheatManager*>(g_pGame->GetAntiCheatManager()))
				{
					vVictimShot += vKillHitRelativePos;
					Vec3 vKillCamDiff = vVictimShot - qFPShot.t;
					float fKillcamDist = vKillCamDiff.GetLength();
					Vec3 vDirectionFromKillCamPos = vKillCamDiff / max(fKillcamDist, 0.01f);
					Vec3 vDirectionFromKill = vKillDirection.GetNormalized();				

					float fViewToKillDot = vDirectionFromKillCamPos.Dot(vDirectionFromKill);

					float fMinDot = pAntiCheatManager->GetAntiCheatVar(eAV_KK_Dot, 0.60f);
					float fMinDist = pAntiCheatManager->GetAntiCheatVar(eAV_KK_Dist, 2.0f);
					if(fViewToKillDot < fMinDot)
					{
						pAntiCheatManager->FlagActivity(eCT_TamperedKillCam, pActor->GetChannelId(), fViewToKillDot, "Kill and KillCam directions don't line up");
					}


					Vec3 vDirectionFromKillCamDir = qFPShot.q * Vec3Constants<float>::fVec3_OneY;
					Vec3 pt;
					float fDistanceSq = Distance::Point_LineSq(vVictimShot, qFPShot.t, qFPShot.t + (vDirectionFromKillCamDir * fKillcamDist), pt);

					if(fDistanceSq > sqr(fMinDist))
					{
						pAntiCheatManager->FlagActivity(eCT_BlindFireKill, pActor->GetChannelId(), fDistanceSq, "Killing shot made without aiming at target");
					}
				}
			}
			

			break;
		}

		medeaData.qLastRot = TrackingData.qViewQuat;

		/////////////////////////////

		//Work out what the time of the next frame should be. Increment by kSimulationFrameTime but clamp 
		//	it to timestamps on the packets if there are any nearby
		fLastTime = fCurrentTime;

		const float fMinPacketTime = min(pVictimData->frametime, pFPCharData->frametime);
		fCurrentTime = min(fCurrentTime + kSimulationFrameTime, fMinPacketTime);

		//Snap to the next packet timestamp if it's within 50% of the current simulation frame time
		fCurrentTime = (float)__fsel((fMinPacketTime - fCurrentTime) - ( 0.5f * kSimulationFrameTime ), fCurrentTime, fMinPacketTime );

		//Lock to the remote kill time, latest
		fCurrentTime = min(fCurrentTime, fRemoteKillTime);

		//Work out which pointers we need to increment
		bool bIncrementVictimDataPosn = fCurrentTime >= pVictimData->frametime;
		bool bIncrementFPDataPosn			= fCurrentTime >= pFPCharData->frametime;

		if(bIncrementVictimDataPosn)
		{
			pVictimData_Last++;
			pVictimData++;
		}

		if(bIncrementFPDataPosn)
		{
			pFPCharData++;
			pFPCharData_Last++;
		}

		nLoopNumber++;

		//When we've run out of either packet type, we're done. If both of the 'last' packets are past the kill time, we're done
		bFinished = (pVictimData->type != eFPP_VictimPosition)	|| ((uint8*)pVictimData >= pFirstPersonDataContainer->m_firstPersonData + pFirstPersonDataContainer->m_firstPersonDataSize) ||
			(pFPCharData->type != eFPP_FPChar)					|| ((uint8*)pFPCharData >= pFirstPersonDataContainer->m_firstPersonData + pFirstPersonDataContainer->m_firstPersonDataSize);
	}

	if(nTargetFoundOnLoop > 0)	//We cannot rely on any kill cam where we are on-target on the first frame
	{
		pServerCheatMonitor->HandleMedeaConsistency(medeaData, pActor->GetGameObject()->GetChannelId(), Medea::eMAT_Server, eCT_Medea_Server, true);

		if(bFirstShotFired)
		{
			//Look at shot-only data. But only when a shot's been fired.
			pServerCheatMonitor->HandleMedeaConsistency(shotFramesMedeaData, pActor->GetGameObject()->GetChannelId(), Medea::eMAT_Server, eCT_Medea_Server_Shot, true);
		}
	}
}
#endif // SERVER_CHEAT_MONITOR_ENABLED
#endif
