#ifndef ___HUD_OBJECTIVELINE___
#define ___HUD_OBJECTIVELINE___

#include "HUD/Objects/HUDObject.h"

#define MAX_OBJECTIVE_LINES 4

class CHUD_ObjectiveLine : public CHUDObject
{
	DECLARE_TYPE(CHUD_ObjectiveLine, CHUDObject);
public :

	enum DirtyFlags
	{
		eDF_None			= 0,
		eDF_All				= 0xFFFF
	};

	class CLine
	{

	public:

		CLine()
		{
			HardReset();
		}

		virtual ~CLine()
		{

		}

		void HardReset();
		void SoftReset();

		void Update(const float frameTime, const Vec2& assetSize, const Vec2& offset);
		void Set(const EntityId source, const EntityId destination, const float time);
		bool IsUsed() const;
		bool IsEqual(const EntityId source, const EntityId destination) const;

		IFlashVariableObject* m_object;
		IFlashVariableObject* m_stretch;

	private:

		EntityId m_source;
		EntityId m_destination;
		float m_maxTime;
		float m_curTime;
		float m_length;
		bool m_isUsed;
	};

	CHUD_ObjectiveLine();
	virtual ~CHUD_ObjectiveLine();

	virtual void Init( void );
	virtual void PreDelete( void );

	virtual void Update( float frameTime );

	virtual void OnHUDEvent( const SHUDEvent& event );

private :

	void UpdateResolutionData();

	CLine	m_lines[MAX_OBJECTIVE_LINES];
	SOFT_ARRAY(m_lines);

	Vec2			SOFT(m_offset);
	Vec2			SOFT(m_assetSize);
};

#endif // ___HUD_OBJECTIVELINE___