#ifndef __MEDEA_H__
#define __MEDEA_H__


#include "AntiCheat/AnticheatDefines.h"
#include "../Utility/MaskedVar.h"

//Needs to be outside the #define to allow usage in ServerCheatMonitor.h for stub declaration
namespace Medea
{
	enum EMedeaAnalysisType
	{
		eMAT_Client,
		eMAT_Server
	};
};

#if MEDEA_MONITOR_ENABLED

//#if defined(WIN64)
//_MS_ALIGN(8)
//#endif
struct MedeaData
{
	MedeaData() { Reset(); }
	void Reset()
	{
		LastClosestTarget = 0;
		fTimeStartedAim		= 0.0f;
		fTimeStoppedAim		= 0.0f;
		nFrameStartedAim	= 0;
		fStartAngle				= 0.0f;
		fAimConsistency		= 0.f;
		qLastRot.SetIdentity();
		uSecurity					= 0;
		fLastTargetMungedConsistency = FLT_MAX;
		bTargetWasOnSpawn = false;
		nTarget						= 1;
		nCurrent					= 0;
	}

	EntityId	LastClosestTarget;
	float			fTimeStartedAim;
	float			fTimeStoppedAim;
	int				nFrameStartedAim;
	float			fStartAngle;
	Vec2			vAimOffset;
	float			fAimConsistency;
	float			fAverageSpeed;
	Quat			qLastRot;
	float			fLastRotSpeed; //rad / sec
	TMaskedUInt uSecurity;
	float			fLastTargetMungedConsistency;
	bool			bTargetWasOnSpawn;
	TMaskedInt nTarget;
	TMaskedInt nCurrent;
};

struct SMedeaRecord
{
	SMedeaRecord(float tot, float tspt, float sAng, float eAng, float LastRotSpeed, float AimDist, float AverageSpeed, EntityId targetId, bool cheating)
		: fTimeOnTarget(tot), fTimeSincePreviousTarget(tspt), fStartAngle(sAng), fEndAngle(eAng), fLastRotSpeed(LastRotSpeed), fAimConsistency(AimDist), fAverageSpeed(AverageSpeed), TargetId(targetId), bCheating(cheating) {}

	float			fTimeOnTarget;
	float			fTimeSincePreviousTarget;
	float			fStartAngle;
	float			fEndAngle;
	float			fLastRotSpeed;
	float			fAimConsistency;
	float			fAverageSpeed;
	EntityId	TargetId;
	bool			bCheating;
};

typedef std::vector<SMedeaRecord> TMedeaRecords;
#endif


#endif // __MEDEA_H__
