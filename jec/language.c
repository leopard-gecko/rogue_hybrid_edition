#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#endif
#include "language.h"

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

int jrogue_lang_is_japanese = DEFAULT_JAPANESE;

static int
lang_is_ja(const char *lang)
{
    return lang != NULL && (lang[0] == 'j' || lang[0] == 'J')
	&& (lang[1] == 'a' || lang[1] == 'A');
}

static int
lang_is_en(const char *lang)
{
    return lang != NULL && (lang[0] == 'e' || lang[0] == 'E')
	&& (lang[1] == 'n' || lang[1] == 'N');
}

static int
lang_is_auto(const char *lang)
{
    return lang != NULL && (lang[0] == 'a' || lang[0] == 'A')
	&& (lang[1] == 'u' || lang[1] == 'U')
	&& (lang[2] == 't' || lang[2] == 'T')
	&& (lang[3] == 'o' || lang[3] == 'O');
}

static void
jrogue_detect_locale_language(void)
{
    const char *lang;

#ifdef _WIN32
    jrogue_lang_is_japanese =
        PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_JAPANESE;
    return;
#endif
    lang = getenv("LC_ALL");
    if (lang == NULL || *lang == '\0')
	lang = getenv("LC_MESSAGES");
    if (lang == NULL || *lang == '\0')
	lang = getenv("LANG");

    jrogue_lang_is_japanese = lang_is_ja(lang) ? TRUE : FALSE;
}

void
jrogue_detect_language(void)
{
#if DEFAULT_LANGUAGE == 1
    jrogue_lang_is_japanese = TRUE;
#elif DEFAULT_LANGUAGE == 2
    jrogue_lang_is_japanese = FALSE;
#else
    jrogue_detect_locale_language();
#endif
}

const char *
jrogue_str(const char *ja, const char *en)
{
    return jrogue_lang_is_japanese ? ja : en;
}

int
jrogue_chr(int ja, int en)
{
    return jrogue_lang_is_japanese ? ja : en;
}

const char *
jrogue_language_code(void)
{
    return jrogue_lang_is_japanese ? "ja" : "en";
}

int
jrogue_set_language(const char *lang)
{
    if (lang_is_ja(lang))
    {
	jrogue_lang_is_japanese = TRUE;
	return TRUE;
    }
    if (lang_is_en(lang))
    {
	jrogue_lang_is_japanese = FALSE;
	return TRUE;
    }
    if (lang_is_auto(lang))
    {
	jrogue_detect_locale_language();
	return TRUE;
    }
    return FALSE;
}
