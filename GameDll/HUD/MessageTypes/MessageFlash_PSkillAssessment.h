#ifndef ___HUD_MESSAGE_PSKILLASSESSMENT_FLASH___
#define ___HUD_MESSAGE_PSKILLASSESSMENT_FLASH___

//----------------------------------------------------------------------------------------------

#include "IMessageFlash.h"

//----------------------------------------------------------------------------------------------

struct IFlashVariableObject;

//----------------------------------------------------------------------------------------------

struct SMessageFlash_PSkillAssessment : IMessageFlash
{
	SMessageFlash_PSkillAssessment();
	virtual ~SMessageFlash_PSkillAssessment();
	virtual void Init(IHUDAsset* pAsset, const char* root);
	virtual void PreDelete();
	virtual void SetData(const IMessageData* messageData);
	virtual void UpdateFlash();
	virtual void Update(float frameTime);
	virtual void SetVisible(const bool show);

	void SetDataSkillAssessment( const char* assessmentHeading, const int xpPoints, const char* desciption );
	void CopyData(const SMessageFlash_PSkillAssessment *inFrom);

public :
	IFlashVariableObject* m_pAssessmentHeading; // Text
	IFlashVariableObject* m_pAssessmentBody;  // Text
	IFlashVariableObject* m_pRoot;
	int8									m_visible;

	TFixed32String                    m_assessmentHeading;
	TFixed32String              m_description1;
	TFixed32String              m_description2;
	TFixed32String              m_description3;
	TFixed32String              m_description4;
};

//----------------------------------------------------------------------------------------------

#endif //___HUD_MESSAGE_PSKILLASSESSMENT_FLASH___
