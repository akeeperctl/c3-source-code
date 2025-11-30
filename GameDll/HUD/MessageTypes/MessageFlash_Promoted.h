#ifndef ___HUD_MESSAGE_PROMOTED_FLASH___
#define ___HUD_MESSAGE_PROMOTED_FLASH___

//----------------------------------------------------------------------------------------------

#include "IMessageFlash.h"

//----------------------------------------------------------------------------------------------

struct IFlashVariableObject;

//----------------------------------------------------------------------------------------------

struct SMessageFlash_Promoted : IMessageFlash
{
	SMessageFlash_Promoted();
	virtual ~SMessageFlash_Promoted();
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
	virtual void SetData(const IMessageData* messageData);
	virtual void UpdateFlash();
	virtual void Update(float frameTime);
	virtual const EHUDMessageType GetType() const { return eHMPM_PromotedMessage; }
	void SetDataPromoted( const char* promotedHeading, const char* rankHeading, const int rank );
	void CopyData(const SMessageFlash_Promoted *inFrom);
	virtual void SetVisible(const bool show);

public :
	IFlashVariableObject* m_pPromotedHeading; // Text
	//IFlashVariableObject* m_pRankHeading;  // Text
	IFlashVariableObject* m_pRankIcon;  // Icon
	IFlashVariableObject* m_pRoot;
	int8									m_visible;

	TFixed32String          m_promotedHeading;
	TFixed16String       m_rankHeading;
	int                   m_rank;
};

//----------------------------------------------------------------------------------------------

#endif // ___HUD_MESSAGE_PROMOTED_FLASH___
