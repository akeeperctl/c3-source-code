#include "StdAfx.h"

#include "FrontEnd/DecryptionMinigame/DecryptionMinigameViruses.h"

#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "HUD/HUDUtils.h"

//////////////////////////////////////////////////////////////////////////

#define VIRUSCELL_PATH "InputAreaContainer.VirusCell_"

//////////////////////////////////////////////////////////////////////////

void CDecryptionMinigameViruses::CNormalVirusGrowth::Grow(CVirus* pVirus, const float fUpdateTime)
{
	CRY_ASSERT(pVirus);
	if (pVirus)
	{
		int iNumFreeVirusCells = m_pViruses->GetNumFreeVirusCells();
		if (iNumFreeVirusCells) // Don't do anything if no free cells
		{
			const float fCurUpdateTime = pVirus->m_fGrowthUpdateTime + fUpdateTime;

			if (fCurUpdateTime >= GetCurrentGrowthRateTime(pVirus))
			{
				pVirus->m_fGrowthUpdateTime = 0.0f;

				// Want to add around core, and then go out a level
				CVirusCell* pPrevCell = pVirus->m_pCoreCell;
				CVirusCell* pCurrentCell = pPrevCell;
				int iNumConnectedCellCount = pCurrentCell->GetNumConnectedCellCount();
				CRY_ASSERT(iNumConnectedCellCount <= eVirusCellAdjacentPos_NUM);
				while (iNumConnectedCellCount == eVirusCellAdjacentPos_NUM)
				{
					int iNextPos = (int)Random(eVirusCellAdjacentPos_NUM);
					CVirusCell* pNextCell = pCurrentCell->GetConnectedCell((EVirusCellAdjacentPos)iNextPos);
					CRY_ASSERT(pNextCell != NULL);
					if (pNextCell == pPrevCell) // Don't go back
					{
						iNextPos = (iNextPos + 1)%eVirusCellAdjacentPos_NUM; // Next one is safe
						pNextCell = pCurrentCell->GetConnectedCell((EVirusCellAdjacentPos)iNextPos);
						CRY_ASSERT(pNextCell != pPrevCell);
					}

					pPrevCell = pCurrentCell;
					pCurrentCell = pNextCell;
					iNumConnectedCellCount = pCurrentCell->GetNumConnectedCellCount();
				}

				CRY_ASSERT(iNumConnectedCellCount < eVirusCellAdjacentPos_NUM);
				if (iNumConnectedCellCount < eVirusCellAdjacentPos_NUM)
				{
					const EVirusCellAdjacentPos randomUnconnectedCellPos = pCurrentCell->GetRandomUnconnectedCellPos();
					m_pViruses->AddVirusCell(pVirus, pCurrentCell, randomUnconnectedCellPos);
				}
			}
			else
			{
				pVirus->m_fGrowthUpdateTime = fCurUpdateTime;
			}
		}
	}
}

float CDecryptionMinigameViruses::CNormalVirusGrowth::GetCurrentGrowthRateTime(CVirus* pVirus)
{
	CRY_ASSERT(pVirus);
	if (pVirus)
	{
		CDecryptionMinigameSettings& settings = CDecryptionMinigameSettings::GetInstance();
		const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = settings.m_generalSettings;

		const EVirusState state = pVirus->GetState();
		if (state == eEVirusState_Early)
		{
			return generalSettings.m_fVirusNormalGrowRateEarly;
		}
		else if (state == eEVirusState_Medium)
		{
			return generalSettings.m_fVirusNormalGrowRateMedium;
		}
		else // Critical
		{
			return generalSettings.m_fVirusNormalGrowRateCritical;
		}
	}

	return -1.0f;
}

//////////////////////////////////////////////////////////////////////////

void CDecryptionMinigameViruses::CFastVirusGrowth::Grow(CDecryptionMinigameViruses::CVirus* pVirus, const float fUpdateTime)
{
	CRY_ASSERT(pVirus);
	if (pVirus)
	{
		int iNumFreeVirusCells = m_pViruses->GetNumFreeVirusCells();
		if (iNumFreeVirusCells) // Don't do anything if no free cells
		{
			const float fCurUpdateTime = pVirus->m_fGrowthUpdateTime + fUpdateTime;
			if (fCurUpdateTime >= GetCurrentGrowthRateTime(pVirus))
			{
				pVirus->m_fGrowthUpdateTime = 0.0f;

				// Add a bit around core, and then go out a level
				CVirusCell* pPrevCell = pVirus->m_pCoreCell;
				CVirusCell* pCurrentCell = pPrevCell;
				CRY_ASSERT(pCurrentCell != NULL);
				int iNextPos = (int)Random(eVirusCellAdjacentPos_NUM);
				int iCurCellConnectionCount = pCurrentCell->GetNumConnectedCellCount();
				
				// First move outward to a cell that isn't populated enough
				while (iCurCellConnectionCount >= 3) // Ensures that adds 2 connecting cells before venturing out (Backwards adds a cell count)
				{
					CVirusCell* pNextCell = pCurrentCell->GetConnectedCell((EVirusCellAdjacentPos)iNextPos);
					if (pNextCell && pNextCell != pPrevCell) // Found a cell, but don't go backwards
					{
						pPrevCell = pCurrentCell;
						pCurrentCell = pNextCell;
						iCurCellConnectionCount = pCurrentCell->GetNumConnectedCellCount();
						iNextPos = (int)Random(eVirusCellAdjacentPos_NUM);
					}
					else // Need to iterate till find connected cell which isn't way back
					{
						iNextPos = (iNextPos + 1)%eVirusCellAdjacentPos_NUM;
					}
				}

				CRY_ASSERT(pCurrentCell != NULL);
				CRY_ASSERT(pCurrentCell->GetNumConnectedCellCount() < eVirusCellAdjacentPos_NUM);

				// Now pCurrentCell is target, find random unconnected direction to attach to
				const EVirusCellAdjacentPos randomUnconnectedCellPos = pCurrentCell->GetRandomUnconnectedCellPos();
				m_pViruses->AddVirusCell(pVirus, pCurrentCell, (EVirusCellAdjacentPos)randomUnconnectedCellPos);
			}
			else
			{
				pVirus->m_fGrowthUpdateTime = fCurUpdateTime;
			}
		}
	}
}

float CDecryptionMinigameViruses::CFastVirusGrowth::GetCurrentGrowthRateTime(CVirus* pVirus)
{
	CRY_ASSERT(pVirus);
	if (pVirus)
	{
		CDecryptionMinigameSettings& settings = CDecryptionMinigameSettings::GetInstance();
		const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = settings.m_generalSettings;

		const EVirusState state = pVirus->GetState();
		if (state == eEVirusState_Early)
		{
			return generalSettings.m_fVirusFastGrowRateEarly;
		}
		else if (state == eEVirusState_Medium)
		{
			return generalSettings.m_fVirusFastGrowRateMedium;
		}
		else // Critical
		{
			return generalSettings.m_fVirusFastGrowRateCritical;
		}
	}

	return -1.0f;
}

//////////////////////////////////////////////////////////////////////////

bool CDecryptionMinigameViruses::CVirusCell::InitFromFlashPlayer(IFlashPlayer* pFlashplayer, const int iDataIndex)
{
	CRY_ASSERT(pFlashplayer != NULL);
	if (pFlashplayer)
	{
		CryFixedStringT<DECRYPTIONMINIGAME_FORMATSTRLENGTH> formatPath;
		formatPath.Format("%s%d", DECRYPTIONMINIGAME_PATH_SET(VIRUSCELL_PATH), iDataIndex);
		FE_FLASHVAROBJ_REG(pFlashplayer, formatPath.c_str(), m_pRoot);
		m_pRoot->SetVisible(false);

		return true;
	}

	return false;
}

void CDecryptionMinigameViruses::CVirusCell::DeinitFlashResources()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRoot);
}

void CDecryptionMinigameViruses::CVirusCell::Deinit()
{
	Clear();
	DeinitFlashResources();
}

void CDecryptionMinigameViruses::CVirusCell::Clear()
{
	for (int i = 0; i < eVirusCellAdjacentPos_NUM; i++)
	{
		m_connections[i] = NULL;
	}

	m_iConnectedCellCount = 0;
	if (m_pRoot)
	{
		m_pRoot->SetVisible(false);
	}
}

bool CDecryptionMinigameViruses::CVirusCell::Connect(CVirusCell* pCell, const EVirusCellAdjacentPos pos)
{
	CRY_ASSERT(pCell != NULL);
	if (pCell)
	{
		CVirusCell* pCurrentCellContents = m_connections[pos];
		CRY_ASSERT(pCurrentCellContents == NULL);
		if (pCurrentCellContents == NULL)
		{
			m_connections[pos] = pCell;

			// Connect in opposite direction
			pCell->SetBackConnection(this, pos);

			m_iConnectedCellCount++;

			Vec2 curPos(m_pos.x,m_pos.y);

			CDecryptionMinigameSettings& settings = CDecryptionMinigameSettings::GetInstance();
			const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = settings.m_generalSettings;
			curPos += generalSettings.m_virusAdjPositions[pos];

			SFlashDisplayInfo displayInfo;
			displayInfo.SetX(curPos.x);
			displayInfo.SetY(curPos.y);
			IFlashVariableObject* pCellRootObject = pCell->GetRootObject();
			CRY_ASSERT(pCellRootObject != NULL);
			pCellRootObject->SetDisplayInfo(displayInfo);
			pCell->SetPos(curPos);

			return true;
		}
		else
		{
			GameWarning("CDecryptionMinigameViruses::CVirusCell::Connect: Trying to connect already connected cell");
		}
	}

	return false;
}

bool CDecryptionMinigameViruses::CVirusCell::SetBackConnection(CVirusCell* pVirusCell, const EVirusCellAdjacentPos pos)
{
	CRY_ASSERT(pVirusCell);
	if (pVirusCell)
	{
		EVirusCellAdjacentPos backPos;
		if (pos == eVirusCellAdjacentPos_Down)
		{
			backPos = eVirusCellAdjacentPos_Up;
		}
		else if (pos == eVirusCellAdjacentPos_DownLeft)
		{
			backPos = eVirusCellAdjacentPos_UpRight;
		}
		else if (pos == eVirusCellAdjacentPos_DownRight)
		{
			backPos = eVirusCellAdjacentPos_UpLeft;
		}
		else if (pos == eVirusCellAdjacentPos_Up)
		{
			backPos = eVirusCellAdjacentPos_Down;
		}
		else if (pos == eVirusCellAdjacentPos_UpRight)
		{
			backPos = eVirusCellAdjacentPos_DownLeft;
		}
		else // eVirusCellAdjacentPos_UpLeft
		{
			backPos = eVirusCellAdjacentPos_DownRight;
		}

		m_connections[backPos] = pVirusCell;
		m_iConnectedCellCount++;

		return true;
	}

	return false;
}

CDecryptionMinigameViruses::CVirusCell* CDecryptionMinigameViruses::CVirusCell::GetConnectedCell(const EVirusCellAdjacentPos pos) const
{
	return m_connections[pos];
}

EVirusCellAdjacentPos CDecryptionMinigameViruses::CVirusCell::GetRandomUnconnectedCellPos() const
{
	CRY_ASSERT(m_iConnectedCellCount < eVirusCellAdjacentPos_NUM);
	EVirusCellAdjacentPos pos = eVirusCellAdjacentPos_Down;
	if (m_iConnectedCellCount < eVirusCellAdjacentPos_NUM)
	{
		int iNumTimesChecked = 0; // Safeguard infinite loop incase incorrectly set
		int iIndexToCheck = (int)Random(eVirusCellAdjacentPos_NUM - 1);
		while (iNumTimesChecked < eVirusCellAdjacentPos_NUM)
		{
			iNumTimesChecked++;
			CRY_ASSERT(iIndexToCheck >= 0 && iIndexToCheck < eVirusCellAdjacentPos_NUM);
			EVirusCellAdjacentPos indexToCheckType = (EVirusCellAdjacentPos)iIndexToCheck;
			CVirusCell* pCellToCheck = m_connections[indexToCheckType];
			if (pCellToCheck != NULL)
			{
				iIndexToCheck = (iIndexToCheck + 1)%eVirusCellAdjacentPos_NUM;
			}
			else
			{
				pos = indexToCheckType;
				break;
			}
		}
	}

	return pos;
}

//////////////////////////////////////////////////////////////////////////

bool CDecryptionMinigameViruses::CVirus::InitFromFlashPlayer(IFlashPlayer* pFlashplayer, const int iDataIndex)
{
	m_iDataIndex = iDataIndex;

	return true;
}

void CDecryptionMinigameViruses::CVirus::DeinitFlashResources()
{
	if (m_pCoreCell)
	{
		m_pCoreCell->DeinitFlashResources();
		SAFE_DELETE(m_pCoreCell);
	}
}

void CDecryptionMinigameViruses::CVirus::Deinit()
{
	DeinitFlashResources();
}

void CDecryptionMinigameViruses::CVirus::Clear()
{
	SetState(eEVirusState_None);
	m_pCoreCell->Clear();
	m_fCurTime = 0.0f;
	m_fGrowthUpdateTime = 0.0f;
	SetAttached(false);
}

void CDecryptionMinigameViruses::CVirus::Update(const float fUpdateTIme)
{
	switch (m_state)
	{
	case eEVirusState_Early:
	case eEVirusState_Medium:
	case eEVirusState_Critical:
		{
			const float fCurUpdateTime = m_fCurTime + fUpdateTIme;

			const CDecryptionMinigameSettings& settings = CDecryptionMinigameSettings::GetInstance();
			const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = settings.m_generalSettings;

			if (fCurUpdateTime < m_fTotalTime)
			{
				// Update visual state
				const float fTimeRemaining = m_fTotalTime - fCurUpdateTime;
				if (fTimeRemaining <= generalSettings.m_fCriticalTimeRemaining)
				{
					SetState(eEVirusState_Critical);
				}
				else if (fTimeRemaining <= generalSettings.m_fMediumTimeRemaining)
				{
					SetState(eEVirusState_Medium);
				}
				else
				{
					SetState(eEVirusState_Early);
				}

				// Grow virus
				CRY_ASSERT(m_pVirusGrowth != NULL);
				if (m_pVirusGrowth)
				{
					m_pVirusGrowth->Grow(this, fUpdateTIme);
				}
			}
			else
			{
				SetState(eEVirusState_Succeed);
			}

			m_fCurTime = fCurUpdateTime;
		}
		break;
	}
}

void CDecryptionMinigameViruses::CVirus::SetState(const EVirusState state, CVirusCell* pSingleCellToSet)
{
	const bool bSingleCellToSet = pSingleCellToSet != NULL;
	if (m_state != state || bSingleCellToSet)
	{
		CryFixedStringT<16> frameName;
		if (m_virusType == eDecryptionMinigameVirusType_Normal)
		{
			frameName = "slow_";
		}
		else
		{
			frameName = "fast_";
		}

		bool bSetVisible = true;

		switch(state)
		{
		case eEVirusState_None:
			{
				frameName = "";
				bSetVisible = false;
			}
			break;
		case eEVirusState_Early:
			{
				frameName.append("normal");
			}
			break;
		case eEVirusState_Medium:
			{
				frameName.append("medium");
			}
			break;
		case eEVirusState_Critical:
			{
				frameName.append("critical");
			}
			break;
		case eEVirusState_Destroy:
			{
				frameName.append("destroy");
			}
			break;
		case eEVirusState_Succeed:
			{
				frameName.append("success");
				
			}
			break;
		};

		if (!bSingleCellToSet)
		{
			SetVisible(bSetVisible);
			if (!frameName.empty())
			{
				GotoAndPlay(frameName.c_str());
			}

			m_state = state;
		}
		else
		{
			pSingleCellToSet->m_pRoot->SetVisible(bSetVisible);
			if (!frameName.empty())
			{
				pSingleCellToSet->m_pRoot->GotoAndPlay(frameName.c_str());
			}
		}
	}
}

void CDecryptionMinigameViruses::CVirus::GotoAndPlay(const char* szFrame)
{
	m_pCoreCell->m_pRoot->GotoAndPlay(szFrame);

	const int iNumActiveCells = m_activeCells.size();
	for (int i = 0; i < iNumActiveCells; i++)
	{
		CVirusCell* pVirusCell = m_activeCells[i];
		CRY_ASSERT(pVirusCell != NULL);
		pVirusCell->m_pRoot->GotoAndPlay(szFrame);
	}
}

void CDecryptionMinigameViruses::CVirus::SetVisible(const bool bVisible)
{
	m_pCoreCell->m_pRoot->SetVisible(bVisible);

	const int iNumActiveCells = m_activeCells.size();
	for (int i = 0; i < iNumActiveCells; i++)
	{
		CVirusCell* pVirusCell = m_activeCells[i];
		CRY_ASSERT(pVirusCell != NULL);
		pVirusCell->m_pRoot->SetVisible(bVisible);
	}
}

//////////////////////////////////////////////////////////////////////////

CDecryptionMinigameViruses::CDecryptionMinigameViruses()
: m_bHasSuccessfulVirus(false)
{
	// Order follows enum: EDecryptionMinigameVirusGrowthType
	CVirusGrowth* pVirusGrowth = new CNormalVirusGrowth(this);
	m_growthTypes.push_back(pVirusGrowth);
	pVirusGrowth = new CFastVirusGrowth(this);
	m_growthTypes.push_back(pVirusGrowth);
}

CDecryptionMinigameViruses::~CDecryptionMinigameViruses()
{
	Deinit();
}

bool CDecryptionMinigameViruses::InitFromFlashPlayer(IFlashPlayer* pFlashplayer)
{
	const CDecryptionMinigameSettings& settings = CDecryptionMinigameSettings::GetInstance();
	const int iMaxViruses = settings.m_generalSettings.m_iMaxViruses;
	const int iMaxNumVirusCells = settings.m_generalSettings.m_iMaxNumVirusCells;

	pFlashplayer->Invoke1(DECRYPTIONMINIGAME_PATH_SET("addVirusCells"), SFlashVarValue(iMaxNumVirusCells));
	pFlashplayer->Advance(0.0f);

	CRY_ASSERT(iMaxViruses <= iMaxNumVirusCells);
	if (iMaxViruses <= iMaxNumVirusCells)
	{
		// Create the cells
		for (int i = 0; i < iMaxNumVirusCells; i++)
		{
			CVirusCell* pVirusCell = new CVirusCell();
			CRY_ASSERT(pVirusCell != NULL);

			bool bResult = pVirusCell->InitFromFlashPlayer(pFlashplayer, i);
			CRY_ASSERT(bResult);
			if (bResult)
			{
				// If can, init virus, and assign the core cell
				if (i >= iMaxViruses)
				{
					m_freeCells.push_back(pVirusCell);
				}
				else
				{
					CVirus* pVirus = new CVirus();
					CRY_ASSERT(pVirus != NULL);

					bResult = pVirus->InitFromFlashPlayer(pFlashplayer, i);
					CRY_ASSERT(bResult);
					if (bResult)
					{
						pVirus->m_pCoreCell = pVirusCell;
						m_freeViruses.push_back(pVirus);
					}
					else
					{
						DeinitFlashResources();
						return false;
					}
				}
			}
			else
			{
				DeinitFlashResources();
				return false;
			}
		}

		return true;
	}

	GameWarning("CDecryptionMinigameViruses::InitFromFlashPlayer: MaxViruses > max # of cells");
	return false;
}

void CDecryptionMinigameViruses::DeinitFlashResources()
{
	Clear();

	// Deinit core cells
	TViruses::iterator virusesIter = m_freeViruses.begin();
	const TViruses::const_iterator virusesIterEnd = m_freeViruses.end();
	for (; virusesIter != virusesIterEnd; ++virusesIter)
	{
		CVirus* pVirus = *virusesIter;
		CRY_ASSERT(pVirus != NULL);
		pVirus->DeinitFlashResources();
		SAFE_DELETE(pVirus);
	}
	m_freeViruses.clear();

	// Deinit all free cells
	TVirusCells::iterator virusCellsIter = m_freeCells.begin();
	const TVirusCells::const_iterator virusCellsIterEnd = m_freeCells.end();
	for (; virusCellsIter != virusCellsIterEnd; ++virusCellsIter)
	{
		CVirusCell* pVirusCell = *virusCellsIter;
		CRY_ASSERT(pVirusCell != NULL);
		pVirusCell->DeinitFlashResources();
		SAFE_DELETE(pVirusCell);
	}
	m_freeCells.clear();
}

void CDecryptionMinigameViruses::Deinit()
{
	DeinitFlashResources();

	for (int i = 0; i < eDecryptionMinigameVirusGrowthType_NumTypes; i++)
	{
		CVirusGrowth* pVirusGrowth = m_growthTypes[i];
		CRY_ASSERT(pVirusGrowth != NULL);
		SAFE_DELETE(pVirusGrowth);
	}
	m_growthTypes.clear();
}

void CDecryptionMinigameViruses::Clear()
{
	TViruses::iterator virusesIter = m_activeViruses.begin();
	const TViruses::const_iterator virusesIterEnd = m_activeViruses.end();
	for (; virusesIter != virusesIterEnd; ++virusesIter)
	{
		CVirus* pVirus = *virusesIter;
		CRY_ASSERT(pVirus != NULL);
		ClearVirusCells(pVirus);

		pVirus->Clear();
		m_freeViruses.push_back(pVirus);
	}
	m_activeViruses.clear();

	m_bHasSuccessfulVirus = false;
}

void CDecryptionMinigameViruses::Update(const float fFrameTime)
{
	TViruses::iterator virusesIter = m_activeViruses.begin();
	const TViruses::const_iterator virusesIterEnd = m_activeViruses.end();
	for (; virusesIter != virusesIterEnd; ++virusesIter)
	{
		CVirus* pVirus = *virusesIter;
		CRY_ASSERT(pVirus != NULL);
		pVirus->Update(fFrameTime);

		if (pVirus->GetState() == eEVirusState_Succeed)
		{
			m_bHasSuccessfulVirus = true;
		}
	}
}

CDecryptionMinigameViruses::CVirus* CDecryptionMinigameViruses::AddVirus(const CDecryptionMinigameBarrierIndices& barrierIndices,
																																				 const int iCodeComplexity,
																																				 const float fTime, 
																																				 const EDecryptionMinigameVirusType virusType, 
																																				 const EDecryptionMinigameVirusGrowthType growthType)
{
	CRY_ASSERT(m_freeViruses.size() > 0); // Should be checking GetNumFreeViruses

	// Double check virus not already using those indices
	CDecryptionMinigameViruses::CVirus* pVirus = GetVirusByIndices(barrierIndices);
	CRY_ASSERT(pVirus == NULL);
	if (pVirus != NULL)
	{
		return NULL;
	}

	pVirus = m_freeViruses.back();
	CRY_ASSERT(pVirus != NULL);
	pVirus->m_indices = barrierIndices;
	pVirus->m_fCurTime = 0.0f;
	pVirus->m_fTotalTime = fTime;
	pVirus->m_iCodeComplexity = iCodeComplexity;
	pVirus->m_virusType = virusType;
	pVirus->m_pVirusGrowth = m_growthTypes[growthType];
	pVirus->SetState(eEVirusState_Early);

	// Set up core cell pos
	CDecryptionMinigameSettings& settings = CDecryptionMinigameSettings::GetInstance();
	const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = settings.m_generalSettings;
	Vec2 curPos(barrierIndices.m_vPos.x,barrierIndices.m_vPos.y);
	curPos += generalSettings.m_vBarrierToVirusPosOffset;
	SFlashDisplayInfo displayInfo;
	displayInfo.SetX(curPos.x);
	displayInfo.SetY(curPos.y);
	CVirusCell* pCoreCell = pVirus->m_pCoreCell;
	CRY_ASSERT(pCoreCell != NULL);
	IFlashVariableObject* pCoreCellRootObject = pCoreCell->GetRootObject();
	CRY_ASSERT(pCoreCellRootObject != NULL);
	pCoreCellRootObject->SetDisplayInfo(displayInfo);
	pCoreCell->SetPos(curPos);

	m_freeViruses.pop_back();
	m_activeViruses.push_back(pVirus);

	return pVirus;
}

CDecryptionMinigameViruses::CVirus* CDecryptionMinigameViruses::GetVirusByIndices(const CDecryptionMinigameBarrierIndices& barrierIndices)
{
	CVirus* pFoundVirus = NULL;
	TViruses::iterator virusesIter = m_activeViruses.begin();
	const TViruses::const_iterator virusesIterEnd = m_activeViruses.end();
	for (; virusesIter != virusesIterEnd; ++virusesIter)
	{
		CVirus* pVirus = *virusesIter;
		CRY_ASSERT(pVirus != NULL);
		if (pVirus->m_indices == barrierIndices)
		{
			pFoundVirus = pVirus;
			break;
		}
	}

	return pFoundVirus;
}

CDecryptionMinigameViruses::CVirus* CDecryptionMinigameViruses::GetVirusByDataIndex(const int iDataIndex)
{
	CVirus* pFoundVirus = NULL;
	TViruses::iterator virusesIter = m_activeViruses.begin();
	const TViruses::const_iterator virusesIterEnd = m_activeViruses.end();
	for (; virusesIter != virusesIterEnd; ++virusesIter)
	{
		CVirus* pVirus = *virusesIter;
		CRY_ASSERT(pVirus != NULL);
		if (pVirus->m_iDataIndex == iDataIndex)
		{
			pFoundVirus = pVirus;
			break;
		}
	}

	return pFoundVirus;
}

CDecryptionMinigameViruses::CVirus* CDecryptionMinigameViruses::GetNextUnattachedActiveVirus() const
{
	CVirus* pFoundVirus = NULL;
	TViruses::const_iterator virusesIter = m_activeViruses.begin();
	const TViruses::const_iterator virusesIterEnd = m_activeViruses.end();
	for (; virusesIter != virusesIterEnd; ++virusesIter)
	{
		CVirus* pVirus = *virusesIter;
		CRY_ASSERT(pVirus != NULL);
		if (!pVirus->IsAttached())
		{
			pFoundVirus = pVirus;
			break;
		}
	}

	return pFoundVirus;
}

bool CDecryptionMinigameViruses::DestroyVirus(const CDecryptionMinigameBarrierIndices& barrierIndices)
{
	CVirus* pVirus = GetVirusByIndices(barrierIndices);
	CRY_ASSERT(pVirus);
	if (pVirus)
	{
		pVirus->SetState(eEVirusState_Destroy);
		return true;
	}
	
	return false;
}

bool CDecryptionMinigameViruses::OnVirusDestroyComplete(const int iDataIndex)
{
	CVirus* pVirus = GetVirusByDataIndex(iDataIndex);
	CRY_ASSERT(pVirus != NULL);
	if (pVirus)
	{
		ClearVirusCells(pVirus);
		pVirus->Clear();
		m_freeViruses.push_back(pVirus);
		m_activeViruses.remove(pVirus);
		return true;
	}
	
	return false;
}

EDecryptionMinigameVirusGrowthType CDecryptionMinigameViruses::GetNextGrowthType(const EDecryptionMinigameVirusType virusType) const
{
	if (virusType == eDecryptionMinigameVirusType_Fast)
	{
		return eDecryptionMinigameVirusGrowthType_Fast;
	}
	else
	{
		return eDecryptionMinigameVirusGrowthType_Normal;
	}
}

void CDecryptionMinigameViruses::ClearVirusCells(CVirus* pVirus)
{
	CRY_ASSERT(pVirus);

	TActiveVirusCells& activeCells = pVirus->m_activeCells;
	TActiveVirusCells::iterator iter = activeCells.begin();
	const TActiveVirusCells::const_iterator iterEnd = activeCells.end();
	for (; iter != iterEnd; ++iter)
	{
		CVirusCell* pVirusCell = *iter;
		CRY_ASSERT(pVirusCell != NULL);
		pVirusCell->Clear();
		m_freeCells.push_back(pVirusCell);
	}
	activeCells.clear();
}

bool CDecryptionMinigameViruses::AddVirusCell(CVirus* pVirus, CVirusCell* pSourceCell, const EVirusCellAdjacentPos pos)
{
	CRY_ASSERT(pSourceCell);
	CRY_ASSERT(m_freeCells.size() > 0);

	if (m_freeCells.size() > 0)
	{
		CVirusCell* pFreeCell = m_freeCells.back();
		CRY_ASSERT(pFreeCell != NULL);
		bool bResult = pSourceCell->Connect(pFreeCell, pos);
		CRY_ASSERT(bResult);
		if (bResult)
		{
			pVirus->m_activeCells.push_back(pFreeCell);
			m_freeCells.pop_back();

			// Set state to be same as current cells
			pVirus->SetState(pVirus->GetState(), pFreeCell);
			return true;
		}
	}

	return false;
}