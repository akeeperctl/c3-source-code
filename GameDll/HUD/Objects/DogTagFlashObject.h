#ifndef ___CDOGTAG_FLASH_OBJECT__
#define ___CDOGTAG_FLASH_OBJECT__

#include "Dogtag.h"
#include "HUD/HUDEventDispatcher.h"

struct IFlashVariableObject;

class CDogTagFlashObject : public IHUDEventListener
{
public:
	enum EState
	{
		eState_Hidden = 0,
		eState_Show,
	};
	typedef uint8  TState;

public:
	CDogTagFlashObject();
	~CDogTagFlashObject();

	void Clear(const bool shouldHide);

	void InitWithPath( IFlashPlayer *pFlashPlayer, const char *path, const bool hud = false);
	bool HasInited() { return m_inited; }

	void ShowDogtag( const CDogtag::STagInfo &tagInfo, const bool bShowContents=true );
	void HideDogtag();
	bool IsHidden() { return (m_state == eState_Hidden); }

	void RegisterForHUDEvents();
	void UnregisterForHUDEvents();

	//IHUDEventListener
	virtual void OnHUDEvent(const SHUDEvent& event);
	//~IHUDEventListener

private:
	void UpdateDogTagFlash(const CDogtag::STagInfo &tagInfo);
	void SetState(TState newState);
	void UpdateState(TState newState);
	ILINE TState GetState() { return m_state; }

	struct SDogtagStyleFlash
	{
		IFlashVariableObject*	m_vo_bg;
		IFlashVariableObject*	m_vo_Front;
		IFlashVariableObject* m_vo_Texture;
		IFlashVariableObject* m_vo_Noise;
		
		IFlashVariableObject*	m_vo_PlayerName_Text;
		IFlashVariableObject*	m_vo_ClanTag_Text;
		IFlashVariableObject*	m_vo_RankIcon;
		IFlashVariableObject*	m_vo_Rank_Text_Text;

		bool m_hud;

		SDogtagStyleFlash();
		void Init(IFlashPlayer *pFlashPlayer, const char *path, const bool hud);
		void PreDelete();

		void UpdateTagInfo(const CDogtag::STagInfo &tagInfo, bool bShowContents);

		void SetVisible(const bool visible);
		void SetTexture(const string& texturePath);

		void SetName(const char* name);
		void SetRank(const int8 rank, const int8 reincarnations);
		void SetClanTag( const char * clan );
	};

	static const int k_flash_dogtag_styles = 16; //NUM_DOGTAG_FRAMES
	SDogtagStyleFlash				m_dogtagStyle[ k_flash_dogtag_styles ];
	SDogtagStyleFlash				m_dogtagStyle_Alpha;

	// Flash Objects
	IFlashVariableObject*  m_vo;

	bool m_inited;
	bool m_isHud;
	bool m_bShowContents;

	TState  m_state;

	EntityId m_ownerId;
	int	m_currentStyle;
};


#endif //___CDOGTAG_FLASH_OBJECT__
