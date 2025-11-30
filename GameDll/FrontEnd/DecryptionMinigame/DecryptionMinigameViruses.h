#ifndef __DECRYPTIONMINIGAME_VIRUSES_H__
#define __DECRYPTIONMINIGAME_VIRUSES_H__

#include "FrontEnd/DecryptionMinigame/DecryptionMinigameTypes.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////

class CDecryptionMinigameViruses
{
public:
	class CVirus;
	class CVirusGrowth;
	class CNormalVirusGrowth;
	class CFastVirusGrowth;

	enum EVirusState
	{
		eEVirusState_None = 0,
		eEVirusState_Early,
		eEVirusState_Medium,
		eEVirusState_Critical,
		eEVirusState_Destroy,
		eEVirusState_Succeed,
	};

	class CVirusCell
	{
		friend class CVirus;

	public:
		CVirusCell()
		: m_pRoot(NULL)
		, m_pos(0.0f,0.0f)
		, m_iConnectedCellCount(0)
		{
			for (int i = 0; i < eVirusCellAdjacentPos_NUM; i++)
			{
				m_connections.push_back(NULL);
			}
		}
		~CVirusCell()
		{
			Deinit();
		}
		bool InitFromFlashPlayer(IFlashPlayer* pFlashplayer, const int iDataIndex);
		void DeinitFlashResources();
		void Deinit();
		void Clear();
		bool Connect(CVirusCell*, const EVirusCellAdjacentPos pos);
		bool SetBackConnection(CVirusCell*, const EVirusCellAdjacentPos pos);
		CVirusCell* GetConnectedCell(const EVirusCellAdjacentPos pos) const;
		EVirusCellAdjacentPos GetRandomUnconnectedCellPos() const;
		ILINE int GetNumConnectedCellCount() const { return m_iConnectedCellCount; }
		ILINE IFlashVariableObject* GetRootObject() const { return m_pRoot; }
		void SetPos(const Vec2& pos) { m_pos = pos; }
		ILINE const Vec2& GetPos() const { return m_pos; }

	private:
		CryFixedArray<CVirusCell*, eVirusCellAdjacentPos_NUM> m_connections;
		IFlashVariableObject* m_pRoot;
		Vec2 m_pos;
		int m_iConnectedCellCount;
	};

	typedef std::vector<CVirusCell*> TActiveVirusCells;

	class CVirus
	{
		friend class CVirusGrowth;
		friend class CNormalVirusGrowth;
		friend class CFastVirusGrowth;
		friend class CDecryptionMinigameViruses;

	public:
		CVirus()
			: m_fTotalTime(0.0f)
			, m_fCurTime(0.0f)
			, m_fGrowthUpdateTime(0.0f)
			, m_iCodeComplexity(0)
			, m_state(eEVirusState_None)
			, m_pCoreCell(NULL)
			, m_pVirusGrowth(NULL)
			, m_iDataIndex(0)
			, m_bAttached(false)
		{
		}

		~CVirus()
		{
			Deinit();
		}
		bool InitFromFlashPlayer(IFlashPlayer* pFlashplayer, const int iDataIndex);
		void DeinitFlashResources();
		void Deinit();
		void Clear();
		void Update(const float fUpdateTIme);
		int GetCodeComplexity() const { return m_iCodeComplexity; }
		void SetState(const EVirusState state, CVirusCell* pSingleCellToSet = NULL);
		ILINE EVirusState GetState() const { return m_state; }
		void SetAttached(const bool bAttached) { m_bAttached = bAttached; }
		ILINE bool IsAttached() const { return m_bAttached; }
		ILINE float GetTotalTime() const { return m_fTotalTime; }
		ILINE const CDecryptionMinigameBarrierIndices& GetIndices() const { return m_indices; }

	private:
		void GotoAndPlay(const char* szFrame);
		void SetVisible(const bool bVisible);

		TActiveVirusCells m_activeCells;
		CDecryptionMinigameBarrierIndices m_indices;
		CVirusCell*				m_pCoreCell;
		CVirusGrowth*			m_pVirusGrowth;
		float							m_fTotalTime;
		float							m_fCurTime;
		float							m_fGrowthUpdateTime;
		EDecryptionMinigameVirusType m_virusType;
		EVirusState				m_state;
		int								m_iCodeComplexity;
		int								m_iDataIndex;
		bool							m_bAttached;
	};

	class CVirusGrowth
	{
	public:
		CVirusGrowth(CDecryptionMinigameViruses* pViruses)
		: m_pViruses(pViruses)
		{
		}
		virtual ~CVirusGrowth() {}

		virtual void Grow(CVirus* pVirus, const float fUpdateTime) = 0;
		virtual float GetCurrentGrowthRateTime(CVirus* pVirus) = 0;

	protected:
		CDecryptionMinigameViruses* m_pViruses;
	};

	class CFastVirusGrowth : public CVirusGrowth
	{
	public:
		CFastVirusGrowth(CDecryptionMinigameViruses* pViruses) : CVirusGrowth(pViruses)
		{}
		virtual ~CFastVirusGrowth() {}

		virtual void Grow(CVirus* pVirus, const float fUpdateTime);
		virtual float GetCurrentGrowthRateTime(CVirus* pVirus);
	};

	class CNormalVirusGrowth : public CVirusGrowth
	{
	public:
		CNormalVirusGrowth(CDecryptionMinigameViruses* pViruses) : CVirusGrowth(pViruses)
		{}
		virtual ~CNormalVirusGrowth() {}

		virtual void Grow(CVirus* pVirus, const float fUpdateTime);
		virtual float GetCurrentGrowthRateTime(CVirus* pVirus);
	};

public:
	CDecryptionMinigameViruses();
	~CDecryptionMinigameViruses();

	bool InitFromFlashPlayer(IFlashPlayer* pFlashplayer);
	void DeinitFlashResources();
	void Deinit();
	void Clear();
	void Update(const float fFrameTime);
	CVirus* AddVirus(const CDecryptionMinigameBarrierIndices& barrierIndices,
								   const int iCodeComplexity,
								   const float fTime, 
								   const EDecryptionMinigameVirusType virusType, 
								   const EDecryptionMinigameVirusGrowthType growthType);
	CVirus* GetVirusByIndices(const CDecryptionMinigameBarrierIndices& barrierIndices);
	CVirus* GetVirusByDataIndex(const int iDataIndex);
	CVirus* GetNextUnattachedActiveVirus() const;
	bool DestroyVirus(const CDecryptionMinigameBarrierIndices& barrierIndices);
	ILINE int GetNumActiveViruses() const { return (int)m_activeViruses.size(); }
	ILINE int GetNumFreeViruses() const { return (int)m_freeViruses.size(); }
	ILINE int GetNumFreeVirusCells() const { return (int)m_freeCells.size(); }
	ILINE bool HasSuccessfulVirus() const { return m_bHasSuccessfulVirus; }
	bool OnVirusDestroyComplete(const int iDataIndex);
	bool AddVirusCell(CVirus* pVirus, CVirusCell* pSourceCell, const EVirusCellAdjacentPos pos);
	EDecryptionMinigameVirusGrowthType GetNextGrowthType(const EDecryptionMinigameVirusType virusType) const;

private:
	void ClearVirusCells(CVirus* pVirus);

	typedef std::list<CVirus*> TViruses;
	typedef std::list<CVirusCell*> TVirusCells;

	TViruses m_activeViruses;
	TViruses m_freeViruses;
	TVirusCells m_freeCells;
	CryFixedArray<CVirusGrowth*, eDecryptionMinigameVirusGrowthType_NumTypes> m_growthTypes;
	bool m_bHasSuccessfulVirus;
};

//////////////////////////////////////////////////////////////////////////

#endif // __DECRYPTIONMINIGAME_VIRUSES_H__
