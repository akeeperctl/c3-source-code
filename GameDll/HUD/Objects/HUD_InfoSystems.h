#ifndef __HUDINFOSYSTEMS_H__
#define __HUDINFOSYSTEMS_H__

#include "HUD/Objects/HUDObject.h"
#include "HUD/HUDTypes.h"

//////////////////////////////////////////////////////////////////////////


class CHUD_InfoSystems : public CHUDObject
{
	enum eDirtyFlags
	{
		eDF_None = 0,
		eDF_Show = 1,
		eDF_Hide = 2,
	};

	typedef uint8 TDirtyFlags;
private:
	static CHUD_InfoSystems *s_singleton;

public:

	CHUD_InfoSystems();
	virtual ~CHUD_InfoSystems();

	virtual void		Init();
	virtual void		PreDelete();
	virtual void		Update(float frameTime);

	virtual void		OnHUDEvent(const SHUDEvent& event);
	virtual void		StateActivated(const bool active);

	bool						IsSystemVisible(EInfoSystem inSystem)
	{
		return m_infos[inSystem].m_visible;
	}

	static CHUD_InfoSystems* GetHudInfoSystems() { return s_singleton; }

private:

	struct SInfo
	{
		CryFixedStringT<32>     m_membername;
		IFlashVariableObject*   m_object;
		IHUDAsset*              m_cgf;
		float                   m_timer;
		TDirtyFlags             m_dirtyFlags; // eDirtyFlags
		EInfoSystemPriority			m_priority;
		bool                    m_visible;
	};

	void                        Add(const int system, const float time, const char* info, const char* param1, const char* param2, const char* param3, const char* param4, const EInfoSystemPriority priority);
	void                        SetSystemVisible(const int system, const bool visible);
	void                        ClearAllSystems();

	SInfo	m_infos[eInfo_NumSystems];

	bool											m_active;
};


//////////////////////////////////////////////////////////////////////////

#endif //__HUDINFOSYSTEMS_H__

