#ifndef __HUD_ENERGYOVERLAY_H__
#define __HUD_ENERGYOVERLAY_H__

#include "HUD/Objects/HUDObject.h"
#include "NanoSuitDefs.h"
#include "HUD/HUDTypes.h"

enum EEnergyOverlayType
{
	eEOT_None						= 0,
	eEOT_Boosted				= (1<<0),
	eEOT_EnergyLeech		= (1<<1),
};

struct IHUDAsset;
struct IFlashVariableObject;

class CHUD_EnergyOverlay : public CHUDObject
{
	public:

		CHUD_EnergyOverlay();
		virtual ~CHUD_EnergyOverlay();

		virtual void Update(float frameTime);
		virtual void Init();
		virtual void PreDelete();

		virtual void OnHUDEvent( const SHUDEvent& event );

	private:
		struct SHudStyleEnergyOverlayItems
		{
			SHudStyleEnergyOverlayItems()
				: m_voRootClip(NULL)
				, m_voBarClip(NULL)
				, m_voRippleClip(NULL)
				, m_rippleTotalFrames(0)
			{
			}

			IFlashVariableObject* m_voRootClip;
			IFlashVariableObject* m_voBarClip;
			IFlashVariableObject* m_voRippleClip;

			int	m_rippleTotalFrames;
		};

		typedef std::vector<SHudStyleEnergyOverlayItems> THUDStyleEnergyOverlayItems;

		void SetEnergy(const float energy);
		void ActivateOverlay(const EEnergyOverlayType type);
		void DeactivateOverlay(const EEnergyOverlayType type);
		void UpdateEnergyLeech(const int framesToIncrementAnim, const float frameTime);
		void UpdateBoosted(const int framesToIncrementAnim);
		void SetHUDStyle(const EHUDStyle hudStyle);

		THUDStyleEnergyOverlayItems		m_hudStyleItems;
		SHudStyleEnergyOverlayItems*	m_pCurrentHUDStyleItems;
		EHUDStyle											m_hudStyle;

		int										m_energy;
		int										m_lastEnergy;
		int										m_overlayType;
		float									m_frameAdvanceRemainder;
		int										m_rippleFrame;
		float									m_energyLeechTimer;

		IHUDAsset							*m_pAsset;
		IHUDAsset							*m_pAssetAlien;
};

#endif // __HUD_ENERGYOVERLAY_H__
