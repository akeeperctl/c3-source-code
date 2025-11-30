#include "StdAfx.h"

#include "MatchInvitePopupWidget.h"
#include "IFlashPlayer.h"
#include "FrontEnd/FrontEndDefines.h"
#include "Flash/Flash.h"
#include "HUD/HUDUtils.h"
#include "Network/FriendManager/GameFriendsMgr.h"

#if FRONTEND_ENABLE_EXTRA_DEBUG
#include "Utility/CryWatch.h"
#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#endif //ENABLE_HUD_EXTRA_DEBUG

//---------------------------------------------------------------------------

CMatchInvitePopupWidget::CMatchInvitePopupWidget()
: m_pPopupFlashPlayer(NULL)
, m_pRootMC(NULL)
, m_pMessageText(NULL)
, m_pMessageText2(NULL)
, m_pMessage(NULL)
, m_frameAdvanceRemainder(0.0f)
, m_curFrame(0)
, m_totalFrames(0)
, m_initialised(false)
, m_animating(false)
{
	//...
}

CMatchInvitePopupWidget::~CMatchInvitePopupWidget()
{
	assert(!m_pRootMC);
	PreDelete();
}

void CMatchInvitePopupWidget::Init()
{
	IFlashPlayer* pFlashPlayer = CFlash::CreateSafeFlashPlayerInstance( "/libs/ui/NotificationPopUp.gfx", IFlashPlayer::eCat_Temp_TessHeavy );
	m_pPopupFlashPlayer = pFlashPlayer;
	CRY_ASSERT(pFlashPlayer);
	pFlashPlayer->SetBackgroundAlpha(0.0f);

	FE_FLASHVAROBJ_REG( pFlashPlayer, "_root.MatchInvitePopup", m_pRootMC ); // animation
	FE_FLASHVAROBJ_REG( pFlashPlayer, "_root.MatchInvitePopup.Invite.Message", m_pMessage );
	FE_FLASHVAROBJ_REG( pFlashPlayer, "_root.MatchInvitePopup.Invite.Message.Text", m_pMessageText );
	FE_FLASHVAROBJ_REG( pFlashPlayer, "_root.MatchInvitePopup.Invite.Message.Text2", m_pMessageText2 );

	m_initialised = true;
	m_animating = false;

	m_pRootMC->SetVisible(false);
	m_pRootMC->GotoAndStop(1);

	SFlashVarValue flashVarValue = SFlashVarValue::CreateUndefined();
	if (m_pRootMC->GetMember("_totalframes", flashVarValue))
	{
		m_totalFrames = static_cast<int>(flashVarValue.GetDouble());
		CryLog("CMatchInvitePopupWidget::Init() has found  totalFrames=%d", m_totalFrames);
	}
	else
	{
		CryLog("CMatchInvitePopupWidget::Init() has failed to find totalFrames. This should not happen!");
	}

	g_pGame->GetWarnings()->UpdateResolution(gEnv->pRenderer->GetWidth(), gEnv->pRenderer->GetHeight());
}

void CMatchInvitePopupWidget::PreDelete()
{
	FE_FLASHOBJ_SAFERELEASE(m_pRootMC);
	FE_FLASHOBJ_SAFERELEASE(m_pMessageText);
	FE_FLASHOBJ_SAFERELEASE(m_pMessageText2);
	FE_FLASHOBJ_SAFERELEASE(m_pMessage);
	SAFE_RELEASE(m_pPopupFlashPlayer);

	m_curFrame = 1;
	m_initialised = false;
	m_animating = false;
}

void CMatchInvitePopupWidget::SetDataAndStartAnim( )
{
	CRY_ASSERT(m_messageQueue.size() != 0);

	bool isValidOnMenu = false;
	if( CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashFrontEnd().get() )
	{
		CFlashFrontEnd::EFlashMenus curMenu = pFrontEnd->GetCurrentMenu();
		isValidOnMenu = IsValidOnMenu(curMenu);
	}

	if(isValidOnMenu)
	{
		if (!m_initialised)
		{
			Init(); // Allocates player instance
		}

		if(m_initialised)
		{
			assert(!m_animating);
			assert(ShouldBeSeen());
			assert(m_pRootMC);

			m_pRootMC->SetVisible(true);
			m_pRootMC->GotoAndStop(1);

			SPopupMessageData &messageData = m_messageQueue.front();

			if (messageData.m_message2.empty())
			{
				m_pMessage->GotoAndStop(2);
			}
			else
			{
				m_pMessage->GotoAndStop(1);
			}

			m_pMessageText->SetText(messageData.m_message.c_str());
			m_pMessageText2->SetText(messageData.m_message2.c_str());

			m_animating = true;
			m_frameAdvanceRemainder = 0.0f;
			m_curFrame = 0;

			m_messageQueue.pop();
		}
	}
}

void CMatchInvitePopupWidget::AddNewInvitesToQueue()
{
	bool isValidOnMenu = false;
	if( CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashFrontEnd().get() )
	{
		CFlashFrontEnd::EFlashMenus curMenu = pFrontEnd->GetCurrentMenu();
		isValidOnMenu = IsValidOnMenu(curMenu);
	}

	if(isValidOnMenu)
	{
#if FRONTEND_ENABLE_EXTRA_DEBUG
		CHUDCVars* pVars = g_pGame->GetHUD()->GetCVars();
		if (pVars && pVars->hud_pc_invite_test)
		{
			const char *newMessage = CHUDUtils::LocalizeString("@ui_pc_game_invite", "bob" );
			AddPopupMessage(newMessage);
		}
		else
#endif // FRONTEND_ENABLE_EXTRA_DEBUG
		{
			// look for new message to show
			CGameFriendsMgr* pGfm = g_pGame->GetGameFriendsMgr(); 
			TLobbyUserNameString inviterName;
			uint32 consumedFlags=0;

			if (pGfm && pGfm->GetNewInvite(inviterName, consumedFlags)) 
			{
				const char *newMessage = NULL;
				switch(consumedFlags)
				{
					case eGFDF_isInvitingToMatchConsumed:
						newMessage = CHUDUtils::LocalizeString("@ui_pc_game_invite", inviterName );
						break;
					case eGFDF_isInvitingToSquadConsumed:
						newMessage = CHUDUtils::LocalizeString("@ui_squad_invite_from", inviterName );
						break;
					case eGFDF_hasBeenInvitedToSquadConsumed:
						newMessage = CHUDUtils::LocalizeString("@ui_squad_invite_sent", inviterName );
						break;
					default:
						CRY_ASSERT_MESSAGE(0, string().Format("unhandled consumedFlags=%x", consumedFlags));
						CryLog("CMatchInvitePopupWidget::AddNewInvitesToQueue() unhandled consumedFlags=%x", consumedFlags);
						break;
				}

				AddPopupMessage(newMessage);
			}
		}
	}
}

void CMatchInvitePopupWidget::Update( const float fTime )
{
#if FRONTEND_ENABLE_EXTRA_DEBUG
	CHUDCVars* pVars = g_pGame->GetHUD()->GetCVars();
	if (pVars && pVars->hud_pc_invite_debug)
	{
		if(m_initialised)
		{
			CryWatch( "<PopupWidget> %s, m_curFrame=%00d", (m_animating?"animating":"         "), m_curFrame );
			CryWatch( "messageQueue: size=%d; nextMessage=%s", m_messageQueue.size(), m_messageQueue.size() > 0 ? m_messageQueue.front().m_message.c_str() : "N/A");
		}
		else
		{
			CryWatch( "<PopupWidget> NOT INITIALISED" );
		}
	}
#endif // FRONTEND_ENABLE_EXTRA_DEBUG

	if(m_animating)
	{
		bool isValidOnMenu = false;
		if( CFlashFrontEnd* pFrontEnd = g_pGame->GetFlashFrontEnd().get() )
		{
			CFlashFrontEnd::EFlashMenus curMenu = pFrontEnd->GetCurrentMenu();
			isValidOnMenu = IsValidOnMenu(curMenu);
		}

		bool stop = false;

		if(isValidOnMenu)
		{
			int curFrame = GetFrame(fTime);

			if(m_curFrame!=curFrame)
			{
				if(curFrame<m_totalFrames)
				{
					m_curFrame = curFrame;
				}
				else
				{
					stop = true;
					curFrame = m_curFrame = 0;
				}
			}

			if (m_pRootMC)
			{
				m_pRootMC->GotoAndStop(curFrame);
			}
		}

		if(stop)
		{
			m_animating = false;
			PreDelete(); // Deallocate player instance
		}
	}
	else
	{
		// we have to support the legacy flags based way of adding some messages to our queue as details like player name aren't set upon receiving some invites when we create a cached friend for them
		AddNewInvitesToQueue();

		if (m_messageQueue.size() != 0)
		{
			SetDataAndStartAnim();
		}
	}
}

void CMatchInvitePopupWidget::Draw(bool bAllowLockless)
{
	if (m_pPopupFlashPlayer)
	{
		if (bAllowLockless)
		{
			m_pPopupFlashPlayer->RenderRecordLockless();
			m_pPopupFlashPlayer->RenderPlaybackLockless(true);
		}
		else 
		{
			m_pPopupFlashPlayer->Render(true);
		}
	}
}

void CMatchInvitePopupWidget::AddPopupMessage(const char *inMessage, const char * inMessage2 /*=NULL*/)
{
	if (m_messageQueue.size() >= k_maxNumPopupMessages)
	{
		CryLog("CMatchInvitePopupWidget::AddPopupMessage() message queue is full so can't add inMessage=%s", inMessage);
	}
	else
	{
		SPopupMessageData newMessage(inMessage, inMessage2);

		m_messageQueue.push(newMessage);
	}
}

const bool CMatchInvitePopupWidget::IsValidOnMenu(CFlashFrontEnd::EFlashMenus menu) const
{
	return true;
}

const bool CMatchInvitePopupWidget::ShouldBeSeen() const
{
	return true;// valid on all menus
}

const int CMatchInvitePopupWidget::GetFrame(float frameTime)
{
	static const float k_playerFrameRate = 30.0f;
	static const float kFlashFrameDuration = 1.0f * __fres(k_playerFrameRate);

	const float frameAdvanceRemainderWas = m_frameAdvanceRemainder;
	const float timeToIncrementAnim = m_frameAdvanceRemainder + frameTime;
	const int framesToIncrementAnim = static_cast<int>(floor(timeToIncrementAnim * k_playerFrameRate)); // == timeToIncrementAnim / kFlashFrameDuration;
	const float frameIncrementDuration = framesToIncrementAnim * kFlashFrameDuration;
	m_frameAdvanceRemainder = timeToIncrementAnim - frameIncrementDuration;

	int curFrame = m_curFrame;
	if (framesToIncrementAnim > 0)
	{
		curFrame += framesToIncrementAnim;
	}

	return curFrame;
}

//---------------------------------------------------------------------------
