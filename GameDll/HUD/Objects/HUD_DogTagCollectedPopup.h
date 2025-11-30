#ifndef ___CHUD_DOGTAGCOLLECTED__
#define ___CHUD_DOGTAGCOLLECTED__

#include "HUD/Objects/HUDObject.h"
#include "Dogtag.h"
#include "DogTagFlashObject.h"
#if 0
class CHUD_DogTagCollectedPopup : public CHUDObject
{
public:
	CHUD_DogTagCollectedPopup();

	void InitWithPath(IFlashPlayer *pFlashPlayer, const char *path);

	//CHUDObject
	virtual void Init( void );
	virtual void Draw( void );
	virtual void Update( float frameTime );
	virtual void OnHUDEvent(const SHUDEvent& event);
	virtual void PreDelete( void );
	//~CHUDObject
	
private:

	CDogtag::STagInfo  m_tagInfo;

	IHUDAsset*  m_pAsset;

	std::auto_ptr<CDogTagFlashObject> m_dogTagFlashObj;
};

#endif
#endif //___CHUD_DOGTAGCOLLECTED__
