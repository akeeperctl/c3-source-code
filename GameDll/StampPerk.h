#ifndef __STAMPPERK_H__
#define __STAMPPERK_H__

#include "BasePerk.h"

struct SLandedData
{
	SLandedData(float _speed) 
		: fallSpeed(_speed)
		, targetId(0) {};

	SLandedData(float _speed, EntityId _entId) 
		: fallSpeed(_speed)
		, targetId(_entId) {};

	float			fallSpeed;
	EntityId	targetId;
};

enum EStampState
{
	ESS_none = 0,
	ESS_blocked,
	ESS_jumping,
	ESS_powerJumping,
	ESS_stamping,
	ESS_awaitingDamageEvent,
	ESS_awaitingCompletionEvent
};


class CGlassBreakerPhantom
{
public:
	CGlassBreakerPhantom();
	~CGlassBreakerPhantom(); 

	void Update(const IEntity& parentEntity); 
	void Sleep(); 

private:

	void Create(); 

	IPhysicalEntity* m_pPhysEnt;
};

typedef uint8 TStampFlags;

class CStampPerk:
	public CBasePerk
{
public:
	SET_PLAYER_PLUGIN_NAME(CStampPerk);

	CStampPerk();
	virtual ~CStampPerk();

	virtual void HandleEvent(EPlayerPlugInEvent perkEvent, void* data);
	virtual const void* GetData(EPlayerPlugInData dataType);

	virtual void Update(const float dt);
	virtual void NetSerialize(TSerialize ser, EEntityAspects aspect, uint8 profile, int flags);

	void OnRayCastDataReceived(const QueuedRayID& rayID, const RayCastResult& result);

	float GetStampStartHeight() const { return m_startHeight; };

	ILINE bool ShowingStampPrompt() const { return (m_stampFlags & eSF_ShowingStampPrompt) != 0; }
	ILINE bool IsInStampAnim() const {	return m_stampAction!=NULL; }
	ILINE bool IsMidStamp()					const	{	return m_bStamping;	}	

	enum
	{
		eSF_None								= 0,
		eSF_DamageDone					= BIT(1),
		eSF_ShowingStampPrompt	= BIT(2),
		eSF_GoingDown						= BIT(3),
		eSF_HighEnoughToStamp		= BIT(4),
	};

protected:
	virtual void Enter(CPlayerPluginEventDistributor* pEventDist);

	ILINE bool IsMidStamp(EStampState state) const
	{
		return (state == ESS_stamping) || (state == ESS_awaitingDamageEvent) || (state == ESS_awaitingCompletionEvent);
	}

	bool InAntiGravWell() const;
	bool InRequiredState() const;
	bool CanTriggerStamp();
	void RequestRaycast(float height);
	
	void CancelStamp();

	int CalculateDamage(float fallspeed);
	float CalculateRadius(float fallspeed);
	void SetState(EStampState state);
	void DoDamage();
	void OnFinishStamp();
	void DoLanded(void* pData);
	void HideStampPrompt();
	void CreateAndQueueStampAction();

	void IncrementState();

	Vec3  m_remoteExpPos;

	float m_BailoutTimer;		// In case of emergency 
	float m_rechargeTimer;	// only used on the client
	float m_radius;
	float m_startHeight;					//Z coordinate at which the stamp was initiated

	EntityId m_impactEntityID;
	int m_damage;
	int m_requestRaycastId;

	EStampState m_state;

	TStampFlags m_stampFlags;
	
	//This cannot be a flag due to its exposure via the GetPerkData interface
	bool m_bStamping;

	class CStampAction *m_stampAction;
	
	CGlassBreakerPhantom m_glassBreakerPhantom;
};

#endif