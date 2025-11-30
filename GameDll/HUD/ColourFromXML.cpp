#include "StdAfx.h"
#include "ColourFromXML.h"

CColourFromXml::CColourFromXml()
{
	r = g = b = a = 1.f;
}

void CColourFromXml::Read(const XmlNodeRef xmlNode)
{
	if (xmlNode)
	{
		xmlNode->getAttr("r", r);
		xmlNode->getAttr("g", g);
		xmlNode->getAttr("b", b);
		xmlNode->getAttr("a", a);
	}
}
