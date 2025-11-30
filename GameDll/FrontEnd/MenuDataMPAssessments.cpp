#include "StdAfx.h"

#include "FrontEnd/MenuDataMPAssessments.h"
#include "IFlashPlayer.h"
#include "SkillAssessments.h"
#include "HUD/HUD.h"
#include "HUD/HUDUtils.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontendUtils.h"
#include "FrontEnd/FrontEndDefines.h"



//////////////////////////////////////////////////////////////////////////


int32 CMenuMPOSAssessmentsCategories::s_chosenAssessmentCategory = -1;
CryFixedStringT<32> CMenuMPOSAssessmentsCategories::s_chosenAssessmentUIGroup;

CMenuMPOSAssessmentsCategories::CMenuMPOSAssessmentsCategories()
: m_pPlayer(NULL)
{
}

CMenuMPOSAssessmentsCategories::~CMenuMPOSAssessmentsCategories()
{
}

void CMenuMPOSAssessmentsCategories::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_nextScreen = paramNode->getAttr("nextScreen");
	}
}

void CMenuMPOSAssessmentsCategories::Close()
{
	m_pPlayer = NULL;
}

void CMenuMPOSAssessmentsCategories::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		m_pPlayer = pPlayer;
		pPlayer->Advance(0.f);
	}

	s_chosenAssessmentCategory = -1;
	s_chosenAssessmentUIGroup = "";

	if( CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments() )
	{
		const uint32 numSkillCategories = pSkillAssessments->GetSetCount();
		if( numSkillCategories )
		{
			typedef CryFixedArray< CryFixedStringT<32>, 16> TUIGroups;
			TUIGroups uiGroups;	// Store which UIGroups have already been parsed

			for (uint32 i = 0; i < numSkillCategories; i++)
			{
				if( const CSkillAssessments::SSet* pAssessmentCategory = pSkillAssessments->GetSet(i) )
				{
					if (pAssessmentCategory->m_uiVisible)
					{
						if (pAssessmentCategory->m_uiGroupName.empty())
						{
							if( pAssessmentCategory->m_locked )
							{
								SPPHaveUnlockedQuery results;
								results.getstring = true;
								CPlayerProgression::GetInstance()->HaveUnlockedByRank(eUT_Assessment, pAssessmentCategory->m_name, results, 0, 0, 0);

								if(results.reason == eUR_Rank)
								{
									FrontEndUtils::AddLockedButton( pPlayer, pAssessmentCategory->m_name.c_str(), results.unlockString, "", "", "", "", "mp_sa_cat_highlight_locked", i );
								}
								else
								{
									FrontEndUtils::AddLockedButton( pPlayer, pAssessmentCategory->m_name.c_str(), CHUDUtils::LocalizeString( "@ui_sa_cat_locked_tooltip", pAssessmentCategory->m_name.c_str(), NULL ), "", "", "", "", "mp_sa_cat_highlight_locked", i );
								}								
							}
							else if( pAssessmentCategory->m_newDisplay )
							{
								FrontEndUtils::AddNewButton( pPlayer, pAssessmentCategory->m_name.c_str(), CHUDUtils::LocalizeString( "@ui_sa_cat_tooltip", pAssessmentCategory->m_name.c_str(), NULL ), "mp_sa_cat_choose", i, false, "mp_sa_cat_highlight", i, true );
							}
							else
							{
								FrontEndUtils::AddButton( pPlayer, pAssessmentCategory->m_name.c_str(), CHUDUtils::LocalizeString( "@ui_sa_cat_tooltip", pAssessmentCategory->m_name.c_str(), NULL ), "mp_sa_cat_choose", i, false, "mp_sa_cat_highlight", i );
							}
						}
						else
						{
							bool bFound = false;

							TUIGroups::const_iterator iter = uiGroups.begin();
							TUIGroups::const_iterator end = uiGroups.end();
							while (iter != end)
							{
								const CryFixedStringT<32> &str = (*iter);
								if (str.compare(pAssessmentCategory->m_uiGroupName.c_str())==0)
								{
									bFound = true;
									break;
								}

								++iter;
							}

							if (!bFound)
							{
                bool locked = true;
								bool isNew = false;
                for (uint32 j = 0; j < numSkillCategories; j++)
                {
                  if( const CSkillAssessments::SSet* pSubAssessCat = pSkillAssessments->GetSet(j) )
                  {
                    if (pSubAssessCat->m_uiVisible && stricmp(pSubAssessCat->m_uiGroupName.c_str(),pAssessmentCategory->m_uiGroupName.c_str()) == 0 )
                    {
                      if( !pSubAssessCat->m_locked )
                      {
                        locked = false;

												if( pSubAssessCat->m_newDisplay )
												{
													isNew = true;
													break;
												}
                      }
                    }
                  }
                }
                
                if ( locked )
                {
									SPPHaveUnlockedQuery results;
									results.getstring = true;
									CPlayerProgression::GetInstance()->HaveUnlockedByRank(eUT_Assessment, pAssessmentCategory->m_name, results, 0, 0, 0);

									if(results.reason == eUR_Rank)
									{
										FrontEndUtils::AddLockedButton( pPlayer, pAssessmentCategory->m_uiGroupName.c_str(), results.unlockString, "mp_sa_uigroup_choose", pAssessmentCategory->m_uiGroupName.c_str(), "", "", "mp_sa_uigroup_highlight_locked", pAssessmentCategory->m_uiGroupName.c_str() );
									}
									else
									{
										FrontEndUtils::AddLockedButton( pPlayer, pAssessmentCategory->m_uiGroupName.c_str(), CHUDUtils::LocalizeString( "@ui_sa_cat_locked_tooltip", pAssessmentCategory->m_uiGroupName.c_str(), NULL ), "mp_sa_uigroup_choose", pAssessmentCategory->m_uiGroupName.c_str(), "", "", "mp_sa_uigroup_highlight_locked", pAssessmentCategory->m_uiGroupName.c_str() );
									}
                }
                else if ( isNew )
                {
								  FrontEndUtils::AddNewButton( pPlayer, pAssessmentCategory->m_uiGroupName.c_str(), CHUDUtils::LocalizeString( "@ui_sa_cat_tooltip", pAssessmentCategory->m_uiGroupName.c_str(), NULL ), "mp_sa_uigroup_choose", pAssessmentCategory->m_uiGroupName.c_str(), false, "mp_sa_uigroup_highlight", pAssessmentCategory->m_uiGroupName.c_str(), true );
                }
                else
                {
								  FrontEndUtils::AddButton( pPlayer, pAssessmentCategory->m_uiGroupName.c_str(), CHUDUtils::LocalizeString( "@ui_sa_cat_tooltip", pAssessmentCategory->m_uiGroupName.c_str(), NULL ), "mp_sa_uigroup_choose", pAssessmentCategory->m_uiGroupName.c_str(), false, "mp_sa_uigroup_highlight", pAssessmentCategory->m_uiGroupName.c_str() );
                }
                uiGroups.push_back(pAssessmentCategory->m_uiGroupName);
							}
						}
					}
				}
			}

			if (!uiGroups.empty())
			{
				ShowContextInfoForSet(-1, uiGroups.at(0).c_str(), false);
			}
		}
		else
		{
			CryLog("  Error: No assessment categories found");
		}
	}
}

void CMenuMPOSAssessmentsCategories::OnCommand(const char* command, const char* param)
{
	if (!command)
	{
		return;
	}

	if( !stricmp(command, "mp_sa_cat_choose") )
	{
		if( const CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments() )
		{
			// need to trigger a new `goto` action with
			if( CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu() )
			{
				s_chosenAssessmentCategory = atoi(param);
				s_chosenAssessmentUIGroup = "";
				pFlashMenu->Execute( CFlashFrontEnd::eFECMD_goto, "assessments" );
			}
		}
	}
	else if( !stricmp(command, "mp_sa_uigroup_choose") )
	{
		if( const CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments() )
		{
			// need to trigger a new `goto` action with
			if( CFlashFrontEnd *pFlashMenu = g_pGame->GetFlashMenu() )
			{
				s_chosenAssessmentCategory = -1;
				s_chosenAssessmentUIGroup = param;
				pFlashMenu->Execute( CFlashFrontEnd::eFECMD_goto, "assessments" );
			}
		}
	}
	else if( !stricmp(command, "mp_sa_cat_highlight") )
	{
		ShowContextInfoForSet(atoi(param), NULL, false);

		if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
		{
			pPadButtonDisplay->RemoveTemporaryButton("confirm");
		}
	}
	else if( !stricmp(command, "mp_sa_uigroup_highlight") )
	{
		ShowContextInfoForSet(-1, param, false);

		if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
		{
			pPadButtonDisplay->RemoveTemporaryButton("confirm");
		}
	}
	else if( !stricmp(command, "mp_sa_cat_highlight_locked") )
	{
		ShowContextInfoForSet(atoi(param), NULL, true);

		if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
		{
			pPadButtonDisplay->AddTemporaryButton("confirm","");
		}
	}
	else if( !stricmp(command, "mp_sa_uigroup_highlight_locked") )
	{
		ShowContextInfoForSet(-1, param, true);
		if (CPadButtonsDisplay *pPadButtonDisplay = g_pGame->GetFlashMenu()->GetPadButtonDisplay())
		{
			pPadButtonDisplay->AddTemporaryButton("confirm","");
		}
	}
}

void CMenuMPOSAssessmentsCategories::ShowContextInfoForSet( const int skillCategoryId, const char* skillCategoryUIGroup, const bool bLocked )
{
	if(!m_pPlayer)
	{
		return;
	}

	CryFixedStringT<32> setName;
	CryFixedStringT<32> setDescription;
	uint32 completeCount = 0, totalCount = 0;
	bool bFoundAssessment = false;

	CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments();
	if (pSkillAssessments)
	{
		const uint32 numSkillCategories = pSkillAssessments->GetSetCount();

		if (skillCategoryId>=0 && skillCategoryId<(int)numSkillCategories)
		{
			if( const CSkillAssessments::SSet* pAssessmentCategory = pSkillAssessments->GetSet( skillCategoryId ) )
			{
				if (pAssessmentCategory->m_uiVisible)
				{
					setName = pAssessmentCategory->m_name.c_str();
					setDescription = pAssessmentCategory->m_description.c_str();
					pSkillAssessments->GetAssessmentCountsInSet(pAssessmentCategory, &completeCount, &totalCount);
					bFoundAssessment = true;
				}
			}
		}
		else if (skillCategoryUIGroup)
		{
			setName = skillCategoryUIGroup;

			for (uint32 i = 0; i < numSkillCategories; i++)
			{
				if( const CSkillAssessments::SSet* pAssessmentCategory = pSkillAssessments->GetSet(i) )
				{
					if (pAssessmentCategory->m_uiVisible)
					{
						if( pAssessmentCategory->m_uiGroupName.compare(skillCategoryUIGroup)==0 )	// Same UI Group
						{
							if (setDescription.empty())	// assume all UIGroups have the same description set
							{
								setDescription = pAssessmentCategory->m_description.c_str();
							}

							pSkillAssessments->GetAssessmentCountsInSet(pAssessmentCategory, &completeCount, &totalCount);
							bFoundAssessment = true;
						}
					}
				}
			}
		}
	}

	IFlashVariableObject* pInfoBlock = NULL;
	FE_FLASHVAROBJ_REG( m_pPlayer, FRONTEND_SUBSCREEN_PATH_SET("InfoBlocks"), pInfoBlock );

	pInfoBlock->SetVisible(false);

	if (!bFoundAssessment)
	{
		FE_FLASHOBJ_SAFERELEASE( pInfoBlock );
		return;		// Invalid
	}

	pInfoBlock->SetVisible(true);

	IFlashVariableObject* pMainTL = NULL;
	IFlashVariableObject* pTitle = NULL;
	IFlashVariableObject* pBackground = NULL;
	IFlashVariableObject* pName = NULL;
	IFlashVariableObject* pDesc = NULL;
	IFlashVariableObject* pRemaining = NULL;
	IFlashVariableObject* pBar = NULL;
	IFlashVariableObject* pIcon = NULL;
	FE_FLASHVAROBJ_REG( m_pPlayer, FRONTEND_SUBSCREEN_PATH_SET("InfoBlocks.AssDesc"), pMainTL );
	FE_FLASHVAROBJ_REG( m_pPlayer, FRONTEND_SUBSCREEN_PATH_SET("InfoBlocks.Title"), pTitle );
	FE_FLASHVAROBJ_REG( m_pPlayer, FRONTEND_SUBSCREEN_PATH_SET("InfoBlocks.Background"), pBackground );
	FE_FLASHVAROBJ_REG( m_pPlayer, FRONTEND_SUBSCREEN_PATH_SET("InfoBlocks.AssDesc.Name.Text"), pName );
	FE_FLASHVAROBJ_REG( m_pPlayer, FRONTEND_SUBSCREEN_PATH_SET("InfoBlocks.AssDesc.Description.Text"), pDesc );
	FE_FLASHVAROBJ_REG( m_pPlayer, FRONTEND_SUBSCREEN_PATH_SET("InfoBlocks.AssDesc.Remaining.Text"), pRemaining );
	FE_FLASHVAROBJ_REG( m_pPlayer, FRONTEND_SUBSCREEN_PATH_SET("InfoBlocks.AssDesc.Bar"), pBar );
	FE_FLASHVAROBJ_REG( m_pPlayer, FRONTEND_SUBSCREEN_PATH_SET("InfoBlocks.Background.Icon"), pIcon );

	CryFixedStringT<256> formatString;

	pTitle->SetText(setName.c_str());
	pBackground->GotoAndStop(bLocked?"Locked":"Norm");
	pDesc->SetText(setDescription.c_str());

	pIcon->GotoAndStop("none");
	pIcon->GotoAndStop(setName.c_str());

	if (bLocked)
	{
		pMainTL->GotoAndStop("Locked");
		pName->SetText("@ui_sa_levels_complete");
		formatString.Format("%d / %d", 0, totalCount);
		pRemaining->SetText( formatString.c_str() );
	}
	else if (totalCount>0 && completeCount==totalCount)
	{
		pMainTL->GotoAndStop("Complete");
		pName->SetText("");
		pRemaining->SetText( "@ui_loadout_assessment_complete" );
	}
	else
	{
		pMainTL->GotoAndStop("CurrentInProgress");

		pName->SetText("@ui_sa_levels_complete");
		formatString.Format("%d / %d", completeCount, totalCount);
		pRemaining->SetText( formatString.c_str() );

		const int frameNumber = totalCount>0 ? (int)(100.f * ((float)completeCount / totalCount)) : 0;
		pBar->GotoAndStop(frameNumber);
	}

	FE_FLASHOBJ_SAFERELEASE( pMainTL );
	FE_FLASHOBJ_SAFERELEASE( pTitle );
	FE_FLASHOBJ_SAFERELEASE( pBackground );
	FE_FLASHOBJ_SAFERELEASE( pName );
	FE_FLASHOBJ_SAFERELEASE( pDesc );
	FE_FLASHOBJ_SAFERELEASE( pRemaining );
	FE_FLASHOBJ_SAFERELEASE( pBar );
	FE_FLASHOBJ_SAFERELEASE( pIcon );

	FE_FLASHOBJ_SAFERELEASE( pInfoBlock );
}

//////////////////////////////////////////////////////////////////////////

CMenuMPOSAssessmentsDetails::CMenuMPOSAssessmentsDetails()
{
}

CMenuMPOSAssessmentsDetails::~CMenuMPOSAssessmentsDetails()
{
}

void CMenuMPOSAssessmentsDetails::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_nextScreen = paramNode->getAttr("nextScreen");
	}
}

void CMenuMPOSAssessmentsDetails::Announce(IFlashPlayer* pPlayer)
{	
	if( CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments() )
	{
		const int32 skillCategoryId = CMenuMPOSAssessmentsCategories::GetChosenAssessmentCategory();
		const char *skillCategoryUIGroup = CMenuMPOSAssessmentsCategories::GetChosenAssessmentUIGroup();

		const uint32 numSkillCategories = pSkillAssessments->GetSetCount();

		// If skill kill category with an index, it's not a UI Group of skill kills
		if (skillCategoryId>=0)
		{
			assert( (uint32)skillCategoryId<numSkillCategories );

			if( const CSkillAssessments::SSet* pAssessmentCategory = pSkillAssessments->GetSet( skillCategoryId ) )
			{
				const uint32 numSkillAssesments = pAssessmentCategory->GetGroupCount();
				if( numSkillAssesments )
				{
					for (uint32 i=0; i<numSkillAssesments; i++)
					{
						if( const CSkillAssessments::SGroup* pAssessments = pAssessmentCategory->GetGroup( i ) )
						{
							CryFixedStringT<8> param;
							param.Format("%d|%d", skillCategoryId, i);
							if( pAssessmentCategory->m_locked )
							{
								FrontEndUtils::AddLockedButton( pPlayer, pAssessments->m_name.c_str(), CHUDUtils::LocalizeString( "@ui_sa_cat_locked_tooltip", pAssessmentCategory->m_name.c_str(), NULL ), "", "", "", "", "mp_sa_assessment_choose", param.c_str() );
							}
							else if( pAssessmentCategory->m_newDisplay )
							{
								FrontEndUtils::AddNewButton( pPlayer, pAssessments->m_name.c_str(), "", "", "", false, "mp_sa_assessment_choose", param.c_str(), true );
							}
							else
							{
								int current = pAssessments->GetLastCompletedAssessment() + 1;
								uint32 assessmentCount = pAssessments->GetAssessmentCount();

								FrontEndUtils::AddAssessmentButton( pPlayer, pAssessments->m_name.c_str(), "", "", "", "mp_sa_assessment_choose", param.c_str(), current, assessmentCount );
							}
						}
					}
				}
				else
				{
					CryLog("  Error: No assessments found for category '%s'", pAssessmentCategory->m_name.c_str() );
				}

				//can see the set on this screen, so it's not new anymore
				pSkillAssessments->MarkSetNotNew( skillCategoryId );
			}
		}
		else if (skillCategoryUIGroup)	// UI Groups are any skill kill groups with the same "UIGroup" attribute.
		{
			if( numSkillCategories )
			{
				for (uint32 i = 0; i < numSkillCategories; i++)
				{
					if( const CSkillAssessments::SSet* pAssessmentCategory = pSkillAssessments->GetSet(i) )
					{
						if( pAssessmentCategory->m_uiGroupName.compare(skillCategoryUIGroup)==0 )	// Same UI Group
						{
							const uint32 numSkillAssesments = pAssessmentCategory->GetGroupCount();
							if( numSkillAssesments )
							{
								for (uint32 j=0; j<numSkillAssesments; j++)
								{
									if( const CSkillAssessments::SGroup* pAssessments = pAssessmentCategory->GetGroup( j ) )
									{
										CryFixedStringT<8> param;
										param.Format("%d|%d", i, j); 
										if( pAssessmentCategory->m_locked )
										{
											FrontEndUtils::AddLockedButton( pPlayer, pAssessments->m_name.c_str(), CHUDUtils::LocalizeString( "@ui_sa_cat_locked_tooltip", pAssessmentCategory->m_name.c_str(), NULL ), "", "", "", "", "mp_sa_assessment_choose", param.c_str() );
										}
										else if( pAssessmentCategory->m_newDisplay )
										{
											FrontEndUtils::AddNewButton( pPlayer, pAssessments->m_name.c_str(), "", "", "", false, "mp_sa_assessment_choose", param.c_str(), true );
										}
										else
										{
											int current = pAssessments->GetLastCompletedAssessment() + 1;
											uint32 assessmentCount = pAssessments->GetAssessmentCount();

											FrontEndUtils::AddAssessmentButton( pPlayer, pAssessments->m_name.c_str(), "", "", "", "mp_sa_assessment_choose", param.c_str(), current, assessmentCount );
										}

									}
								}
							}
							else
							{
								CryLog("  Error: No assessments found for category '%s'", pAssessmentCategory->m_name.c_str() );
							}

							//can see the set on this screen so, it's not new anymore
							pSkillAssessments->MarkSetNotNew( i );
						}
					}
				}
			}
		}
		else
		{
			CRY_ASSERT(0);
		}
	}
}

void CMenuMPOSAssessmentsDetails::OnCommand(const char* command, const char* param)
{
}

//////////////////////////////////////////////////////////////////////////


CMenuAssessmentSubScreen::CMenuAssessmentSubScreen()
: m_path("")
{
}

CMenuAssessmentSubScreen::~CMenuAssessmentSubScreen()
{
}

void CMenuAssessmentSubScreen::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_path = paramNode->getAttr("path");
	}
}

void CMenuAssessmentSubScreen::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		pPlayer->Invoke1("addSubScreen", m_path.c_str());
		pPlayer->Advance(0.f);

		if( CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments() )
		{
			CryFixedStringT<32> setName;
			CryFixedStringT<256> title;

			const int32 skillCategoryId = CMenuMPOSAssessmentsCategories::GetChosenAssessmentCategory();
			const char *skillCategoryUIGroup = CMenuMPOSAssessmentsCategories::GetChosenAssessmentUIGroup();

			const uint32 numSkillCategories = pSkillAssessments->GetSetCount();

			// If skill kill category with an index, it's not a UI Group of skill kills
			if (skillCategoryId>=0)
			{
				assert( (uint32)skillCategoryId<numSkillCategories );
				if( const CSkillAssessments::SSet* pAssessmentCategory = pSkillAssessments->GetSet( skillCategoryId ) )
				{
					setName = pAssessmentCategory->m_name.c_str();
					title = CHUDUtils::LocalizeString(pAssessmentCategory->m_title.c_str());
				}
			}
			else if (skillCategoryUIGroup)
			{
				setName = skillCategoryUIGroup;
				if( numSkillCategories )
				{
					for (uint32 i = 0; i < numSkillCategories; i++)
					{
						if( const CSkillAssessments::SSet* pAssessmentCategory = pSkillAssessments->GetSet(i) )
						{
							if( pAssessmentCategory->m_uiGroupName.compare(skillCategoryUIGroup)==0 )	// Same UI Group
							{
								title = CHUDUtils::LocalizeString( pAssessmentCategory->m_title );
								break;
							}
						}
					}
				}
			}
			
			IFlashVariableObject* pIcon = NULL;
			FE_FLASHVAROBJ_REG(pPlayer, FRONTEND_SUBSCREEN_PATH_SET("InfoBlocks.Background.Icon"), pIcon);
			pIcon->GotoAndStop("none");
			pIcon->GotoAndStop(setName.c_str());
			FE_FLASHOBJ_SAFERELEASE( pIcon );

			if (!title.empty())
			{
				IFlashVariableObject* pRoot = NULL;
				FE_FLASHVAROBJ_REG( pPlayer, "_root", pRoot );
				pRoot->SetMember("Title", title.c_str());
				FE_FLASHOBJ_SAFERELEASE( pRoot );
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////


CMenuAssessmentDisplayUpdater::CMenuAssessmentDisplayUpdater()
: m_pPlayer(NULL)
, m_ready(false)
{
}

CMenuAssessmentDisplayUpdater::~CMenuAssessmentDisplayUpdater()
{
}

void CMenuAssessmentDisplayUpdater::Initialize(const XmlNodeRef paramNode)
{
	if(paramNode)
	{
		m_infoBlocksPath = paramNode->getAttr("path");
	}
}

void CMenuAssessmentDisplayUpdater::Announce(IFlashPlayer* pPlayer)
{
	if(pPlayer)
	{
		m_pPlayer = pPlayer;
	}
}

void CMenuAssessmentDisplayUpdater::Close()
{
	m_ready = false;
	m_pPlayer = NULL;
}

void CMenuAssessmentDisplayUpdater::ShowContextInforForGroup( const int setId, const int groupId )
{
	if(!m_pPlayer)
	{
		return;
	}

	IFlashVariableObject* pInfoBlock = NULL;
	m_pPlayer->GetVariable( m_infoBlocksPath.c_str(), pInfoBlock );
	if (!pInfoBlock)
	{
		return;
	}

	pInfoBlock->SetVisible(false);

	if (setId<0 || groupId<0) // Invalid
	{
		pInfoBlock->Release();
		return;
	}

	if( CSkillAssessments* pSkillAssessments = g_pGame->GetSkillAssessments() )
	{
		if( const CSkillAssessments::SSet* pAssesmentCategory = pSkillAssessments->GetSet( setId ) )
		{
			int numGroups = pAssesmentCategory->GetGroupCount();
			if( const CSkillAssessments::SGroup* pAssesmentGroup = pAssesmentCategory->GetGroup( groupId ) )
			{
				CryFixedStringT<256> formatString;
				const int numberOfAssesments = pAssesmentGroup->GetAssessmentCount();

				// Heading (optional)
				IFlashVariableObject* pTitle = NULL;
				m_pPlayer->GetVariable( formatString.Format("%s.Title", m_infoBlocksPath.c_str()).c_str(), pTitle );
				if (pTitle)
				{
					pTitle->SetText(pAssesmentGroup->m_name.c_str());
					pTitle->Release();
				}

				// Background (optional)
				IFlashVariableObject* pBackground = NULL;
				m_pPlayer->GetVariable( formatString.Format("%s.Background", m_infoBlocksPath.c_str()).c_str(), pBackground );
				if (pBackground)
				{
					const bool bLocked = pAssesmentCategory->m_locked;
					pBackground->GotoAndStop(bLocked?"Locked":"Norm");
					pBackground->Release();
				}

				// Main block
				int currentLevel = 0;
				const CSkillAssessments::SAssessment* pCurrentAssessment = NULL;
				for(int i=0; i<numberOfAssesments; i++)
				{
					pCurrentAssessment = pAssesmentGroup->GetAssessment(i);
					if(pCurrentAssessment != NULL && !pCurrentAssessment->m_completed)
					{
						break;
					}

					currentLevel = i + 1;
				}

				if (pCurrentAssessment)	// Current in progress (or last if finished)
				{
					pInfoBlock->SetVisible(true);

					IFlashVariableObject* pMainTL = NULL;
					IFlashVariableObject* pName = NULL;
					IFlashVariableObject* pRemaining = NULL;
					IFlashVariableObject* pLevels = NULL;
					IFlashVariableObject* pDesc = NULL;
					IFlashVariableObject* pReward = NULL, *pRewardValue = NULL, *pRewardPlus = NULL, *pRewardToken = NULL, *pRewardTokenIcon = NULL, *pRewardPerkModule = NULL;
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc", m_infoBlocksPath.c_str()).c_str(), pMainTL );
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc.Name.Text", m_infoBlocksPath.c_str()).c_str(), pName );
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc.Remaining.Text", m_infoBlocksPath.c_str()).c_str(), pRemaining );
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc.Levels", m_infoBlocksPath.c_str()).c_str(), pLevels );
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc.Description.Text", m_infoBlocksPath.c_str()).c_str(), pDesc );
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc.Reward", m_infoBlocksPath.c_str()).c_str(), pReward );
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc.Reward.Text", m_infoBlocksPath.c_str()).c_str(), pRewardValue );
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc.Reward.Plus", m_infoBlocksPath.c_str()).c_str(), pRewardPlus );
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc.Reward.Token", m_infoBlocksPath.c_str()).c_str(), pRewardToken );
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc.Reward.Token.Icon", m_infoBlocksPath.c_str()).c_str(), pRewardTokenIcon );
					FE_FLASHVAROBJ_REG( m_pPlayer, formatString.Format( "%s.AssDesc.Reward.PerkModule", m_infoBlocksPath.c_str()).c_str(), pRewardPerkModule );
					
					const int target = pCurrentAssessment->m_target;
					const int current = pAssesmentCategory->m_locked ? 0 : pAssesmentGroup->GetProgress();

					if (pAssesmentCategory->m_locked)
					{
						pMainTL->GotoAndStop("Locked");
						pReward->SetVisible(false);
						formatString.Format("%d / %d", current, target);
						pRemaining->SetText( formatString.c_str() );
					}
					else if( pCurrentAssessment->m_completed )
					{
						pMainTL->GotoAndStop("Complete");
						pReward->SetVisible(false);
						pRemaining->SetText( "@ui_loadout_assessment_complete" );

						pLevels->GotoAndStop(1);
						formatString.Format("Level%d_%d", currentLevel, numberOfAssesments);
						pLevels->GotoAndStop(formatString.c_str());
					}
					else
					{
						pMainTL->GotoAndStop("CurrentInProgress");

						formatString.Format("%d / %d", current, target);
						pRemaining->SetText( formatString.c_str() );

						IFlashVariableObject* pBar = NULL;
						if (m_pPlayer->GetVariable( formatString.Format( "%s.AssDesc.Bar", m_infoBlocksPath.c_str()).c_str(), pBar ))
						{
							const int frameNumber = target>0 ? (int)(100.f * ((float)current / target)) : 0;
							pBar->GotoAndStop(frameNumber);
							pBar->Release();
						}

						pLevels->GotoAndStop(1);
						formatString.Format("Level%d_%d", currentLevel, numberOfAssesments);
						pLevels->GotoAndStop(formatString.c_str());

						// Currently only handles 1 xp reward and then an attachment token or module upgrade. Needs a rework if it needs to be more versatile
						bool bHasXPRewards = false, bHasTokenReward = false, bHasPerkReward = false;

						pRewardToken->SetVisible(false);
						pRewardPerkModule->SetVisible(false);

						const size_t numRewards = pCurrentAssessment->m_reward.m_rewards.size();
						for (size_t i=0; i<numRewards; ++i)
						{
							const CSkillAssessments::SReward &reward = pCurrentAssessment->m_reward.m_rewards[i];
							if (reward.IsValid())
							{
								if (reward.m_type == CSkillAssessments::eRT_XP)
								{
									string rewardAmount;
									rewardAmount.Format("%d XP", reward.m_param);
									pRewardValue->SetText(rewardAmount.c_str());

									CRY_ASSERT_MESSAGE(bHasXPRewards==false, "Processing 2 XP assessment rewards, there should only be one!");
									bHasXPRewards = true;
								}
								else if (reward.m_type == CSkillAssessments::eRT_AttachmentToken)
								{
									pRewardToken->SetVisible(true);
									pRewardToken->SetMember("TokenType", SFlashVarValue("attachment"));
									pRewardTokenIcon->Invoke0("Update");

									CRY_ASSERT_MESSAGE(bHasTokenReward==false, "Processing 2 attachment token assessment rewards, there should only be one!");
									bHasTokenReward = true;
								}
								else if (reward.m_type == CSkillAssessments::eRT_PerkUnlock)
								{
									pRewardPerkModule->SetVisible(true);

									CRY_ASSERT_MESSAGE(bHasTokenReward==false, "Processing 2 perk module rewards, there should only be one!");
									bHasPerkReward = true;
								}
							}
						}

						pRewardPlus->SetVisible(bHasPerkReward || bHasTokenReward);
						pReward->SetVisible(bHasXPRewards);
					}

					const char * levelName = NULL;
					if ((pCurrentAssessment->m_name.find("@sa_level") != CSkillAssessments::TFixedString32::npos)
						|| (pCurrentAssessment->m_name.find("_tier") != CSkillAssessments::TFixedString32::npos))
					{
						levelName = pCurrentAssessment->m_name.c_str();
					}
					else
					{
						levelName = "@sa_level1";
					}

					pName->SetText( levelName );

					string stmp("");
					stmp.Format( "%d", target );
					formatString = CHUDUtils::LocalizeString( pAssesmentGroup->m_toCompleteMsg.c_str(), stmp.c_str() );
					pDesc->SetText( formatString.c_str() );

					FE_FLASHOBJ_SAFERELEASE( pMainTL );
					FE_FLASHOBJ_SAFERELEASE( pName );
					FE_FLASHOBJ_SAFERELEASE( pRemaining );
					FE_FLASHOBJ_SAFERELEASE( pLevels );
					FE_FLASHOBJ_SAFERELEASE( pDesc );
					FE_FLASHOBJ_SAFERELEASE( pReward );
					FE_FLASHOBJ_SAFERELEASE( pRewardValue );
					FE_FLASHOBJ_SAFERELEASE( pRewardPlus );
					FE_FLASHOBJ_SAFERELEASE( pRewardToken );
					FE_FLASHOBJ_SAFERELEASE( pRewardTokenIcon );
					FE_FLASHOBJ_SAFERELEASE( pRewardPerkModule );
				}
			}
		}
	}	

	pInfoBlock->Release();
}

void CMenuAssessmentDisplayUpdater::OnCommand(const char* command, const char* param)
{
	if(!m_pPlayer)
	{
		return;
	}

	if( command )
	{
		if( !stricmp(command, "mp_sa_assesments_ss_ready" ) )
		{
			m_ready = true;

			IFlashVariableObject* pInfoBlock = NULL;
			m_pPlayer->GetVariable( m_infoBlocksPath.c_str(), pInfoBlock );
			if (pInfoBlock)
			{
				pInfoBlock->SetVisible(false);
				pInfoBlock->Release();
			}
		}
		else if( !stricmp(command, "mp_sa_assessment_choose") )
		{
			int currentSet = -1;
			int currentGroup = -1;

			char assessmentSet[16];
			size_t sizeRead = cry_copyStringUntilFindChar(assessmentSet, param, sizeof(assessmentSet), '|');
			if (sizeRead>0)
			{
				currentSet = atoi(assessmentSet);
				currentGroup = atoi(param+sizeRead);

				if( m_ready )
				{
					ShowContextInforForGroup( currentSet, currentGroup );
				}
			}
			else
			{
				CryLog("Invalid return for mp_sa_assessment_choose '%s'", param?param:"<null>");
			}
		}
	}
}
//////////////////////////////////////////////////////////////////////////
