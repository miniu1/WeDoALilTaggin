#include "Localization.h"

Localization& Localization::instance()
{
	static Localization s;
	return s;
}

Localization::Localization()
	: m_kCurrentLanguage(Language::English)
{
}

void Localization::Init()
{
	m_kCurrentLanguage = Language::English;
	m_Translations[Language::English] = LoadTranslationFile(wxT("English.txt"));
}

std::map<STRING_ID, wxString> Localization::LoadTranslationFile(const wxString& sFilePath)
{
	(void)sFilePath;

	/* File format is undecided; for now populate a hardcoded English
	   dictionary. When a format is chosen, parse sFilePath here. */
	std::map<STRING_ID, wxString> translations;

	translations[STRING_ID::STR_FILES_PANEL_TITLE]             = wxT("Files");
	translations[STRING_ID::STR_FILES_PANEL_PREV]              = wxT("Prev");
	translations[STRING_ID::STR_FILES_PANEL_NEXT]              = wxT("Next");
	translations[STRING_ID::STR_FILES_PANEL_PAGE_PLACEHOLDER]  = wxT("-");

	return translations;
}

wxString Localization::GetString(STRING_ID kStringId) const
{
	const std::map<Language, std::map<STRING_ID, wxString>>::const_iterator langIt =
		m_Translations.find(m_kCurrentLanguage);
	if (langIt == m_Translations.end())
	{
		return wxString::Format(wxT("<str %d>"), static_cast<int>(kStringId));
	}

	const std::map<STRING_ID, wxString>::const_iterator strIt =
		langIt->second.find(kStringId);
	if (strIt == langIt->second.end())
	{
		return wxString::Format(wxT("<str %d>"), static_cast<int>(kStringId));
	}

	return strIt->second;
}
