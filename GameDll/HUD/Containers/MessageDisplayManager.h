#ifndef ___HUD_DISPLAYMANAGER___
#define ___HUD_DISPLAYMANAGER___

//----------------------------------------------------------------------------------------------

#include "HUD/Containers/IMessageData.h"
#include "HUD/MessageTypes/IMessageFlash.h"

//----------------------------------------------------------------------------------------------

struct IMessageData;
struct IHUDAsset;

//----------------------------------------------------------------------------------------------

struct SMultiMessageDisplayManager
{
public : // Interface
	SMultiMessageDisplayManager();
	~SMultiMessageDisplayManager();

	void Init( IHUDAsset* pAsset, const char* root, const uint8 numberDisplayItems, IMessageFlash** arrayOfIMessageFlashPointers );
	void PreDelete( void );
	bool Tick( const float dftime, const float timeMultiplier ); // returns true when done.
	void SetVisible( const bool show);
	void Draw( void );
	void Update( const float dftime );
	void SetData(IMessageData* messageData);
	void CopyData(const SMultiMessageDisplayManager *inFrom);
	void Clear();

	const EHUDMessageType GetType() const { return m_type; }
	const bool GetVisible() const { return m_visible; }

private:

	void InitAnims( void );
	void SetType(const EHUDMessageType inType);

	//---------------------------------------

private : // data

	IMessageFlash**                 m_messageDisplays;
	IMessageFlash*                  m_pCurMessage;
	IHUDAsset*                      m_pAsset;
	IMessageData*                   m_pData;

	int                             m_numberMessageTypes;

	/*
	SXPNotifyFlash                  m_xpNotify;
	SPromotedFlash                  m_promoted;
	//SPSkillAssessment               m_skillAssessment;
	SDogtagFlash                    m_dogTag;
	SPerkNotifyFlash								m_perk;
	*/

	IFlashVariableObject*           m_pAnimation;
	IFlashVariableObject*						m_voBackground;
	EHUDMessageType									m_type;
	bool														m_visible;	// to help manage the shunting of the messages

/*
	int			                        m_inFrame;
	int                             m_inDuration;
	int		                          m_loopFrame;
	int															m_loopDuration;
	int															m_outroFrame;
	int															m_outroDuration;
	int															m_dataReadyFrame;

	float                           m_frameAdvanceRemainder;	// to be deleted
	int															m_curFrame;								// to be deleted
	bool                            m_loop;
*/

};

//----------------------------------------------------------------------------------------------

#endif // ___HUD_DISPLAYMANAGER___
