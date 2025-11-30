#ifndef __MENUDATA_MP_ASSESSMENTS_H__
#define __MENUDATA_MP_ASSESSMENTS_H__

#include "FrontEnd/MenuData.h"

//////////////////////////////////////////////////////////////////////////

struct IFlashPlayer;
struct IFlashVariableObject;

//////////////////////////////////////////////////////////////////////////

// Adds buttons for Operative Status Assessments Categories
class CMenuMPOSAssessmentsCategories: public CMenuObject
{
public:

	CMenuMPOSAssessmentsCategories();
	virtual ~CMenuMPOSAssessmentsCategories();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Close();
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

	static int32 GetChosenAssessmentCategory( void ) { return s_chosenAssessmentCategory; }
	static const char* GetChosenAssessmentUIGroup( void ) { return s_chosenAssessmentUIGroup.empty() ? NULL : s_chosenAssessmentUIGroup.c_str(); }
private:
	
	void ShowContextInfoForSet( const int skillCategoryId, const char* skillCategoryUIGroup, const bool bLocked );

	CryFixedStringT<16> m_nextScreen;
	IFlashPlayer*        m_pPlayer;

	static int32        s_chosenAssessmentCategory;						// Category index	or...
	static CryFixedStringT<32> s_chosenAssessmentUIGroup;			// Category UI group name
};


//////////////////////////////////////////////////////////////////////////
// Adds buttons and context information for Operative Status Assessments Details

class CMenuMPOSAssessmentsDetails: public CMenuObject
{
public:

	CMenuMPOSAssessmentsDetails();
	virtual ~CMenuMPOSAssessmentsDetails();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

private:

	CryFixedStringT<16> m_nextScreen;
};


//////////////////////////////////////////////////////////////////////////
// Controls the context information
class CMenuAssessmentSubScreen: public CMenuObject
{
public:

	CMenuAssessmentSubScreen();
	virtual ~CMenuAssessmentSubScreen();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	// ~CMenuObject

private:

	CryFixedStringT<128> m_path;
};


//////////////////////////////////////////////////////////////////////////
// Controls the context information
class CMenuAssessmentDisplayUpdater: public CMenuObject
{
public:

	CMenuAssessmentDisplayUpdater();
	virtual ~CMenuAssessmentDisplayUpdater();

	// CMenuObject
	virtual void Initialize(const XmlNodeRef paramNode);
	virtual void Announce(IFlashPlayer* pPlayer);
	virtual void Close();
	virtual void OnCommand(const char* command, const char* param);
	// ~CMenuObject

private:

	void ShowContextInforForGroup( const int setId, const int groupId );

	CryFixedStringT<128> m_infoBlocksPath;
	IFlashPlayer*        m_pPlayer;
	bool                 m_ready;
};

//////////////////////////////////////////////////////////////////////////

#endif /* __MENUDATA_MP_ASSESSMENTS_H__ */
