#ifndef __UIELEMENTMANAGER_H__
#define __UIELEMENTMANAGER_H__

#define UI_TEXTUREPATHLEN 64

struct IHUDUIElement;

class CUIElementManager
{
private :
	typedef std::map<CryFixedStringT<UI_TEXTUREPATHLEN>, ITexture*> TTextureMap;
	typedef std::list<IHUDUIElement*> TElementsList;
public :
	CUIElementManager();
	~CUIElementManager();

	void Clear( void );

	XmlNodeRef LoadElementXML( const string& filename );
	void LoadTextures( const string& filename ); // load from disk
	void LoadElements( const string& filename, std::vector<string> *elementsLoaded = NULL ); // load from disk or cache
	void LoadElements( const XmlNodeRef& xmlUI , std::vector<string> *elementsLoaded = NULL );
	void Load( void );

	IHUDUIElement*        FindElement(const char *pName) const;
	IHUDUIElement*        FindSubElement(const char *pName);
	ITexture*          GetTexture(const char * textureName) const;

	void GetMemoryUsage(ICrySizer *pSizer) const
	{	
		pSizer->AddObject(this, sizeof(*this));
		pSizer->AddObject(m_textures);
		pSizer->AddContainer(m_elements);
	}
private :

	void ClearTextures( void );
	void ClearElements();

private :
	TTextureMap m_textures; 
	TElementsList m_elements;
};


#endif //__UIELEMENTMANAGER_H__