#ifndef __MEDEAUTILS_H__
#define __MEDEAUTILS_H__

#include "AntiCheat/AnticheatDefines.h"
#include "AntiCheat/Medea.h"
#include "AutoAimManager.h"
#include "AntiCheat/ServerCheatMonitor.h"

struct SFirstPersonDataContainer;

#if MEDEA_MONITOR_ENABLED
namespace Medea
{
	struct STrackingData
	{
		STrackingData(const Vec3& viewPosn, const Quat& viewQuat, float frameTime)
			: pBestTarget(NULL), fDistSq(FLT_MAX), vViewPosn(viewPosn), qViewQuat(viewQuat), fFrameTime(frameTime), fTangentialEntitySpeed(0.f)
		{
			vViewFwd			= qViewQuat.GetColumn1();
			vViewRgt			= qViewQuat.GetColumn0();
			vViewUp				= qViewQuat.GetColumn2();
		}

		const SAutoaimTarget * pBestTarget;
		float fDistSq;
		Vec3  vViewFwd;
		Vec3  vViewRgt;
		Vec3  vViewUp;
		Vec3	vViewPosn;
		Quat  qViewQuat;

		float fFrameTime;
		float fTangentialEntitySpeed;
	};

	static const float kMaxDistance		= 500.0f;
	static const float kMedeaDistance	=	  1.0f;
	static const float kRequiredDot		=   0.85f;

	ILINE float GetMungedConsistency(float fRawConsistency, float fAverageSpeed, float fLastRotSpeed) { return (fRawConsistency * 10.0f) / (max(fAverageSpeed, 0.1f) * max(RAD2DEG(fLastRotSpeed), 1.f)); }

	void GetTargetTrackingInfo( const TAutoaimTargets& rAutoAimTargets, int nPlayerTeam, STrackingData& rTrackingData );
	void AssessTargetTracking	( float fFrameTime, const STrackingData& rTrackingData, MedeaData& rMedeaData, Medea::EMedeaAnalysisType analysisType );
	void MedeaTargetSwitch		( const STrackingData& rTrackingData, MedeaData& rMedeaData, float fCurrentAngle, Medea::EMedeaAnalysisType analysisType );
	void UpdateSpawnValues		( const STrackingData& rTrackingData, MedeaData& rMedeaData );
	void FlagAimInvalidation	( MedeaData& rMedeaData );

#if SERVER_CHEAT_MONITOR_ENABLED
	void AnalyzeKillcamData		( IActor * pActor, SFirstPersonDataContainer * pFirstPersonDataContainer, EntityId victimId, const Vec3& vKillDirection );
#endif
};
#endif //MEDEA_MONITOR_ENABLED

#endif //__MEDEAUTILS_H__
