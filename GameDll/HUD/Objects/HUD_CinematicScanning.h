#ifndef __HUD_CINEMATICSCANNING_H__
#define __HUD_CINEMATICSCANNING_H__

#include "HUD/Objects/HUDObject.h"

//////////////////////////////////////////////////////////////////////////


class CCinematicScanningObject;

//////////////////////////////////////////////////////////////////////////


class CHUD_CinematicScanning : public CHUDObject
{
	DECLARE_TYPE(CHUD_CinematicScanning, CHUDObject);

public:

	enum DirtyFlags
	{
		eDF_None							= 0,
		eDF_Render						= BIT(0),
		eDF_All								= 0xFFFF
	};

	CHUD_CinematicScanning();
	virtual ~CHUD_CinematicScanning();

	virtual void Init();
	virtual void PreDelete();

	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void Update(float frameTime);

	virtual void StateActivated(const bool active);

#if !defined(_RELEASE)
	static void CmdReload(IConsoleCmdArgs *pArgs);
	static void RegisterReloadCmd();
#endif

private:

	CCinematicScanningObject* GetScanningObjectByName(const char* objectName);

	void ReloadScanningObjectData();
	void ClearScanningObjectData();
	void StopAll();
	bool IsPlaying() const;

	typedef std::vector<CCinematicScanningObject*> TScanningObjects;

	TScanningObjects				SOFT(m_objects);

	IHUDAsset*							SOFT(m_pAsset);

	uint8										SOFT(m_dirty);

#if !defined(_RELEASE)
	static bool				s_reloadInfo;
#endif //!defined(_RELEASE)
};

#endif //__HUD_CINEMATICSCANNING_H__

