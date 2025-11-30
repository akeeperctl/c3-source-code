#ifndef ___HUD_DOGTAG_COLLECTED_FLASH___
#define ___HUD_DOGTAG_COLLECTED_FLASH___

//----------------------------------------------------------------------------------------------

//#include "IMessageFlash.h"
#include "Dogtag.h"
#include "HUD/ControllerButtons.h"
#include "PerkManager.h"

//----------------------------------------------------------------------------------------------

struct IFlashVariableObject;
struct SHUDMessageGenericData;

//----------------------------------------------------------------------------------------------

// TODO use simplified flash... MUST use UpdateFlash() and CopyData()
struct SMessageFlash_DogtagCollected /*: IMessageFlash*/
{
	enum EState {
		eNone = 0,
		eLower_PlayingDogtag,
		eLower_PlayingBonusDogtag,
		eLower_LoopingBonus,
		eLower_PlayingBonusOutro,
	};

	SMessageFlash_DogtagCollected();
	virtual ~SMessageFlash_DogtagCollected();
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
#if 0
	virtual void SetData(const IMessageData* messageData);
#endif //0
	virtual const bool Update(float frameTime);
	virtual void SetVisible(const bool show);
	//virtual const EHUDMessageType GetType() const { return eHMPM_Dogtag; }
	void SetDataDogTag( const EPerks awardTargetPerkId, const int numDogTagsCollected, const int numDogTagsLeftToCollect, const bool isAwarded );
	void SetDataDogTagInternal( const EPerks awardTargetPerkId, const int numDogTagsCollected, const int numDogTagsLeftToCollect, const bool isAwarded );	
	void CopyData(const SMessageFlash_DogtagCollected *inFrom);
	const int GetFrame(float frameTime);

	void SetShoulShowPerk(const bool show, const EPerks awardedPerk){ m_showingAward=show; m_awardedPerk=awardedPerk; }
	void UpdateInputIcons();

	void SetButtonAndKeyboardInput();

public :

	CControllerButtons m_controllerButtons;

	SHUDMessageGenericData* m_pData;
	IFlashVariableObject*   m_pRoot;
	IFlashVariableObject*   m_pNumDogtagsCollectedText;
	IFlashVariableObject*   m_pNumDogtagsTargetText;
	IFlashVariableObject*   m_pAwardedPerkName;
	IFlashVariableObject*   m_pAwardedPerkIcon;
	//IFlashVariableObject*   m_pAwardedPerkIconBg;

	IFlashVariableObject*   m_pAwardedPerkControllerButton;
	IFlashVariableObject*   m_pAwardedPerkPcButton;


	//CDogTagFlashObject m_dogTagFlashObject;
	EState         m_state;
	EPerks         m_awardedPerk;
	EControlScheme m_curControlScheme;
	int    m_curFrame;
	int    m_numCollected;
	int    m_numLeftToCollect;
	float  m_frameAdvanceRemainder;
	bool   m_showingAward;

	int8   m_visible;
};

//----------------------------------------------------------------------------------------------

#endif // ___HUD_DOGTAG_COLLECTED_FLASH___
