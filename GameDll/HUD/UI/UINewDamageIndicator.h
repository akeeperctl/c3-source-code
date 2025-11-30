/************************************************************************/
/* New damage indicator UI element, Tim Furnish, 2009  									*/
/************************************************************************/

#ifndef __UINEWDAMAGEINDICATOR_H__
#define __UINEWDAMAGEINDICATOR_H__

#include "HUD/UI/UIElement.h"
#include "HUD/ColourFromXML.h"
#include "HUD/HUDEventDispatcher.h"

typedef CUIElement TParent_CUINewDamageIndicator;

class CUINewDamageIndicator : public TParent_CUINewDamageIndicator, IHUDEventListener
{
	// Internally-used definitions
	static const int                kMaxSegments = 16;

	enum EDamageIndicatorSegmentType
	{		
		eDIST_NotUpdated,					// Store the direction when receiving the event
		eDIST_PlayerUpdated,			// Calculate the direction with the origin (not updated) and the current player position
		eDIST_BothUpdated					// Calculate the direction with the current origin and target positions
	};

	struct SDamageIndicatorSegment
	{
		Vec3 m_originPos;
		float m_alpha;
		float m_angleRadians;
		IActor * m_originActor;
		EDamageIndicatorSegmentType m_type;
		bool m_drawn;
	};

	// Methods
	public:
	CUINewDamageIndicator();
	~CUINewDamageIndicator();

	void GetMemoryUsage(ICrySizer *pSizer) const
	{
		pSizer->AddObject(this, sizeof(*this));		
		TParent_CUINewDamageIndicator::GetInternalMemoryUsage(pSizer); // collect memory of parent class
	}

	private:
	virtual void Initialize(const XmlNodeRef params, IHUDUIElement* parent);
	virtual void Update (float frameTime);
	virtual void Draw (void) const;
	virtual void OnHUDEvent(const SHUDEvent& event);

	void AddDirectionalDamage (float angleRadians);
	void AddDirectionalDamage (const Vec3 &origin);
	void AddDirectionalDamage (int originEntityId);
	void ClearAllDamageIndicators( void );

	// Member variables
	SDamageIndicatorSegment         m_segments[kMaxSegments];
	CColourFromXml                  m_colour;
	CColourFromXml					m_colourNotDamage;
	float                           m_nonDirectionalDamageAlpha;
	float                           m_maxNonDirectionalAlphaWhenTakingDirectionalDamage;
	float                           m_filteredMaxAlpha;
	int                             m_segmentTextureId, m_nonDirectionalTextureId;
	int                             m_numDamageSegmentsToDisplay;
	bool                            m_drawNonDirectionalDamage;
	bool														m_preventDirectionalDamage;
};

#endif	// __UINEWDAMAGEINDICATOR_H__
