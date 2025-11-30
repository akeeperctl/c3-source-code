#ifndef ___HUD_NETWORKDEBUG___
#define ___HUD_NETWORKDEBUG___

#include "HUD/Objects/HUDObject.h"
#include "DebugUtility/DebugDataCollectionHub.h"

class CHUD_NetworkDebug : public CHUDObject
{
public:
	
	CHUD_NetworkDebug();
	virtual ~CHUD_NetworkDebug(){}

	void Init(void);
	void Update(float frameTime);
	void Draw();
	void PreDelete(void);

	void OnHUDEvent(const SHUDEvent& event);

	static void CmdEnableNetworkDebug (IConsoleCmdArgs *pArgs);
	static void CmdDisableNetworkDebug (IConsoleCmdArgs *pArgs);
	static CDebugDataCollectionHub::TTextBuffer& GetDebugText(){return m_textBuffer;} 

private:
	void SetText(const CDebugDataCollectionHub::TTextBuffer &buffer);

private:
	
	static TTextBuffer m_textBuffer; 

	IHUDAsset* m_pAsset;
	IFlashVariableObject* m_pText;
	bool m_visible;
};


#endif // ___HUD_NETWORKDEBUG___
