#include "StdAfx.h"
#include "HUD/UIElementManager.h"
#include "HUD/UI/IUIElement.h"
#include "HUD/UI/UIElement.h"
#include "HUD/HUDDefines.h"
#include "Utility/CryWatch.h"

#include <GameXmlParamReader.h>

#if defined(PS3)
#define LOAD_PS3_CONTROLLER_ICONS		1
#else
#define LOAD_PS3_CONTROLLER_ICONS		0
#endif

CUIElementManager::CUIElementManager()
{
	//...
}

CUIElementManager::~CUIElementManager()
{
	Clear();
}

void CUIElementManager::Clear( void )
{
	CryLog("HUD: Unloading UIElements");
	INDENT_LOG_DURING_SCOPE();
	ClearTextures();
	ClearElements();
}

//******************************************************************************
void CUIElementManager::ClearTextures( void )
{
	TTextureMap::iterator it = m_textures.begin();
	const TTextureMap::iterator end = m_textures.end();
	for(;it!=end;++it)
	{
		ITexture* pTexture = it->second;
		pTexture->Release();
	}

	stl::free_container(m_textures);
}

//******************************************************************************
void CUIElementManager::ClearElements()
{
	TElementsList::iterator it = m_elements.begin();
	TElementsList::iterator end = m_elements.end();
	while(it!=end)
	{
		SAFE_DELETE( (*it) );
		++it;
	}

	m_elements.clear();
	assert(!m_elements.size());
}


void CUIElementManager::LoadTextures( const string& filename )
{
	XmlNodeRef xmlUITextures = GetISystem()->LoadXmlFromFile( filename.c_str() );
	CRY_ASSERT_MESSAGE(xmlUITextures, string().Format("[HUD_Impl] Failed to load textures from '%s'!", filename.c_str()) );
	if(!xmlUITextures)
		return;

	CGameXmlParamReader xmlUITexturesReader(xmlUITextures);

	const int iTextures = xmlUITexturesReader.GetUnfilteredChildCount();

	for(int i = 0; i < iTextures; ++i)
	{
		const XmlNodeRef xmlTexNode = xmlUITexturesReader.GetFilteredChildAt(i);

		if( xmlTexNode )
		{
			const char * texName = xmlTexNode->getAttr("name");
			const char * texPath = xmlTexNode->getAttr("path");

			if(texName && texPath)
			{
				ITexture *texture = gEnv->pRenderer->EF_LoadTexture(texPath, FT_DONT_STREAM|FT_DONT_RESIZE);
				if(texture)
					m_textures[texName] = texture;
				else
					HUDWarning("Failed to load UITexture : %s / %s", texName, texPath);
			}
			else
				HUDWarning("UITexture not set up correctly : %s / %s", texName, texPath);
		}
	}
}

//******************************************************************************
XmlNodeRef CUIElementManager::LoadElementXML( const string& filename )
{
	XmlNodeRef xmlUI = GetISystem()->LoadXmlFromFile( filename.c_str() );

	if(!xmlUI)
	{
		HUDWarning("Warning: HUD File %s not found!", filename.c_str() );
	}

	return xmlUI;
}

//******************************************************************************
void CUIElementManager::LoadElements( const string& filename, std::vector<string> *elementsLoaded /* = NULL */ )
{
	XmlNodeRef xmlUI = LoadElementXML( filename );
	LoadElements(xmlUI, elementsLoaded );
}

//******************************************************************************
void CUIElementManager::LoadElements( const XmlNodeRef& xmlUI, std::vector<string> *elementsLoaded /* = NULL */ )
{
	CRY_ASSERT_MESSAGE( xmlUI, "UI2 : LoadElements() : Invalid XMLNode." );

	if( !xmlUI ) // failed xml should report in console (with line errors) and not cause a fatal crash, yet.
		return;

	CGameXmlParamReader xmlUIReader(xmlUI);

	const int iNumElements = xmlUIReader.GetUnfilteredChildCount();
	for(int i = 0; i < iNumElements; ++i)
	{
		const XmlNodeRef xmlElement = xmlUIReader.GetFilteredChildAt(i);
		if (xmlElement)
		{
			CUIElement *pElement = new CUIElement();
			pElement->Initialize(xmlElement, NULL);

			m_elements.push_back(pElement);
			if (elementsLoaded)
			{
				elementsLoaded->push_back(pElement->GetName());
			}
		}
	}
}

void CUIElementManager::Load( void )
{
	CryLog("HUD: Loading UIElements (HUD_Impl)");
	INDENT_LOG_DURING_SCOPE();

	// Load _ALL_ textures first.
	LoadTextures("Scripts/UI/UI2Textures.xml");
	if(gEnv->bMultiplayer)
	{
		LoadTextures("Scripts/UI/UI2Textures_cw2.xml");
	}

	// Then Load elements.
	LoadElements("Scripts/UI/UI2.xml");

}

//---------------------------------------------------
IHUDUIElement* CUIElementManager::FindElement(const char *pName) const
{
	TElementsList::const_iterator it = m_elements.begin();
	TElementsList::const_iterator end = m_elements.end();
	while(it!=end)
	{
		const char* currentElementName = (*it)->GetName();
		if (!stricmp(currentElementName, pName))
			return *it;
		++it;
	}

	return NULL;
}

//---------------------------------------------------
IHUDUIElement* CUIElementManager::FindSubElement(const char *pName)
{
	TElementsList::iterator it = m_elements.begin();
	TElementsList::iterator end = m_elements.end();
	while(it!=end)
	{
		const char* currentElementName = (*it)->GetName();
		if (!stricmp(currentElementName, pName))
			return *it;

		IHUDUIElement* searchElement = (*it)->GetSubElement(pName);
		if (searchElement)
			return searchElement;

		++it;
	}

	return NULL;
}


ITexture * CUIElementManager::GetTexture(const char * textureName) const
{
#if defined(USER_timf) || defined(USER_frankh)
	if (g_pGame->GetIGameFramework()->GetClientActor())
	{
		CryWatch("$4WARNING:$o Doing run-time look up of '%s' texture!", textureName);
	}
#endif

	TTextureMap::const_iterator it = m_textures.find(textureName);
	return (it != m_textures.end()) ? it->second : NULL;
}
