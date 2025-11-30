#ifndef __DECRYPTIONMINIGAME_BARRIERS_H__
#define __DECRYPTIONMINIGAME_BARRIERS_H__

#include "FrontEnd/DecryptionMinigame/DecryptionMinigameTypes.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////

class CDecryptionMinigameBarriers
{
public:
	enum EBarrierState
	{
		eBarrierState_Idle = 0,
		eBarrierState_Attached,
		eBarrierState_Destroyed,
	};

	struct SBarrier
	{
		SBarrier()
		: m_pRoot(NULL)
		, m_fDestroyDelay(0.0f)
		, m_fCurTime(0.0f)
		, m_fTotalTime(0.0f)
		, m_state(eBarrierState_Idle)
		, m_iDataIndex(-1)
		{
		}

		CDecryptionMinigameBarrierIndices m_indices;
		IFlashVariableObject* m_pRoot;
		float m_fDestroyDelay;
		float m_fCurTime;
		float m_fTotalTime;
		EBarrierState m_state;
		int m_iDataIndex;
	};

public:
	CDecryptionMinigameBarriers()
	{
	}
	~CDecryptionMinigameBarriers();

	bool InitFromFlashPlayer(IFlashPlayer* pFlashplayer);
	void DeinitFlashResources();
	void Deinit();
	void Clear();
	SBarrier* AttachAndGetNextBarrier();
	bool DestroyBarrier(const CDecryptionMinigameBarrierIndices& indices);
	SBarrier* GetBarrierByIndices(const CDecryptionMinigameBarrierIndices& indices);
	const SBarrier* GetBarrierByIndices(const CDecryptionMinigameBarrierIndices& indices) const;
	SBarrier* GetBarrierByDataIndex(const int iDataIndex);
	const SBarrier* GetBarrierByDataIndex(const int iDataIndex) const;
	int GetNumFreeBarriers() const; // Available for use
	int GetNumRemainingBarriers() const; // Not destroyed

private:
	typedef std::vector<SBarrier*> TRandomizedBarriers;
	typedef std::vector<SBarrier> TBarriers;
	TRandomizedBarriers		m_randomizedBarriers;
	TBarriers							m_barriers;
};

//////////////////////////////////////////////////////////////////////////

#endif // __DECRYPTIONMINIGAME_BARRIERS_H__
