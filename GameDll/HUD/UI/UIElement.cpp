/************************************************************************/
/* UI element tree for Component HUD, Jan Müller, 2009									*/
/************************************************************************/

#include "StdAfx.h"

#include "HUD/HUD.h"
#include "HUD/UI/UIElement.h"
#include "HUD/UI/UIElementFactory.h"

#include "StringUtils.h"
#include "PerkDbgDisplay.h"
#include "Graphics/2DRenderUtils.h"

#include <GameXmlParamReader.h>

const static float TEXTURE_FADEOUT_TIME = 4.0f;

AUTOENUM_BUILDNAMEARRAY(CUIElement::s_drawnElementBitfieldNames, UIElementItemList);

#if defined(_RELEASE)
	#define OUTPUT_EXTRA_WARNINGS	0
#elif defined(USER_frankh)
	#define OUTPUT_EXTRA_WARNINGS	1
#else
	#define OUTPUT_EXTRA_WARNINGS	0
#endif

//----------------------------------------------------------------------------
//----------------------------------------------------------------------------

CUIElement::CUIElement( )
: m_parent(NULL)
, textColor(1.0f,1.0f,1.0f,1.0f)
{
	InitializeMemberData( );
}

CUIElement::~CUIElement()
{
	ClearSubElements();
}

void CUIElement::InitializeMemberData( void )
{
	m_posX   = 0.0f;
	m_posY   = 0.0f;
	m_width  = 0.0f;
	m_height = 0.0f;
	m_flags  = 0;

	m_layoutType = eSLO_ScaleMethod_WithY;
}

void CUIElement::Initialize( const XmlNodeRef params, IHUDUIElement *parent )
{
	const char * xmlName = params->getAttr("name");
	
	CRY_ASSERT(xmlName);
	m_name = xmlName;

	const char * scalemethod = params->getAttr("scalemethod");
	if((scalemethod != NULL) && scalemethod[0])
	{
		if( !stricmp( scalemethod, "noscale" ) )
		{
			m_layoutType = eSLO_DoNotAdaptToSafeArea|eSLO_ScaleMethod_None;
		}
		else
		{
			CRY_ASSERT_MESSAGE( 0, string().Format("[HUD_Impl] Unkown scale method for element '%s'", GetName() ) );
		}
	}
	else
	{
// 		if(m_parent)
// 		{
// 			m_layoutType = m_parent->m_layoutType;
// 		}
// 		else
		{
			m_layoutType = eSLO_Default;
		}
	}

	//HudLog( 1, "CUIElement::Initialize - reading element '%s'", m_name.c_str() );

	m_posX = 0.0f;
	m_posY = 0.0f;
	m_width  = (float)g_pGame->GetHUD()->GetLayoutManager()->GetVirtualWidth();
	m_height = (float)g_pGame->GetHUD()->GetLayoutManager()->GetVirtualHeight();

	
	CGameXmlParamReader paramsReader(params);

	const XmlNodeRef xmlPos = paramsReader.FindFilteredChild("Position");
	if(xmlPos)
	{
		xmlPos->getAttr("x", m_posX);
		xmlPos->getAttr("y", m_posY);
	}

	const XmlNodeRef xmlSize = paramsReader.FindFilteredChild("Size");
	if(xmlSize)
	{
		xmlSize->getAttr("x", m_width);
		xmlSize->getAttr("y", m_height);
	}


/*
	if(parent)
	{
		posX += parent->GetPosX();
		posY += parent->GetPosY();
	}
*/
	XmlNodeRef  xmlColor = paramsReader.FindFilteredChild("TextColor");
	if(xmlColor)
	{
		m_useTextColor = true;

		xmlColor->getAttr("r", textColor.r);
		xmlColor->getAttr("g", textColor.g);
		xmlColor->getAttr("b", textColor.b);
		if (!xmlColor->getAttr("a", textColor.a))
		{
			textColor.a = 1.f;
		}
	}
	else 
	{
		m_useTextColor = false;
	}

	xmlColor = NULL;
	xmlColor = paramsReader.FindFilteredChild("TintColor");
	if(xmlColor)
	{
		m_useTintColor = true;

		xmlColor->getAttr("r", tintColor.r);
		xmlColor->getAttr("g", tintColor.g);
		xmlColor->getAttr("b", tintColor.b);
		if (!xmlColor->getAttr("a", tintColor.a))
		{
			tintColor.a = 1.f;
		}
	}
	else 
	{
		m_useTintColor = false;
	}

	const int iChildren = paramsReader.GetUnfilteredChildCount();
	for(int i = 0; i < iChildren; ++i)
	{
		const XmlNodeRef child = paramsReader.GetFilteredChildAt(i);

		IF_UNLIKELY( child == NULL )
		{
			continue;
		}

		const char* tagText = child->getTag();
		IHUDUIElement* subElement = ElementFactory::GetClassInstance(tagText);

		if( !subElement )
			continue;

		subElement->Initialize(child, this);
		m_subElements.push_back(subElement);
		//CryLog("Creating element of type %d from '%s' name='%s'", eType, tagText, child->GetAttribute("name"));
	}
}

void CUIElement::Update( float frameTime )
{
	int numElements = m_subElements.size();
	for(int e = 0; e < numElements; ++e)
		m_subElements[e]->Update(frameTime);
}
 
void CUIElement::Draw( void ) const
{
	if( m_flags & eSEF_NORENDER )
	{
		return;
	}

	// Get current layout state.
	C2DRenderUtils* pRenderUtils = g_pGame->GetHUD()->Get2DRenderUtils();
	ScreenLayoutManager* pLayoutManager = g_pGame->GetHUD()->GetLayoutManager();


	pLayoutManager->SetState(m_layoutType);

	SubElementList::const_iterator it = m_subElements.begin();
	SubElementList::const_iterator end = m_subElements.end();
	for(; it != end; ++it )
	{
		(*it)->Draw();
	}

	return;
}

const char*	CUIElement::GetName() const 
{ 
	return m_name.c_str(); 
}

const float	CUIElement::GetPosX() const 
{ 
	return m_posX; 
}

const float	CUIElement::GetPosY() const 
{ 
	return m_posY; 
}

const float	CUIElement::GetWidth() const 
{ 
	return m_width; 
}

const float	CUIElement::GetHeight() const 
{ 
	return m_height; 
}

void CUIElement::SetPos(float newX, float newY)
{
	m_posX = newX;
	m_posY = newY;
}

void CUIElement::SetSize(float newWidth, float newHeight)
{
	m_width = newWidth;
	m_height = newHeight;
}

/*void CUIElement::Hide( bool hide )
{
	if( hide )
	{
		m_flags |= eSEF_NORENDER;
	}
	else
	{
		m_flags &= ~eSEF_NORENDER;
	}
	return;
}*/

void CUIElement::ClearSubElements()
{

	SubElementList::iterator it = m_subElements.begin();
	SubElementList::iterator end = m_subElements.end();
	while(it!=end)
	{
		SAFE_DELETE( *it );
		++it;
	}

	m_subElements.clear();
	assert(!m_subElements.size());
}

//const CSubUIElement* CUIElement::GetSubElement( const char *name ) const
IHUDUIElement* CUIElement::GetSubElement( const char *name )
{
	//SubElementList::const_iterator it = m_subElements.begin();
	//SubElementList::const_iterator end = m_subElements.end();

	SubElementList::iterator it = m_subElements.begin();
	SubElementList::iterator end = m_subElements.end();

	while(it != end)
	{
		if(!stricmp((*it)->GetName(), name))
		{
			return *it;
		}

		//const IUIElement *pElement = (*it)->GetSubElement(name);
		IHUDUIElement *pElement = (*it)->GetSubElement(name);
		if( pElement )
		{
			return pElement;
		}

		++it;
	}

	return NULL;
}

IHUDUIElement* CUIElement::GetSubElement( const uint32 index )
{
	if (m_subElements.size() > index)
	{
		return m_subElements[index];
	}
	return NULL;
}
