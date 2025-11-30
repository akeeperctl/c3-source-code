#ifndef ___HUD_PSL_CAPTUREBAR___
#define ___HUD_PSL_CAPTUREBAR___ 

#include "HUD/Objects/HUDObject.h"
#include "HUD/HUDTypes.h"
#include <CryFixedArray.h>

struct IHUDAsset;
struct IFlashVariableObject;

class CHUD_PSL_CaptureBarImpl
{
	public:
		CHUD_PSL_CaptureBarImpl();
		~CHUD_PSL_CaptureBarImpl();

		void Update(float frameTime);
		void Init(IHUDAsset *inAsset, const char *inRootFlashPath);
		void PreDelete();

		void ManageCaptureBar(EHUDPowerStruggleCaptureBarType inType, float inChargeAmount, bool inContention, const char *inStr);
		bool GetRootVisible() { return m_visible; }


	protected:
		IHUDAsset							*m_pAsset;

		struct SBarTypeData
		{
			IFlashVariableObject *m_voBarRootClip;
			IFlashVariableObject *m_voBar1;
			IFlashVariableObject *m_voBar2;
			IFlashVariableObject *m_voText;

			SBarTypeData()
			{
				m_voBarRootClip=NULL;
				m_voBar1=NULL;
				m_voBar2=NULL;
				m_voText=NULL;
			}
			
			void Init(IHUDAsset *inAsset, const char *inFlashPath);
			void PreDelete();
		};
		typedef CryFixedArray<SBarTypeData, 4> TBarTypeDataArray;

		static const char			*m_flashPaths[];
		IFlashVariableObject	*m_voRootClip;

		TBarTypeDataArray			m_barTypeDataArray;

		EHUDPowerStruggleCaptureBarType m_currentBarType;
		float									m_chargeAmount;
		bool									m_contention;
		CryFixedStringT<64>		m_currentStr;

		EHUDPowerStruggleCaptureBarType m_newBarType;
		float									m_newChargeAmount;
		bool									m_newContention;
		CryFixedStringT<64>   m_newStr;

		int										m_lastChargeBarFrameSet;
		bool									m_visible;				// controls overall visibility of capture bar

		void SetRootVisible(bool inVis);
		void UpdateCaptureBar(EHUDPowerStruggleCaptureBarType inType, float inChargeAmount, bool inContention, const char *inString);
};

class CHUD_PSL_CaptureBar : public CHUDObject
{
	private:
		typedef CHUDObject inherited;

	public:
		CHUD_PSL_CaptureBar();
		virtual ~CHUD_PSL_CaptureBar();

		virtual void Update(float frameTime);
		virtual void Init();
		virtual void PreDelete();
		virtual void SetVisible( const bool show );

		virtual void OnHUDEvent( const SHUDEvent& event );

	protected:
		CHUD_PSL_CaptureBarImpl m_impl;
		IHUDAsset							*m_pAsset;
		bool									m_visibleSet;			// what visibility was last set on flash elements
		bool									m_visible;				// controls overall visibility of capture bar

};

#endif // ___HUD_PSL_CAPTUREBAR___ 
