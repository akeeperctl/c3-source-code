#include "StdAfx.h"
#include "ScreenResolution.h"
#include <vector>

#if !defined(XENON) && !defined(PS3) && !defined(ORBIS)
#include "CryWindows.h"
#endif

namespace
{
  std::vector<ScreenResolution::SScreenResolution> s_ScreenResolutions;
}

namespace ScreenResolution
{
  //////////////////////////////////////////////////////////////////////////
  void InitialiseScreenResolutions()
  {
    #if !defined(XENON) && !defined(PS3)
		
		CryFixedStringT<16> format;

		SDispFormat *formats = NULL;
		int numFormats = gEnv->pRenderer->EnumDisplayFormats(NULL);
		if(numFormats)
		{
			formats = new SDispFormat[numFormats];
			gEnv->pRenderer->EnumDisplayFormats(formats);
		}

		int lastWidth, lastHeight;
		lastHeight = lastWidth = -1;

		for(int i = 0; i < numFormats; ++i)
		{

			if(HasResolution(formats[i].m_Width, formats[i].m_Height))
			{
				continue;
			}

			if(formats[i].m_Width < 800)
				continue;

			format.Format("%i X %i", formats[i].m_Width, formats[i].m_Height);

			SScreenResolution resolution(formats[i].m_Width, formats[i].m_Height, formats[i].m_BPP, format.c_str());
			s_ScreenResolutions.push_back(resolution);

			lastHeight = formats[i].m_Height;
			lastWidth = formats[i].m_Width;
		}

		if(formats)
			delete[] formats;

    #endif
  }
  //////////////////////////////////////////////////////////////////////////
  void ReleaseScreenResolutions()
  {
    s_ScreenResolutions.clear();
  }
	//////////////////////////////////////////////////////////////////////////
	bool GetScreenResolutionAtIndex(unsigned int nIndex, SScreenResolution& resolution)
	{
		assert(!(nIndex >= s_ScreenResolutions.size()));

		if (nIndex < s_ScreenResolutions.size())
		{
			resolution = s_ScreenResolutions.at(nIndex);
			return true;
		}
		return false;
	}
	//////////////////////////////////////////////////////////////////////////
	bool HasResolution(const int width, const int height)
	{
		const uint32 size = GetNumScreenResolutions();
		for(uint32 i=0; i<size; ++i)
		{
			if(s_ScreenResolutions[i].iWidth == width && s_ScreenResolutions[i].iHeight == height)
			{
				return true;
			}
		}
		return false;
	}
	//////////////////////////////////////////////////////////////////////////
	int GetNearestResolution(const int width, const int height)
	{
		const uint32 size = GetNumScreenResolutions();
		float minDifference = 1.0f;
		int nearestIndex = -1;
		for(uint32 i=0; i<size; ++i)
		{

			if(s_ScreenResolutions[i].iWidth == width && s_ScreenResolutions[i].iHeight == height)
			{
				return (int)i;
			}

			float difference = 0.0f;

			difference += abs(1.0f - (float)s_ScreenResolutions[i].iWidth / (float)width);
			difference += abs(1.0f - (float)s_ScreenResolutions[i].iHeight / (float)height);

			if(difference < minDifference)
			{
				nearestIndex = (int)i;
				minDifference = difference;
			}
		}

		return nearestIndex;
	}
  //////////////////////////////////////////////////////////////////////////
  unsigned int GetNumScreenResolutions()
  {
    return s_ScreenResolutions.size();
  }
}

#if defined(SONY_ANTI_TAMPER_ENABLED)
void SpotCheckTriggerFunction()
{
	if (!gEnv)
		return;

	const int nSeed=(uint32)gEnv->pTimer->GetAsyncTime().GetValue();
	CMTRand_int32	pseudoRandom(nSeed);

	std::vector<std::pair<string,int>> lstCvars;

	// a negative value will assign it a random value.
	lstCvars.push_back(std::pair<string,int>("e_Particles",0));
	lstCvars.push_back(std::pair<string,int>("e_Decals",0));
	lstCvars.push_back(std::pair<string,int>("e_Vegetation",1-(nSeed&1)));
	lstCvars.push_back(std::pair<string,int>("e_DynamicLightsMaxEntityLights",-666));
	lstCvars.push_back(std::pair<string,int>("e_MergedMeshesInstanceDist",-666));	
	lstCvars.push_back(std::pair<string,int>("e_ViewDistRatio",-666));
	lstCvars.push_back(std::pair<string,int>("e_LodRatio",-1));

	for (std::vector<std::pair<string,int>>::iterator i=lstCvars.begin();i!=lstCvars.end();++i)
	{		
		if (ICVar * pVar = gEnv->pConsole->GetCVar( i->first.c_str() ))		
		{			
			int		nVal=i->second;
			if (nVal<0)					
			{
				int nMin=0;
				if (nVal!=-666)
					nMin=-nVal;
				nVal = nMin+(pseudoRandom.Generate() & 15);
			}

			string sTemp;
			sTemp.Format("%d",nVal);			
			pVar->ForceSet(sTemp.c_str());
		}
	} //i
}

SONY_API_GLOBAL_DEFINES(1, (DWORD) &gSonyGlobalDefines, (DWORD) SpotCheckTriggerFunction,)

#endif
