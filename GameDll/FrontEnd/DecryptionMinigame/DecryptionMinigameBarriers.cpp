#include "StdAfx.h"

#include "FrontEnd/DecryptionMinigame/DecryptionMinigameBarriers.h"

#include "IFlashPlayer.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"
#include "HUD/HUDUtils.h"

//////////////////////////////////////////////////////////////////////////


//////////////////////////////////////////////////////////////////////////

CDecryptionMinigameBarriers::~CDecryptionMinigameBarriers()
{
	Deinit();
}

bool CDecryptionMinigameBarriers::InitFromFlashPlayer(IFlashPlayer* pFlashplayer)
{
	CRY_ASSERT(pFlashplayer != NULL);
	if (pFlashplayer)
	{
		const CDecryptionMinigameSettings& settings = CDecryptionMinigameSettings::GetInstance();
		const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = settings.m_generalSettings;
		const int iNumBarriersHorizontal = generalSettings.m_iBarriersNumHorizontal;
		const int iNumBarriersVertical = generalSettings.m_iBarriersNumVertical;
		const int iNumBarriers = iNumBarriersHorizontal * iNumBarriersVertical;

		m_barriers.resize(iNumBarriers);
		m_randomizedBarriers.reserve(iNumBarriers);
		int iCurNum = 0;
		CryFixedStringT<64> formatStr;
		SFlashDisplayInfo displayInfo;

		// Need outer pos to add to the inner element pos
		IFlashVariableObject* pBarrierContainerObject = NULL;
		FE_FLASHVAROBJ_REG(pFlashplayer, DECRYPTIONMINIGAME_PATH_SET("Hexagon_Background"), pBarrierContainerObject);
		pBarrierContainerObject->GetDisplayInfo(displayInfo);
		const Vec2 outerPos(displayInfo.GetX(), displayInfo.GetY());

		for (int iVertical = 0; iVertical < iNumBarriersVertical; iVertical++)
		{
			for (int iHorizontal = 0; iHorizontal < iNumBarriersHorizontal; iHorizontal++)
			{
				const int iIndex = iVertical*iNumBarriersHorizontal + iHorizontal;
				SBarrier& barrier = m_barriers[iIndex];
				CDecryptionMinigameBarrierIndices& indices = barrier.m_indices;
				indices.m_iX = iHorizontal;
				indices.m_iY = iVertical;
				IFlashVariableObject* pBarrierObject = NULL;
				formatStr.Format("%s.Hexagon_Background.barrier_%d", DECRYPTIONMINIGAME_PATH_NO_POSTFIX, iCurNum);
				FE_FLASHVAROBJ_REG(pFlashplayer, formatStr.c_str(), pBarrierObject);
				pBarrierObject->SetVisible(true);
				barrier.m_pRoot = pBarrierObject;
				pBarrierObject->GetDisplayInfo(displayInfo);
				indices.m_vPos = outerPos;
				indices.m_vPos.x += displayInfo.GetX();
				indices.m_vPos.y += displayInfo.GetY();
				m_randomizedBarriers.push_back(&barrier);

				iCurNum++;
			}
		}

		FE_FLASHOBJ_SAFERELEASE(pBarrierContainerObject);

		std::random_shuffle(m_randomizedBarriers.begin(), m_randomizedBarriers.end());

		return true;
	}

	return false;
}

void CDecryptionMinigameBarriers::DeinitFlashResources()
{
	const int iNumBarriers = (int)m_barriers.size();
	for (int i = 0; i < iNumBarriers; i++)
	{
		FE_FLASHOBJ_SAFERELEASE(m_barriers[i].m_pRoot);
	}

	m_randomizedBarriers.clear();
	m_barriers.clear();
}

void CDecryptionMinigameBarriers::Deinit()
{
	DeinitFlashResources();
}

void CDecryptionMinigameBarriers::Clear()
{
	const int iNumBarriers = (int)m_barriers.size();
	for (int i = 0; i < iNumBarriers; i++)
	{
		SBarrier& barrier = m_barriers[i];
		barrier.m_pRoot->SetVisible(false);
		barrier.m_fCurTime = 0.0f;
		barrier.m_fDestroyDelay = 0.0f;
		barrier.m_state = eBarrierState_Idle;
	}
}

CDecryptionMinigameBarriers::SBarrier* CDecryptionMinigameBarriers::AttachAndGetNextBarrier()
{
	const int iNumBarriers = (int)m_randomizedBarriers.size();
	SBarrier* pFoundNext = NULL;
	for (int i = 0; i < iNumBarriers; i++)
	{
		SBarrier& barrier = m_barriers[i];
		if (barrier.m_state == eBarrierState_Idle)
		{
			pFoundNext = &barrier;
			break;
		}
	}

	if (pFoundNext != NULL)
	{
		pFoundNext->m_state = eBarrierState_Attached;
	}

	return pFoundNext;
}

bool CDecryptionMinigameBarriers::DestroyBarrier(const CDecryptionMinigameBarrierIndices& indices)
{
	SBarrier* pBarrier = GetBarrierByIndices(indices);
	CRY_ASSERT(pBarrier != NULL);
	if (pBarrier)
	{
		CRY_ASSERT(pBarrier->m_state == eBarrierState_Attached);
		pBarrier->m_state = eBarrierState_Destroyed;
		pBarrier->m_pRoot->GotoAndPlay("destroy");
		return true;
	}

	return false;
}

CDecryptionMinigameBarriers::SBarrier* CDecryptionMinigameBarriers::GetBarrierByIndices(const CDecryptionMinigameBarrierIndices& indices)
{
	const CDecryptionMinigameSettings& settings = CDecryptionMinigameSettings::GetInstance();
	const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = settings.m_generalSettings;
	const int iNumBarriersHorizontal = generalSettings.m_iBarriersNumHorizontal;
	const int iNumBarriersVertical = generalSettings.m_iBarriersNumVertical;

	const int iIndex = indices.m_iY*iNumBarriersHorizontal + indices.m_iX;

	const bool bValidIndex = iIndex >= 0 && iIndex < (int)m_barriers.size();
	CRY_ASSERT(bValidIndex);
	if (bValidIndex)
	{
		return &m_barriers[iIndex];
	}

	return NULL;
}

const CDecryptionMinigameBarriers::SBarrier* CDecryptionMinigameBarriers::GetBarrierByIndices(const CDecryptionMinigameBarrierIndices& indices) const
{
	const CDecryptionMinigameSettings& settings = CDecryptionMinigameSettings::GetInstance();
	const CDecryptionMinigameSettings::SGeneralSettings& generalSettings = settings.m_generalSettings;
	const int iNumBarriersHorizontal = generalSettings.m_iBarriersNumHorizontal;
	const int iNumBarriersVertical = generalSettings.m_iBarriersNumVertical;

	const int iIndex = indices.m_iY*iNumBarriersHorizontal + indices.m_iX;

	const bool bValidIndex = iIndex >= 0 && iIndex < (int)m_barriers.size();
	CRY_ASSERT(bValidIndex);
	if (bValidIndex)
	{
		return &m_barriers[iIndex];
	}

	return NULL;
}

CDecryptionMinigameBarriers::SBarrier* CDecryptionMinigameBarriers::GetBarrierByDataIndex(const int iDataIndex)
{
	SBarrier* pFound = NULL;
	if (iDataIndex != -1)
	{
		const int iNumBarriers = (int)m_barriers.size();
		for (int i = 0; i < iNumBarriers; i++)
		{
			SBarrier& barrier = m_barriers[i];
			if (barrier.m_iDataIndex == iDataIndex)
			{
				pFound = &barrier;
				break;
			}
		}
	}

	return pFound;
}

const CDecryptionMinigameBarriers::SBarrier* CDecryptionMinigameBarriers::GetBarrierByDataIndex(const int iDataIndex) const
{
	const SBarrier* pFound = NULL;
	if (iDataIndex != -1)
	{
		const int iNumBarriers = (int)m_barriers.size();
		for (int i = 0; i < iNumBarriers; i++)
		{
			const SBarrier& barrier = m_barriers[i];
			if (barrier.m_iDataIndex == iDataIndex)
			{
				pFound = &barrier;
				break;
			}
		}
	}

	return pFound;
}

int CDecryptionMinigameBarriers::GetNumFreeBarriers() const
{
	int iNumFree = 0;

	const int iNumBarriers = (int)m_barriers.size();
	for (int i = 0; i < iNumBarriers; i++)
	{
		const SBarrier& barrier = m_barriers[i];
		if (barrier.m_state == eBarrierState_Idle)
		{
			iNumFree++;
		}
	}

	return iNumFree;
}

int CDecryptionMinigameBarriers::GetNumRemainingBarriers() const
{
	int iNumRemaining = 0;

	const int iNumBarriers = (int)m_barriers.size();
	for (int i = 0; i < iNumBarriers; i++)
	{
		const SBarrier& barrier = m_barriers[i];
		if (barrier.m_state != eBarrierState_Destroyed)
		{
			iNumRemaining++;
		}
	}

	return iNumRemaining;
}

//////////////////////////////////////////////////////////////////////////
