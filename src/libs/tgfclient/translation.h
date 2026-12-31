#ifndef TRANSLATION_H
#define TRANSLATION_H

#include <string>

#include "tgfclient_api.h"
#include "guimenu.h"

/* Code of the language of the player, or of the system if none was chosen : "fra", ""... */
TGFCLIENT_API std::string GfuiLanguage();

/* A text of the program, in the language of the player */
TGFCLIENT_API const char *GfuiTranslate(const char *english);

TGFCLIENT_API const char *GfuiGetTranslatedText(void *hparm,
                                                const char *pszPath,
                                                const char *pszKey = GFMNU_ATTR_TEXT,
                                                const char *pszDefault = "");

TGFCLIENT_API void gfuiInitLanguage();
TGFCLIENT_API void gfuiShutdownLanguage();

#endif
