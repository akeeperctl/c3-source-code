#ifndef ___HUD_NOTIFY_SIMPLE_POINTS___
#define ___HUD_NOTIFY_SIMPLE_POINTS___

//////////////////////////////////////////////////////////////////

#include "HUD/Objects/HUD_NotifySharedTypes.h"

//////////////////////////////////////////////////////////////////

struct IHUDAsset;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////

class CHUD_Notify_SimplePoints 
{
public :

	enum EState
	{
		eState_inactive=0,
		eState_startShowingScore,
		eState_showingScore,
		eState_done,
	};

	//-------------------------------------------------------------

	CHUD_Notify_SimplePoints();
	virtual ~CHUD_Notify_SimplePoints(){};

	void Init(IHUDAsset* pAsset, const char* root);
	void PreDelete();
	bool UpdateFlash(const int numFrames, const float dt);
	void Update();

	void AddNewScoreToPoints( const int newScore );
	bool GetIsVisible() { return m_isVisible; }
	void SetIsActive(const bool inActive)
	{
		m_isActive = inActive;
	}
	void SetVisible(const bool show)
	{
		bool useShow = show && m_isActive;

		m_pAsset->SetVisible(useShow);
		m_isVisible=useShow;
	}

private :

	void SetState(EState newState);

	EState									m_curState;
	int											m_rootCurFrame;
	int											m_totalFrames;
	
	int											m_currentPoints;

	IHUDAsset*							m_pAsset;
	IFlashVariableObject*		m_voRoot;
	IFlashVariableObject*		m_voScoreText;
	
	bool										m_isVisible;
	bool										m_isActive;
};

#endif //___HUD_NOTIFY_SIMPLE_POINTS___
