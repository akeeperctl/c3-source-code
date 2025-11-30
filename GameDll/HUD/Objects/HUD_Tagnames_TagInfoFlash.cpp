#include "StdAfx.h"

#include "HUD_Tagnames_TagInfoFlash.h"

#include "HUD/HUD.h"
#include "HUD/HUDAsset.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDCVars.h"
#include <IFlashPlayer.h>

//////////////////////////////////////////////////////////////////////////

SFlashTagFrame::SFlashTagFrame( void )
: vo_name(NULL)
, vo_healthbar(NULL)
, vo_isspeakingicon(NULL)
{
	// ...
}

void SFlashTagFrame::Init(IHUDAsset* pAsset, const char* nameTextPath, const char* pathHealthBar, const char* pathVehicleHealthBar, const char* rankIcon, const char* isSpeaking)
{
	HUD_FLASHVAROBJ_REG( pAsset, nameTextPath, vo_name );
	HUD_FLASHVAROBJ_REG( pAsset, pathHealthBar, vo_healthbar );
	HUD_FLASHVAROBJ_REG( pAsset, pathVehicleHealthBar, vo_vehicleHealthbar );
	HUD_FLASHVAROBJ_REG( pAsset, isSpeaking, vo_isspeakingicon );
	vo_isspeakingicon->SetVisible(false);
	vo_vehicleHealthbar->SetVisible(false);
}

void SFlashTagFrame::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE( vo_name );
	HUD_FLASHOBJ_SAFERELEASE( vo_healthbar );
	HUD_FLASHOBJ_SAFERELEASE( vo_vehicleHealthbar );
	HUD_FLASHOBJ_SAFERELEASE( vo_isspeakingicon );
}

void SFlashTagFrame::SetName( const char* name, IFlashVariableObject* pRankIcon, IFlashVariableObject* pDeflectionIcon )
{
	vo_name->SetTextHTML(name);
	Align(pRankIcon, pDeflectionIcon);
}

void SFlashTagFrame::SetNameVisible( const bool show )
{
	vo_name->SetVisible(show);
}

void SFlashTagFrame::SetHealth( const int healthPercent )
{
	vo_healthbar->GotoAndStop( healthPercent );
}

void SFlashTagFrame::SetHealthVisible( const bool show )
{
	vo_healthbar->SetVisible( show );
}

void SFlashTagFrame::SetVehicleHealth( const int healthPercent )
{
	vo_vehicleHealthbar->GotoAndStop( healthPercent );
}

void SFlashTagFrame::SetVehicleHealthVisible( const bool show )
{
	vo_vehicleHealthbar->SetVisible( show );
}

void SFlashTagFrame::SetIsSpeaking( const bool isSpeaking )
{
	vo_isspeakingicon->SetVisible(isSpeaking);
}

void SFlashTagFrame::Align(IFlashVariableObject* pRankIcon, IFlashVariableObject* pDeflectionIcon)
{
	//CRY_FIXME( 04, 11, 2010, "re implement this when setting display information on the rank icon no longer causes the wrong instance (last frames) to render." );
	
	const float nameTextWidth = CHUDUtils::GetTextWidth(vo_name);
	const float rankWidth = CHUDUtils::GetMCWidth(pRankIcon);
	const float deflectionWidth = CHUDUtils::GetMCWidth(pDeflectionIcon);

	const float padding = 0.0f;
	const float rankXPos = -((nameTextWidth+(rankWidth*0.5f)+padding)*0.5f);
	const float textXPos = rankXPos + (rankWidth*0.5f) + padding;
	const float deflectionXPos = rankXPos - (rankWidth * 0.5f) - padding - (deflectionWidth * 0.5f);

	SFlashDisplayInfo di2;
	di2.SetX(textXPos);
	vo_name->SetDisplayInfo(di2);

	SFlashDisplayInfo di;
	di.SetX(rankXPos);
	pRankIcon->SetDisplayInfo(di);

	SFlashDisplayInfo di3;
	di3.SetX(deflectionXPos);
	pDeflectionIcon->SetDisplayInfo(di3);
}

void SFlashTagFrame::ZSwapWith( SFlashTagFrame& inout_tn )
{
	std::swap( vo_name, inout_tn.vo_name );
	std::swap( vo_healthbar, inout_tn.vo_healthbar );
	std::swap( vo_vehicleHealthbar, inout_tn.vo_vehicleHealthbar );
	std::swap( vo_isspeakingicon, inout_tn.vo_isspeakingicon );
}

//////////////////////////////////////////////////////////////////////////

STagInfoFlashRep::STagInfoFlashRep()
: vo_tagname(NULL)
, m_curFrame(eTIF_Friendly)
, m_alpha(1.0f) 
, m_scale(0)
, m_health(-1)
, m_rankId(-1)
, m_reincarnationNum(-1)
, m_flags(eTIUF_None)
, m_curDepth(-1)
, m_visible(false)
, m_healthVisible(false)
, m_vehicleHealthVisible(false)
, m_nameVisible(true)
, m_rankVisible(true)
, m_isSpeaking(false)
, m_bDeflectionIconVisible(true)
{
	m_di_tagname.Clear();
}

void STagInfoFlashRep::Init(IHUDAsset* pAsset, const int tagidx)
{
	// Create the tagname in flash
	IFlashVariableObject *pTagnamesRoot = NULL;
	if (pAsset->GetVariable("Tagnames",pTagnamesRoot))
	{	
		CryFixedStringT<32> newPath;
		newPath.Format( "tagname%d", tagidx );

		IFlashVariableObject *pNewTagname = NULL;
		if (pTagnamesRoot->AttachMovie(pNewTagname, "Tagname", newPath.c_str()))
		{
			pAsset->GetFlashPlayer()->Advance(0.0f); // Advance the main flash to make sure the tagname is loaded
			pNewTagname->Release();
		}

		pTagnamesRoot->Release();
	}

	/*
	  tagname1.healthbar
		tagname1.name
		tagname1.RankIcon
		tagname1.shieldbar
		tagname1.text_width
		*/
	CryFixedStringT<32> rootPath;
	rootPath.Format( "Tagnames.tagname%d", tagidx );

	CryFixedStringT<32> nameTextPath;
	nameTextPath.Format( "%s.name", rootPath.c_str() );

	CryFixedStringT<32> pathHealthbar;
	pathHealthbar.Format( "%s.healthbar", rootPath.c_str() );

	CryFixedStringT<32> pathHealthbar_bg;
	pathHealthbar_bg.Format( "%s.bar_bg", rootPath.c_str() );

	CryFixedStringT<32> pathVehicleHealthbar;
	pathVehicleHealthbar.Format( "%s.Pingerhealthbar", rootPath.c_str() );

	CryFixedStringT<32> pathIsSpeakingIcon;
	pathIsSpeakingIcon.Format( "%s.IsSpeaking", rootPath.c_str() );	

	CryFixedStringT<32> pathRankIcon;
	pathRankIcon.Format( "%s.RankIcon", rootPath.c_str() );
	CryFixedStringT<32> pathRankIconFriendly;
	pathRankIconFriendly.Format( "%s.RankIcon.RankIconFriendly", rootPath.c_str() );
	CryFixedStringT<32> pathRankIconFriendlySquad;
	pathRankIconFriendlySquad.Format( "%s.RankIcon.RankIconFriendlySquad", rootPath.c_str() );
	CryFixedStringT<32> pathRankIconEnemy;
	pathRankIconEnemy.Format( "%s.RankIcon.RankIconEnemy", rootPath.c_str() );
	CryFixedStringT<32> pathRankIconLocalPlayer;
	pathRankIconLocalPlayer.Format( "%s.RankIcon.RankIconLocalPlayer", rootPath.c_str() );

	CryFixedStringT<32> pathDeflectionIcon;
	pathDeflectionIcon.Format( "%s.deflection", rootPath.c_str() );

	HUD_FLASHVAROBJ_REG( pAsset, rootPath.c_str(), vo_tagname );
	HUD_FLASHVAROBJ_REG( pAsset, pathRankIcon.c_str(), vo_rankicon );
	HUD_FLASHVAROBJ_REG( pAsset, pathRankIconFriendly.c_str(), vo_rankiconFriend );
	HUD_FLASHVAROBJ_REG( pAsset, pathRankIconFriendlySquad.c_str(), vo_rankiconFriendSquad );
	HUD_FLASHVAROBJ_REG( pAsset, pathRankIconEnemy.c_str(), vo_rankiconEnemy );
	HUD_FLASHVAROBJ_REG( pAsset, pathRankIconLocalPlayer.c_str(), vo_rankiconLocalPlayer );
	HUD_FLASHVAROBJ_REG( pAsset, pathDeflectionIcon.c_str(), vo_deflectionIcon );

	for(int i=0; i<k_numberOfTagnameFrames; i++)
	{
		vo_tagname->GotoAndStop(i+1);
		pAsset->Update(0.0f);

		SFlashTagFrame& tagname = vos_tagnames[i];
		tagname.Init(pAsset, nameTextPath.c_str(), pathHealthbar.c_str(),  pathVehicleHealthbar.c_str(), pathRankIcon.c_str(), pathIsSpeakingIcon.c_str());
	}

	m_curDepth = tagidx;

	vo_tagname->SetVisible(false);
}

void STagInfoFlashRep::PreDelete()
{
	HUD_FLASHOBJ_SAFERELEASE( vo_tagname );
	HUD_FLASHOBJ_SAFERELEASE( vo_rankicon );
	HUD_FLASHOBJ_SAFERELEASE( vo_rankiconFriend );
	HUD_FLASHOBJ_SAFERELEASE( vo_rankiconFriendSquad );
	HUD_FLASHOBJ_SAFERELEASE( vo_rankiconEnemy );
	HUD_FLASHOBJ_SAFERELEASE( vo_rankiconLocalPlayer );
	HUD_FLASHOBJ_SAFERELEASE( vo_deflectionIcon );

	for(int i=0; i<k_numberOfTagnameFrames; i++)
	{
		SFlashTagFrame& tagname = vos_tagnames[i];
		tagname.PreDelete();
	}

	m_flags |= eTIUF_ALL;
}

// Readdress pointers and set the flags for a _complete_ update next PostZSortUpdate.
void STagInfoFlashRep::ZSwapWith(STagInfoFlashRep& inout_ti)
{
	// don't need to swap with self, obviously
	assert(&inout_ti==this || ((&inout_ti!=this) && m_curDepth!=inout_ti.m_curDepth) );
	if(m_curDepth==inout_ti.m_curDepth)
	{
		return;
	}

	// Readdress tagnames flash representations
	std::swap( vo_tagname, inout_ti.vo_tagname );
	std::swap( vo_rankicon, inout_ti.vo_rankicon );
	std::swap( vo_rankiconFriend, inout_ti.vo_rankiconFriend );
	std::swap( vo_rankiconFriendSquad, inout_ti.vo_rankiconFriendSquad );
	std::swap( vo_rankiconEnemy, inout_ti.vo_rankiconEnemy );
	std::swap( vo_rankiconLocalPlayer, inout_ti.vo_rankiconLocalPlayer );
	std::swap( vo_deflectionIcon, inout_ti.vo_deflectionIcon );

	// removed care of design std::swap( vo_textAndArrow_bg, inout_ti.vo_textAndArrow_bg );
	// removed care of design std::swap( vo_textArrowAndHealthbar_bg, inout_ti.vo_textArrowAndHealthbar_bg );

	for(int i=0; i<k_numberOfTagnameFrames; ++i)
	{
		vos_tagnames[i].ZSwapWith( inout_ti.vos_tagnames[i] );
	}

	// swap flash specific data, i.e. data that _must_ follow the flash.
	std::swap( m_curDepth, inout_ti.m_curDepth );

	// Set all flags as dirty.
	m_flags |= eTIUF_ALL;
	inout_ti.m_flags |= eTIUF_ALL;
}

void STagInfoFlashRep::PostZSortUpdate( const EntityId playerId, const CHUDCVars* const pCvars )
{
	assert(pCvars);

	DEBUG_TAGNAMES( "E%d, Depth:%d, Frame:%d, Vis:%s, HVis:%s", playerId, m_curDepth, m_curFrame, m_visible?"y":"n", m_healthVisible?"y":"n");
	//m_flags |= eTIUF_ALL;
	if( m_flags )
	{
		if( m_flags & eTIUF_OverallVis )
		{
			vo_tagname->SetVisible(m_visible);
		}

		// update colours.
		if( m_flags & eTIUF_Frame )
		{
			vo_tagname->GotoAndStop(m_curFrame);
		}

		if(m_curFrame!=eTIF_Dead)
		{
			const int frameId = m_curFrame-1;
			assert( frameId>=0 && frameId<k_numberOfTagnameFrames );
			SFlashTagFrame& flashFrame = vos_tagnames[frameId];

			//------
			// Health and Name Visibility
			if( m_flags & (eTIUF_HealthVisiblity|eTIUF_NameVisiblity|eTIUF_RankVisibility) )
			{
				assert( m_nameVisible || (!m_healthVisible && !m_nameVisible) );
				flashFrame.SetHealthVisible(m_healthVisible);

				if( m_nameVisible )
				{
					// removed care of design vo_textAndArrow_bg->SetVisible( !m_healthVisible );
					// removed care of design vo_textArrowAndHealthbar_bg->SetVisible( m_healthVisible );
					flashFrame.SetIsSpeaking(m_isSpeaking);
					flashFrame.SetNameVisible( true );
				
					vo_rankicon->SetVisible(m_rankVisible);
				}
				else
				{
					// removed care of design vo_textAndArrow_bg->SetVisible( false );
					// removed care of design vo_textArrowAndHealthbar_bg->SetVisible( false );
					flashFrame.SetIsSpeaking( false );
					flashFrame.SetNameVisible( false );
					vo_rankicon->SetVisible(false);
				}
			}

			if(m_flags & eTIUF_VehicleHealthVis)
			{
				flashFrame.SetVehicleHealthVisible(m_vehicleHealthVisible);
			}

			//---------
			// update healthbar
			if( m_healthVisible && (m_flags & eTIUF_Health) )
			{
				flashFrame.SetHealth( m_health );
			}
			else if( m_vehicleHealthVisible && (m_flags & eTIUF_VehicleHealth) )
			{
				flashFrame.SetVehicleHealth( m_vehicleHealth );
			}

			//---------
			// update rank
			if( m_flags & eTIUF_Rank )
			{
				vo_rankicon->SetMember("m_rank", SFlashVarValue(m_rankId));
				vo_rankicon->SetMember("m_reincarnation", SFlashVarValue(m_reincarnationNum));

				IFlashVariableObject* rankIconToUse = NULL;
				switch(m_curFrame)
				{
				case eTIF_Friendly:
					rankIconToUse = vo_rankiconFriend;
					break;
				case eTIF_FriendlySquad:
					rankIconToUse = vo_rankiconFriendSquad;
					break;
				case eTIF_Enemy:
					rankIconToUse = vo_rankiconEnemy;
					break;
				case eTIF_LocalClient:
					rankIconToUse = vo_rankiconLocalPlayer;
					break;
				default://case eTIF_Dead:
					break;
				}

				if(rankIconToUse)
				{
					rankIconToUse->Invoke0("Update");
				}
			}

			if( m_flags & eTIUF_Speaking )
			{
				flashFrame.SetIsSpeaking(m_nameVisible&&m_isSpeaking);
			}

			//---------
			// Name Text
			if( m_flags & eTIUF_Name )
			{
				TFormattingString playerName;
				if(m_rankVisible)
				{
					playerName.Format("%s  %s", GetFormattedRankString(m_rankId, m_curFrame, pCvars).c_str(), m_name.c_str());
				}
				else
				{
					playerName.Format("%s", m_name.c_str());			
				}
				flashFrame.SetName( playerName.c_str(), vo_rankicon, vo_deflectionIcon );
			}
		}

		if( m_flags&eTIUF_Alpha )
		{
			m_di_tagname.SetAlpha(100.0f*m_alpha);
		}

		if( m_flags&eTIUF_Scale )
		{
			const float percentageScale = m_scale*100.0f;
			m_di_tagname.SetXScale(percentageScale);
			m_di_tagname.SetYScale(percentageScale);
		}

		if (m_flags & eTIUF_Deflection)
		{
			vo_deflectionIcon->SetVisible(m_bDeflectionIconVisible);
		}

		// update position (alpha is done on a global tagname level)
		if( m_di_tagname.IsAnyFlagSet() )
		{ 
#if ENABLE_HUD_EXTRA_DEBUG
			if(pCvars->hud_tagnames_debug)
			{
				SFlashDisplayInfo didbg;
				vo_tagname->GetDisplayInfo(didbg);
				vo_tagname->GetDisplayInfo(didbg);
			} 
#endif // ENABLE_HUD_EXTRA_DEBUG
			vo_tagname->SetDisplayInfo(m_di_tagname);
			m_di_tagname.Clear();
		}

		m_flags = eTIUF_None;
	}
}

void STagInfoFlashRep::SetFrame(const ETagInfoFrame newFrame)
{
	if(newFrame!=m_curFrame)
	{
		m_curFrame=newFrame;
		m_flags |= eTIUF_ALL;
	}
}

void STagInfoFlashRep::SetOverallVisible(const bool visible)
{
	if(visible!=m_visible)
	{
		m_visible=visible;
		m_flags |= eTIUF_OverallVis;
	}
}

void STagInfoFlashRep::SetHealthVisible(const bool visible)
{
	if(visible!=m_healthVisible)
	{
		m_healthVisible=visible;
		m_flags |= eTIUF_HealthVisiblity;
	}
}

void STagInfoFlashRep::SetVehicleHealthVisible(const bool visible)
{
	if(visible!=m_vehicleHealthVisible)
	{
		m_vehicleHealthVisible=visible;
		m_flags |= eTIUF_VehicleHealthVis;
	}
}

void STagInfoFlashRep::SetNameVisible(const bool visible)
{
	if(visible!=m_nameVisible)
	{
		m_nameVisible=visible;
		m_flags |= eTIUF_NameVisiblity;
	}
}

void STagInfoFlashRep::SetPosition(const Vec3 posScreenSpace)
{
	m_di_tagname.SetPosition(posScreenSpace.x, posScreenSpace.y);
	m_di_tagname.SetZ(CHUDUtils::GetIconDepth(posScreenSpace.z));
	m_flags |= eTIUF_Pos;
}

// expects a normlised scale i.e. normal size if 1.0f, half size is 0.5f etc.
void STagInfoFlashRep::SetScale(const float scale, const CHUDCVars* const pCvars)
{
	const float clampedScale = CLAMP(scale, pCvars->hud_tagnames_scale_minScaleGlobal, pCvars->hud_tagnames_scale_maxScaleGlobal);
	if(fabs(m_scale-clampedScale)>FLT_EPSILON)
	{
		m_scale = clampedScale;
		m_flags |= eTIUF_Scale;
	}
}

// expects a value between (inclusive) 0->1.0f
void STagInfoFlashRep::SetAlpha(const float alpha)
{
	// reset alpha for friendlies in situations where the flash has been reassigned 
	// from an enemy who was alpharing in/out.
	const float clampedAlpha = CLAMP(alpha,0.0f,1.0f);
	if(fabs(m_alpha-clampedAlpha)>FLT_EPSILON)
	{
		m_alpha = clampedAlpha;
		m_flags |= eTIUF_Alpha;
	}
}

void STagInfoFlashRep::SetHealth(const int newHealthPercent)
{
	if(m_health!=newHealthPercent)
	{
		m_health = newHealthPercent;
		m_flags |= eTIUF_Health;
	}
}

void STagInfoFlashRep::SetVehicleHealth(const int newHealthPercent)
{
	if(m_vehicleHealth!=newHealthPercent)
	{
		m_vehicleHealth = newHealthPercent;
		m_flags |= eTIUF_VehicleHealth;
	}
}

void STagInfoFlashRep::SetRank(const int newRankId, const int newReincarnationNum)
{
	if((m_rankId!=newRankId) || (m_reincarnationNum!=newReincarnationNum))
	{
		m_rankId = newRankId;
		m_reincarnationNum = newReincarnationNum;
		m_flags |= eTIUF_Rank|eTIUF_Name;
	}
}

void STagInfoFlashRep::SetRankVisible(const bool visible)
{
	if(m_rankVisible != visible)
	{
		m_rankVisible = visible;
		m_flags |= eTIUF_RankVisibility;
	}
}

void STagInfoFlashRep::SetIsSpeaking(const bool isSpeaking)
{
	if(m_isSpeaking != isSpeaking)
	{
		m_isSpeaking = isSpeaking;
		m_flags |= eTIUF_Speaking;
	}
}

void STagInfoFlashRep::SetName(const TPlayerDisplayName& name)
{
	if (name.length() > 0)
	{
		m_name = name;
	}
	else
	{
		m_name = " ";
	}
	m_flags |= eTIUF_Name;
}

const STagInfoFlashRep::TFormattingString STagInfoFlashRep::GetFormattedRankString(const int rankdId, const ETagInfoFrame curFrame, const CHUDCVars* pCvars) const
{
	assert(pCvars);

	TFormattingString formattedRank;
	formattedRank.Format("<FONT size=\"%0d\">%0d</FONT>", pCvars->hud_tagnames_RankFontSize, rankdId);
	return formattedRank;
}

void STagInfoFlashRep::SetDeflection( const bool bHasDeflection )
{
	if (m_bDeflectionIconVisible != bHasDeflection)
	{
		m_bDeflectionIconVisible = bHasDeflection;
		m_flags |= eTIUF_Deflection;
	}
}
