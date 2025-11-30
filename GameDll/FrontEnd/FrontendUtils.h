#ifndef ___FRONTEND_UTILS_H___
#define ___FRONTEND_UTILS_H___

#include "FlashFrontEndTypes.h"

struct IFlashPlayer;
struct SFlashVarValue;

namespace FrontEndUtils
{
	// Functions
	void AddButton( IFlashPlayer* pPlayer, const char* caption, const char* tooltip, const char* onPressAction, const SFlashVarValue& onPressParam, const bool disable, const char* onHighlightAction, const SFlashVarValue& onHighlightParam );
	void AddButtonAction( IFlashPlayer* pPlayer, const char* caption, const char* onPressAction, const SFlashVarValue& onPressParam );
	void AddLockedButton( IFlashPlayer* pPlayer, const char* title, const char* caption, const char* onPressAction, const SFlashVarValue& onPressParam, const char* onLockedAction, const SFlashVarValue& onLockedParam, const char* onHighlightAction, const SFlashVarValue& onHighlightParam );
	void AddFriendListButton( IFlashPlayer* pPlayer, const char* title, const char* caption, const char* onPressAction, const SFlashVarValue& onPressParam, const char* onHighlightAction, const SFlashVarValue& onHighlightParam, const bool online, const bool hasMessage );
	void AddAssessmentButton( IFlashPlayer* pPlayer, const char* caption, const char* tooltip, const char* onPressAction, const SFlashVarValue& onPressParam, const char* onHighlightAction, const SFlashVarValue& onHighlightParam, const uint32 assessmentLevel, const uint32 assessmentTotalLevel );
	void AddPCButton( IFlashPlayer* pPlayer, const char* typeName, const char* forcedPCPos, const char* caption, const char* tooltip, const char* onPressAction, const SFlashVarValue& onPressParam, const bool disable, const char* onHighlightAction, const SFlashVarValue& onHighlightParam );
	void AddNewButton( IFlashPlayer* pPlayer, const char* caption, const char* tooltip, const char* onPressAction, const SFlashVarValue& onPressParam, const bool disable, const char* onHighlightAction, const SFlashVarValue& onHighlightParam, bool isNew );
	int CountLevelsPerDifficulty(CPersistantStats* pStats, const EDifficulty difficulty);

	// Interactive msg related
	int DetermineInTextParseKeys(const TInteractiveMsgLocalizedStr& msg, SInteractiveMsgSpecialParseKeyData&	determinedSpecialParseKeyData);
	bool ReplaceActivationStr(TInteractiveMsgLocalizedStr& inOutStr, const int inputNum, const int activationMode);
	void ParseAndSetInteractiveText(const TInteractiveMsgLocalizedStr& msg, 
																	TInteractiveMsgLocalizedStr& parsedMsg, 
																	const SInteractiveMsgSpecialParseKeyData& specialParseKeyData, 
																	const EControlScheme controlScheme,
																	SInteractiveMsgFlashObjects& msgObjects);
	void CenterInteractiveText(SInteractiveMsgFlashObjects& msgObjects, const EControlScheme controlScheme);
	bool IsUseHoldAction(const char* pActionId);

	bool IsMovementKey(const EKeyId keyId);

	void ClearResources();

	// Interactive msg statics
	static CryFixedStringT<16>	s_dummyStr1;
	static CryFixedWStringT<16>	s_dummyStr2;
	static string								s_dummyStr3;
	static wstring							s_dummyStr4;

	// Other Statics
	static const char* s_levelNames[] =
	{
		"Jailbreak",
		"Fields",
		"Canyon",
		"Swamp",
		"River2",
		"Islands",
		"Cave"
	};
	static const int s_numLevels = sizeof(s_levelNames)/sizeof(char*);

	static const char* s_ISO639_1_LanguageCodes[] = 
	{
		"OM",	// (Afan) Oromo
		"AB",	// Abkhazian
		"AA",	// Afar
		"AF",	// Afrikaans
		"SQ",	// Albanian
		"AM",	// Amharic
		"AR",	// Arabic
		"HY",	// Armenian
		"AS",	// Assamese
		"AY",	// Aymara
		"AZ",	// Azerbaijani
		"BA",	// Bashkir
		"EU",	// Basque
		"BN",	// Bengali
		"DZ",	// Bhutani
		"BH",	// Bihari
		"BI",	// Bislama
		"BR",	// Breton
		"BG",	// Bulgarian
		"MY",	// Burmese
		"BE",	// Byelorussian
		"KM",	// Cambodian
		"CA",	// Catalan
		"ZH",	// Chinese
		"CO",	// Corsican
		"HR",	// Croatian
		"CS",	// Czech
		"DA",	// Danish
		"NL",	// Dutch
		"EN",	// English
		"EO",	// Esperanto
		"ET",	// Estonian
		"FO",	// Faeroese
		"FJ",	// Fiji
		"FI",	// Finnish
		"FR",	// French
		"FY",	// Frisian
		"GL",	// Galician
		"KA",	// Georgian
		"DE",	// German
		"EL",	// Greek
		"KL",	// Greenlandic
		"GN",	// Guarani
		"GU",	// Gujarati
		"HA",	// Hausa
		"HE",	// Hebrew (former iw)
		"HI",	// Hindi
		"HU",	// Hungarian
		"IS",	// Icelandic
		"ID",	// Indonesian (former in)
		"IA",	// Interlingua
		"IE",	// Interlingue
		"IK",	// Inupiak
		"IU",	// Inuktitut (Eskimo)
		"GA",	// Irish
		"IT",	// Italian
		"JA",	// Japanese
		"JW",	// Javanese
		"KN",	// Kannada
		"KS",	// Kashmiri
		"KK",	// Kazakh
		"RW",	// Kinyarwanda
		"KY",	// Kirghiz
		"RN",	// Kirundi
		"KO",	// Korean
		"KU",	// Kurdish
		"LO",	// Laothian
		"LA",	// Latin
		"LV",	// Latvian, Lettish
		"LN",	// Lingala
		"LT",	// Lithuanian
		"MK",	// Macedonian
		"MG",	// Malagasy
		"MS",	// Malay
		"ML",	// Malayalam
		"MT",	// Maltese
		"MI",	// Maori
		"MR",	// Marathi
		"MO",	// Moldavian
		"MN",	// Mongolian
		"NA",	// Nauru
		"NE",	// Nepali
		"NO",	// Norwegian
		"OC",	// Occitan
		"OR",	// Oriya
		"PS",	// Pashto, Pushto
		"FA",	// Persian
		"PL",	// Polish
		"PT",	// Portuguese
		"PA",	// Punjabi
		"QU",	// Quechua
		"RM",	// Rhaeto-Romance
		"RO",	// Romanian
		"RU",	// Russian
		"SM",	// Samoan
		"SG",	// Sangro
		"SA",	// Sanskrit
		"GD",	// Scots Gaelic
		"SR",	// Serbian
		"SH",	// Serbo-Croatian
		"ST",	// Sesotho
		"TN",	// Setswana
		"SN",	// Shona
		"SD",	// Sindhi
		"SI",	// Singhalese
		"SS",	// Siswati
		"SK",	// Slovak
		"SL",	// Slovenian
		"SO",	// Somali
		"ES",	// Spanish
		"SU",	// Sudanese
		"SW",	// Swahili
		"SV",	// Swedish
		"TL",	// Tagalog
		"TG",	// Tajik
		"TA",	// Tamil
		"TT",	// Tatar
		"TE",	// Tegulu
		"TH",	// Thai
		"BO",	// Tibetan
		"TI",	// Tigrinya
		"TO",	// Tonga
		"TS",	// Tsonga
		"TR",	// Turkish
		"TK",	// Turkmen
		"TW",	// Twi
		"UG",	// Uigur
		"UK",	// Ukrainian
		"UR",	// Urdu
		"UZ",	// Uzbek
		"VI",	// Vietnamese
		"VO",	// Volapuk
		"CY",	// Welch
		"WO",	// Wolof
		"XH",	// Xhosa
		"YI",	// Yiddish (former ji)
		"YO",	// Yoruba
		"ZA",	// Zhuang
		"ZU"	// Zulu
	};

	static const char* s_ISO3166_CountryCodes[] =
	{
		"AX",		// AALAND ISLANDS                                  
		"AF",		// AFGHANISTAN                                     
		"AL",		// ALBANIA                                         
		"DZ",		// ALGERIA                                         
		"AS",		// AMERICAN SAMOA                                  
		"AD",		// ANDORRA                                         
		"AO",		// ANGOLA                                          
		"AI",		// ANGUILLA                                        
		"AQ",		// ANTARCTICA                                      
		"AG",		// ANTIGUA AND BARBUDA                             
		"AR",		// ARGENTINA                                       
		"AM",		// ARMENIA                                           
		"AW",		// ARUBA                                           
		"AU",		// AUSTRALIA                                       
		"AT",		// AUSTRIA                                         
		"AZ",		// AZERBAIJAN                                        
		"BS",		// BAHAMAS                                         
		"BH",		// BAHRAIN                                         
		"BD",		// BANGLADESH                                      
		"BB",		// BARBADOS                                        
		"BY",		// BELARUS                                           
		"BE",		// BELGIUM                                         
		"BZ",		// BELIZE                                          
		"BJ",		// BENIN                                           
		"BM",		// BERMUDA                                         
		"BT",		// BHUTAN                                          
		"BO",		// BOLIVIA                                         
		"BA",		// BOSNIA AND HERZEGOWINA                          
		"BW",		// BOTSWANA                                        
		"BV",		// BOUVET ISLAND                                   
		"BR",		// BRAZIL                                          
		"IO",		// BRITISH INDIAN OCEAN TERRITORY                  
		"BN",		// BRUNEI DARUSSALAM                               
		"BG",		// BULGARIA                                        
		"BF",		// BURKINA FASO                                    
		"BI",		// BURUNDI                                         
		"KH",		// CAMBODIA                                        
		"CM",		// CAMEROON                                        
		"CA",		// CANADA                                          
		"CV",		// CAPE VERDE                                      
		"KY",		// CAYMAN ISLANDS                                  
		"CF",		// CENTRAL AFRICAN REPUBLIC                        
		"TD",		// CHAD                                            
		"CL",		// CHILE                                           
		"CN",		// CHINA                                           
		"CX",		// CHRISTMAS ISLAND                                
		"CC",		// COCOS (KEELING) ISLANDS                         
		"CO",		// COLOMBIA                                        
		"KM",		// COMOROS                                         
		"CD",		// CONGO, Democratic Republic of (was Zaire)       
		"CG",		// CONGO, Republic of                              
		"CK",		// COOK ISLANDS                                    
		"CR",		// COSTA RICA                                      
		"CI",		// COTE D'IVOIRE                                   
		"HR",		// CROATIA (local name: Hrvatska)                        
		"CU",		// CUBA                                            
		"CY",		// CYPRUS                                          
		"CZ",		// CZECH REPUBLIC                                    
		"DK",		// DENMARK                                         
		"DJ",		// DJIBOUTI                                        
		"DM",		// DOMINICA                                        
		"DO",		// DOMINICAN REPUBLIC                              
		"EC",		// ECUADOR                                         
		"EG",		// EGYPT                                           
		"SV",		// EL SALVADOR                                     
		"GQ",		// EQUATORIAL GUINEA                               
		"ER",		// ERITREA                                         
		"EE",		// ESTONIA                                           
		"ET",		// ETHIOPIA                                        
		"FK",		// FALKLAND ISLANDS (MALVINAS)                     
		"FO",		// FAROE ISLANDS                                   
		"FJ",		// FIJI                                            
		"FI",		// FINLAND                                         
		"FR",		// FRANCE                                          
		"GF",		// FRENCH GUIANA                                   
		"PF",		// FRENCH POLYNESIA                                
		"TF",		// FRENCH SOUTHERN TERRITORIES                     
		"GA",		// GABON                                           
		"GM",		// GAMBIA                                          
		"GE",		// GEORGIA                                           
		"DE",		// GERMANY                                         
		"GH",		// GHANA                                           
		"GI",		// GIBRALTAR                                       
		"GR",		// GREECE                                          
		"GL",		// GREENLAND                                       
		"GD",		// GRENADA                                         
		"GP",		// GUADELOUPE                                      
		"GU",		// GUAM                                            
		"GT",		// GUATEMALA                                       
		"GN",		// GUINEA                                          
		"GW",		// GUINEA-BISSAU                                   
		"GY",		// GUYANA                                          
		"HT",		// HAITI                                           
		"HM",		// HEARD AND MC DONALD ISLANDS                     
		"HN",		// HONDURAS                                        
		"HK",		// HONG KONG                                       
		"HU",		// HUNGARY                                         
		"IS",		// ICELAND                                         
		"IN",		// INDIA                                           
		"ID",		// INDONESIA                                       
		"IR",		// IRAN (ISLAMIC REPUBLIC OF)                      
		"IQ",		// IRAQ                                            
		"IE",		// IRELAND                                         
		"IL",		// ISRAEL                                          
		"IT",		// ITALY                                           
		"JM",		// JAMAICA                                         
		"JP",		// JAPAN                                           
		"JO",		// JORDAN                                          
		"KZ",		// KAZAKHSTAN                                        
		"KE",		// KENYA                                           
		"KI",		// KIRIBATI                                        
		"KP",		// KOREA, DEMOCRATIC PEOPLE'S REPUBLIC OF          
		"KR",		// KOREA, REPUBLIC OF                              
		"KW",		// KUWAIT                                          
		"KG",		// KYRGYZSTAN                                        
		"LA",		// LAO PEOPLE'S DEMOCRATIC REPUBLIC                
		"LV",		// LATVIA                                            
		"LB",		// LEBANON                                         
		"LS",		// LESOTHO                                         
		"LR",		// LIBERIA                                         
		"LY",		// LIBYAN ARAB JAMAHIRIYA                          
		"LI",		// LIECHTENSTEIN                                   
		"LT",		// LITHUANIA                                         
		"LU",		// LUXEMBOURG                                      
		"MO",		// MACAU                                           
		"MK",		// MACEDONIA, THE FORMER YUGOSLAV REPUBLIC OF       
		"MG",		// MADAGASCAR                                      
		"MW",		// MALAWI                                          
		"MY",		// MALAYSIA                                        
		"MV",		// MALDIVES                                        
		"ML",		// MALI                                            
		"MT",		// MALTA                                           
		"MH",		// MARSHALL ISLANDS                                
		"MQ",		// MARTINIQUE                                      
		"MR",		// MAURITANIA                                      
		"MU",		// MAURITIUS                                       
		"YT",		// MAYOTTE                                           
		"MX", 		// MEXICO                                          
		"FM",		// MICRONESIA, FEDERATED STATES OF                 
		"MD",		// MOLDOVA, REPUBLIC OF                              
		"MC",		// MONACO                                          
		"MN",		// MONGOLIA                                        
		"MS",		// MONTSERRAT                                      
		"MA",		// MOROCCO                                         
		"MZ",		// MOZAMBIQUE                                      
		"MM",		// MYANMAR                                         
		"NA",		// NAMIBIA                                         
		"NR",		// NAURU                                           
		"NP",		// NEPAL                                           
		"NL",		// NETHERLANDS                                     
		"AN",		// NETHERLANDS ANTILLES                            
		"NC",		// NEW CALEDONIA                                   
		"NZ",		// NEW ZEALAND                                     
		"NI",		// NICARAGUA                                       
		"NE",		// NIGER                                           
		"NG",		// NIGERIA                                         
		"NU",		// NIUE                                            
		"NF",		// NORFOLK ISLAND                                  
		"MP",		// NORTHERN MARIANA ISLANDS                        
		"NO",		// NORWAY                                          
		"OM",		// OMAN                                            
		"PK",		// PAKISTAN                                        
		"PW",		// PALAU                                           
		"PS",		// PALESTINIAN TERRITORY, Occupied                 
		"PA",		// PANAMA                                          
		"PG",		// PAPUA NEW GUINEA                                
		"PY",		// PARAGUAY                                        
		"PE",		// PERU                                            
		"PH",		// PHILIPPINES                                     
		"PN",		// PITCAIRN                                        
		"PL",		// POLAND                                          
		"PT",		// PORTUGAL                                        
		"PR",		// PUERTO RICO                                     
		"QA",		// QATAR                                           
		"RE",		// REUNION                                         
		"RO",		// ROMANIA                                         
		"RU",		// RUSSIAN FEDERATION                              
		"RW",		// RWANDA                                          
		"SH",		// SAINT HELENA                                    
		"KN",		// SAINT KITTS AND NEVIS                           
		"LC",		// SAINT LUCIA                                     
		"PM",		// SAINT PIERRE AND MIQUELON                       
		"VC",		// SAINT VINCENT AND THE GRENADINES                
		"WS",		// SAMOA                                           
		"SM",		// SAN MARINO                                      
		"ST",		// SAO TOME AND PRINCIPE                           
		"SA",		// SAUDI ARABIA                                    
		"SN",		// SENEGAL                                         
		"CS",		// SERBIA AND MONTENEGRO                           
		"SC",		// SEYCHELLES                                      
		"SL",		// SIERRA LEONE                                    
		"SG",		// SINGAPORE                                       
		"SK",		// SLOVAKIA                                          
		"SI",		// SLOVENIA                                          
		"SB",		// SOLOMON ISLANDS                                 
		"SO",		// SOMALIA                                         
		"ZA",		// SOUTH AFRICA                                    
		"GS",		// SOUTH GEORGIA AND THE SOUTH SANDWICH ISLANDS    
		"ES",		// SPAIN                                           
		"LK",		// SRI LANKA                                       
		"SD",		// SUDAN                                           
		"SR",		// SURINAME                                        
		"SJ",		// SVALBARD AND JAN MAYEN ISLANDS                  
		"SZ",		// SWAZILAND                                       
		"SE",		// SWEDEN                                          
		"CH",		// SWITZERLAND                                     
		"SY",		// SYRIAN ARAB REPUBLIC                            
		"TW",		// TAIWAN                                          
		"TJ",		// TAJIKISTAN                                        
		"TZ",		// TANZANIA, UNITED REPUBLIC OF                    
		"TH",		// THAILAND                                        
		"TL",		// TIMOR-LESTE                                     
		"TG",		// TOGO                                            
		"TK",		// TOKELAU                                         
		"TO",		// TONGA                                           
		"TT",		// TRINIDAD AND TOBAGO                             
		"TN",		// TUNISIA                                         
		"TR",		// TURKEY                                          
		"TM",		// TURKMENISTAN                                      
		"TC",		// TURKS AND CAICOS ISLANDS                        
		"TV",		// TUVALU                                          
		"UG",		// UGANDA                                          
		"UA",		// UKRAINE                                         
		"AE",		// UNITED ARAB EMIRATES                            
		"GB",		// UNITED KINGDOM                                  
		"US",		// UNITED STATES                                   
		"UM",		// UNITED STATES MINOR OUTLYING ISLANDS            
		"UY",		// URUGUAY                                         
		"UZ",		// UZBEKISTAN                                        
		"VU",		// VANUATU                                         
		"VA",		// VATICAN CITY STATE (HOLY SEE)                   
		"VE",		// VENEZUELA                                       
		"VN",		// VIET NAM                                        
		"VG",		// VIRGIN ISLANDS (BRITISH)                        
		"VI",		// VIRGIN ISLANDS (U.S.)                           
		"WF",		// WALLIS AND FUTUNA ISLANDS                       
		"EH",		// WESTERN SAHARA                                  
		"YE",		// YEMEN                                           
		"ZM",		// ZAMBIA                                          
		"ZW",		// ZIMBABWE                                        
	};
};

#endif // ___FRONTEND_UTILS_H___
