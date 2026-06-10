#ifndef LOCALIZATION_H
#define LOCALIZATION_H

#include <map>

#include <wx/string.h>

/* ========================================================================= */
/* ============================== Localization ============================= */
/* ========================================================================= */
/* Singleton that owns UI string translations keyed by Language and
   STRING_ID. Call Init() once at application startup, then use GetString()
   anywhere a user-facing label is needed. */

enum class Language
{
	English
	/* future: French, ... */
};

enum class STRING_ID
{
	STR_FILES_PANEL_TITLE,
	STR_FILES_PANEL_PREV,
	STR_FILES_PANEL_NEXT,
	STR_FILES_PANEL_PAGE_PLACEHOLDER
};

class Localization
{
public:
	static Localization& instance();

	Localization(const Localization&)            = delete;
	Localization& operator=(const Localization&) = delete;
	Localization(Localization&&)                 = delete;
	Localization& operator=(Localization&&)      = delete;

	void Init();

	wxString GetString(STRING_ID kStringId) const;

	std::map<STRING_ID, wxString> LoadTranslationFile(const wxString& sFilePath);

private:
	Localization();

	std::map<Language, std::map<STRING_ID, wxString>> m_Translations;
	Language                                          m_kCurrentLanguage;
};

#endif
