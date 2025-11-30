#ifndef __EMP_BLAST_PERK_H__
#define __EMP_BLAST_PERK_H__

#include "BasePerk.h"
#include <IMaterialEffects.h>

class CEMPBlastPerk : public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CEMPBlastPerk);

	CEMPBlastPerk();
	virtual ~CEMPBlastPerk();

	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);
	virtual void Leave();


	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);
	virtual void Update(const float dt);

	virtual void NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags);

	virtual bool IsRunning() const { return !CanBeTriggered() && m_state != EBPS_Finished; }

private:
	void ApplyEMPEffects(bool disable, CPlayer* pLocalPlayer);
	void ApplyRadarInterference();

	ILINE bool CanBeTriggered() const { return m_state == EBPS_Initial; }

	enum EEMPBlastPerkState
	{
		EBPS_Initial = 0,
		EBPS_Charging,
		EBPS_Active,
		EBPS_Finished,
	};

	float m_timer;
	EEMPBlastPerkState m_state;
	static TMFXEffectId s_empEffectId;

protected:
	void OnSetState(const EEMPBlastPerkState state);
};

#endif	// __EMP_BLAST_PERK_H__