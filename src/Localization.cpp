#include "Localization.h"

#include <wx/fileconf.h>

namespace {

const wxChar* const LOCALIZATION_CONFIG_PATH  = wxT("settings.ini");
const wxChar* const LOCALIZATION_CONFIG_GROUP = wxT("localization");
const wxChar* const LOCALIZATION_CONFIG_KEY   = wxT("language");

std::map<STRING_ID, wxString> BuildKoreanTranslations()
{
	std::map<STRING_ID, wxString> translations;

	/* ----- Shared kind labels ----- */
	translations[STRING_ID::STR_KIND_TAG]       = wxT("\ud0dc\uadf8");
	translations[STRING_ID::STR_KIND_ATTRIBUTE]  = wxT("\uc18d\uc131");
	translations[STRING_ID::STR_KIND_ENTITY]     = wxT("\uc5d4\ud2f0\ud2f0");
	translations[STRING_ID::STR_KIND_FILE]       = wxT("\ud30c\uc77c");

	/* ----- App frame / menus ----- */
	translations[STRING_ID::STR_APP_TITLE]               = wxT("Taggin");
	translations[STRING_ID::STR_STATUS_DEFAULT]          = wxT("\ud0dc\uae45\uc744 \uc870\uae08 \ud574\ubd05\uc2dc\ub2e4");
	translations[STRING_ID::STR_STATUS_UNDO]             = wxT("\uc2e4\ud589 \ucde8\uc18c");
	translations[STRING_ID::STR_STATUS_REDO]             = wxT("\ub2e4\uc2dc \uc2e4\ud589");
	translations[STRING_ID::STR_SEARCH_TOGGLE_TOOLTIP]   = wxT("\uac80\uc0c9");
	translations[STRING_ID::STR_ABOUT_MESSAGE]           = wxT("\uc5ec\uae30\uc11c \ud0dc\uae45\uc744 \uc870\uae08 \ud569\ub2c8\ub2e4");
	translations[STRING_ID::STR_ABOUT_TITLE]             = wxT("Taggin \uc815\ubcf4");
	translations[STRING_ID::STR_ADD_FILE_DIALOG_TITLE]   = wxT("\ud30c\uc77c \ucd94\uac00");
	translations[STRING_ID::STR_MENU_FILE]               = wxT("\ud30c\uc77c(&F)");
	translations[STRING_ID::STR_MENU_EDIT]               = wxT("\ud3b8\uc9d1(&E)");
	translations[STRING_ID::STR_MENU_VIEW]               = wxT("\ubcf4\uae30(&V)");
	translations[STRING_ID::STR_MENU_TRAIN]              = wxT("\ud559\uc2b5(&T)");
	translations[STRING_ID::STR_MENU_HELP]               = wxT("\ub3c4\uc6c0\ub9d0(&H)");
	translations[STRING_ID::STR_MENU_ADD_FILE]           = wxT("\ud30c\uc77c \ucd94\uac00(&A)");
	translations[STRING_ID::STR_MENU_UNDO]               = wxT("\uc2e4\ud589 \ucde8\uc18c(&U)\tCtrl+Z");
	translations[STRING_ID::STR_MENU_REDO]               = wxT("\ub2e4\uc2dc \uc2e4\ud589(&R)\tCtrl+Y");
	translations[STRING_ID::STR_MENU_CATALOG]            = wxT("\uce74\ud0c8\ub85c\uadf8(&C)");
	translations[STRING_ID::STR_MENU_LIBRARY]            = wxT("\ub77c\uc774\ube0c\ub7ec\ub9ac(&L)\tCtrl+L");
	translations[STRING_ID::STR_MENU_SETTINGS]           = wxT("\uc124\uc815(&S)");
	translations[STRING_ID::STR_MENU_DARK_MODE]          = wxT("\ub2e4\ud06c \ubaa8\ub4dc(&D)");
	translations[STRING_ID::STR_MENU_TRAIN_DEEPDANBOORU] = wxT("DeepDanbooru \ud559\uc2b5(&T)");

	/* ----- Settings view ----- */
	translations[STRING_ID::STR_SETTINGS_TITLE]             = wxT("\uc124\uc815");
	translations[STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE] = wxT("\uc5b8\uc5b4");
	translations[STRING_ID::STR_SETTINGS_LANGUAGE_LABEL]    = wxT("\uc5b8\uc5b4:");
	translations[STRING_ID::STR_SETTINGS_RESTART_NOTE]      =
		wxT("\uc5b8\uc5b4 \ubcc0\uacbd\uc740 \uc560\ud50c\ub9ac\ucf00\uc774\uc158\uc744 \ub2e4\uc2dc \uc2dc\uc791\ud55c \ud6c4 \uc801\uc6a9\ub429\ub2c8\ub2e4.");
	translations[STRING_ID::STR_LANG_ENGLISH]               = wxT("English");
	translations[STRING_ID::STR_LANG_KOREAN]                = wxT("\ud55c\uad6d\uc5b4");

	/* ----- FilesPanel ----- */
	translations[STRING_ID::STR_FILES_PANEL_TITLE]             = wxT("\ud30c\uc77c");
	translations[STRING_ID::STR_FILES_PANEL_PREV]              = wxT("\uc774\uc804");
	translations[STRING_ID::STR_FILES_PANEL_NEXT]              = wxT("\ub2e4\uc74c");
	translations[STRING_ID::STR_FILES_PANEL_PAGE_PLACEHOLDER]  = wxT("-");
	translations[STRING_ID::STR_FILTER_ICON_TOOLTIP]           = wxT("\ud544\ud130");

	/* ----- File info sub-panels ----- */
	translations[STRING_ID::STR_FILE_TAGS_PANEL_TITLE]      = wxT("\ud0dc\uadf8");
	translations[STRING_ID::STR_FILE_ATTRS_PANEL_TITLE]     = wxT("\uc18d\uc131");
	translations[STRING_ID::STR_FILE_ENTITIES_PANEL_TITLE]  = wxT("\uc5d4\ud2f0\ud2f0");
	translations[STRING_ID::STR_FILE_INFO_ENTER_TAG_PROMPT] = wxT("\ud0dc\uadf8 \uc785\ub825");

	/* ----- Entity creation dialog ----- */
	translations[STRING_ID::STR_ENTITY_CREATION_TITLE]             = wxT("\uc5d4\ud2f0\ud2f0 \ub9cc\ub4e4\uae30");
	translations[STRING_ID::STR_ENTITY_CREATION_NAME_LABEL]        = wxT("\uc5d4\ud2f0\ud2f0 \uc774\ub984 \uc785\ub825:");
	translations[STRING_ID::STR_ENTITY_CREATION_TAGS_LABEL]        = wxT("\ud0dc\uadf8");
	translations[STRING_ID::STR_ENTITY_CREATION_TAGS_PLACEHOLDER]  = wxT("\uc5ec\uae30\uc5d0 \ud0dc\uadf8 \uc785\ub825");
	translations[STRING_ID::STR_ENTITY_CREATION_ATTRS_LABEL]       = wxT("\uc18d\uc131");
	translations[STRING_ID::STR_ENTITY_CREATION_CREATE_ATTR]       = wxT("\uc18d\uc131 \ub9cc\ub4e4\uae30");

	/* ----- TagCreationForm ----- */
	translations[STRING_ID::STR_TAG_CREATION_TITLE]          = wxT("\ud0dc\uadf8 \ub9cc\ub4e4\uae30");
	translations[STRING_ID::STR_TAG_CREATION_ENTER_NEW_TAG]  = wxT("\uc0c8 \ud0dc\uadf8 \uc785\ub825:");
	translations[STRING_ID::STR_TAG_CREATION_SUGGESTED_TAGS] = wxT("\ucd94\ucc9c \ud0dc\uadf8");
	translations[STRING_ID::STR_TAG_CREATION_INTERROGATE]    = wxT("\ubd84\uc11d");
	translations[STRING_ID::STR_TAG_CREATION_ADD_TAG]        = wxT("\ud0dc\uadf8 \ucd94\uac00 [->]");
	translations[STRING_ID::STR_TAG_CREATION_REMOVE_TAG]     = wxT("\ud0dc\uadf8 \uc81c\uac70 [X]");
	translations[STRING_ID::STR_TAG_CREATION_EDIT_TAG]       = wxT("\ud0dc\uadf8 \ud3b8\uc9d1");
	translations[STRING_ID::STR_TAG_CREATION_ADD_ALL]        = wxT("\ubaa8\ub450 \ucd94\uac00");
	translations[STRING_ID::STR_TAG_CREATION_FILE_TAGS]      = wxT("\ud30c\uc77c \ud0dc\uadf8");

	/* ----- AttributeCreationForm ----- */
	translations[STRING_ID::STR_ATTR_CREATION_TITLE]            = wxT("\uc18d\uc131 \ub9cc\ub4e4\uae30");
	translations[STRING_ID::STR_ATTR_CREATION_NAME_PLACEHOLDER] = wxT("\uc18d\uc131 \uc774\ub984 \uc785\ub825...");

	/* ----- Details views ----- */
	translations[STRING_ID::STR_DETAILS_MODIFY]           = wxT("\uc218\uc815");
	translations[STRING_ID::STR_DETAILS_DELETE]           = wxT("\uc0ad\uc81c");
	translations[STRING_ID::STR_TAG_DETAILS_LABEL_PREFIX] = wxT("\ud0dc\uadf8: ");
	translations[STRING_ID::STR_DETAIL_SECTION_TAGS]        = wxT("\ud0dc\uadf8");
	translations[STRING_ID::STR_DETAIL_SECTION_ATTRIBUTES]  = wxT("\uc18d\uc131");
	translations[STRING_ID::STR_DETAIL_SECTION_ENTITIES]    = wxT("\uc5d4\ud2f0\ud2f0");
	translations[STRING_ID::STR_DETAIL_SECTION_SUBENTITIES] = wxT("\ud558\uc704 \uc5d4\ud2f0\ud2f0");
	translations[STRING_ID::STR_DETAIL_SECTION_USED_BY]     = wxT("\uc0ac\uc6a9\ucc98");
	translations[STRING_ID::STR_DETAIL_PATH_LABEL]          = wxT("\uacbd\ub85c: ");
	translations[STRING_ID::STR_DETAIL_ID_LABEL]            = wxT("ID: ");
	translations[STRING_ID::STR_DETAIL_NO_TAGS]             = wxT("\ud0dc\uadf8 \uc5c6\uc74c");
	translations[STRING_ID::STR_DETAIL_NO_ATTRIBUTES]       = wxT("\uc18d\uc131 \uc5c6\uc74c");
	translations[STRING_ID::STR_DETAIL_NO_ENTITIES]         = wxT("\uc5d4\ud2f0\ud2f0 \uc5c6\uc74c");
	translations[STRING_ID::STR_DETAIL_NOT_USED_YET]        = wxT("\uc544\uc9c1 \uc0ac\uc6a9\ub418\uc9c0 \uc54a\uc74c");
	translations[STRING_ID::STR_DETAIL_SHOW_RAW]            = wxT("\uc6d0\ubcf8 JSON \ubcf4\uae30");

	/* ----- Search results view / search widgets ----- */
	translations[STRING_ID::STR_SEARCH_CLOSE]       = wxT("\u2715 \uac80\uc0c9 \ub2eb\uae30");
	translations[STRING_ID::STR_SEARCH_DESCRIPTIVE] = wxT("\ud30c\uc77c, \ud0dc\uadf8, \uc18d\uc131 \uac80\uc0c9...");
	translations[STRING_ID::STR_SUGGEST_TAGS]       = wxT("\ud0dc\uadf8");
	translations[STRING_ID::STR_SUGGEST_ATTRIBUTES] = wxT("\uc18d\uc131");
	translations[STRING_ID::STR_SUGGEST_ENTITIES]   = wxT("\uc5d4\ud2f0\ud2f0");
	translations[STRING_ID::STR_SUGGEST_FILES]      = wxT("\ud30c\uc77c");

	/* ----- Library view ----- */
	translations[STRING_ID::STR_LIBRARY_KIND_LABEL]           = wxT("\uc885\ub958:");
	translations[STRING_ID::STR_LIBRARY_KIND_ALL]             = wxT("\uc804\uccb4");
	translations[STRING_ID::STR_LIBRARY_KIND_TAGS]            = wxT("\ud0dc\uadf8");
	translations[STRING_ID::STR_LIBRARY_KIND_ATTRIBUTES]      = wxT("\uc18d\uc131");
	translations[STRING_ID::STR_LIBRARY_KIND_ENTITIES]        = wxT("\uc5d4\ud2f0\ud2f0");
	translations[STRING_ID::STR_LIBRARY_KIND_FILES]           = wxT("\ud30c\uc77c");
	translations[STRING_ID::STR_LIBRARY_SORT_LABEL]           = wxT("\uc815\ub82c:");
	translations[STRING_ID::STR_LIBRARY_SORT_NAME]            = wxT("\uc774\ub984");
	translations[STRING_ID::STR_LIBRARY_SORT_DATE_ADDED]      = wxT("\ucd94\uac00\uc77c");
	translations[STRING_ID::STR_LIBRARY_SORT_ASC]             = wxT("\uc624\ub984\ucc28\uc21c \u25B2");
	translations[STRING_ID::STR_LIBRARY_SORT_DESC]            = wxT("\ub0b4\ub9bc\ucc28\uc21c \u25BC");
	translations[STRING_ID::STR_LIBRARY_FILTER_TOOLTIP]       = wxT("\ubaa9\ub85d \ud544\ud130");
	translations[STRING_ID::STR_LIBRARY_PREV]                 = wxT("\u25C0 \uc774\uc804");
	translations[STRING_ID::STR_LIBRARY_NEXT]                 = wxT("\ub2e4\uc74c \u25B6");
	translations[STRING_ID::STR_LIBRARY_PAGE_DEFAULT]         = wxT("1 / 1 \ud398\uc774\uc9c0");
	translations[STRING_ID::STR_LIBRARY_VIEW_DETAILS]         = wxT("\uc790\uc138\ud788 \ubcf4\uae30");
	translations[STRING_ID::STR_LIBRARY_EDIT]                 = wxT("\ud3b8\uc9d1...");
	translations[STRING_ID::STR_LIBRARY_DELETE]               = wxT("\uc0ad\uc81c...");
	translations[STRING_ID::STR_LIBRARY_SELECT_ITEM_FIRST]    = wxT("\uba3c\uc800 \ud56d\ubaa9\uc744 \uc120\ud0dd\ud558\uc138\uc694.");
	translations[STRING_ID::STR_LIBRARY_PAGE_STATUS_FMT]      = wxT("\ud398\uc774\uc9c0 %u / %u  (%u\uac1c \ud56d\ubaa9)");
	translations[STRING_ID::STR_LIBRARY_EDIT_NOT_IMPLEMENTED] =
		wxT("\ud3b8\uc9d1 \uae30\ub2a5\uc740 \uc544\uc9c1 \uad6c\ud604\ub418\uc9c0 \uc54a\uc558\uc2b5\ub2c8\ub2e4. \ubcc0\uacbd \uc0ac\ud56d\uc774 \uc800\uc7a5\ub418\uc9c0 \uc54a\uc558\uc2b5\ub2c8\ub2e4.");
	translations[STRING_ID::STR_LIBRARY_DELETE_CONFIRM_FMT] =
		wxT("\uc774 %s\uc744(\ub97c) \uc0ad\uc81c\ud558\uc2dc\uaca0\uc2b5\ub2c8\uae4c?\n\n%s\n\n\uc0ad\uc81c \uae30\ub2a5\uc740 \uc544\uc9c1 \uad6c\ud604\ub418\uc9c0 "
		    "\uc54a\uc558\uc2b5\ub2c8\ub2e4. \uc2e4\uc81c\ub85c \uc81c\uac70\ub418\uc9c0 \uc54a\uc2b5\ub2c8\ub2e4.");
	translations[STRING_ID::STR_LIBRARY_DELETE_CONFIRM_TITLE] = wxT("\uc0ad\uc81c \ud655\uc778");
	translations[STRING_ID::STR_LIBRARY_DELETE_NOT_IMPLEMENTED] =
		wxT("\uc0ad\uc81c \uae30\ub2a5\uc740 \uc544\uc9c1 \uad6c\ud604\ub418\uc9c0 \uc54a\uc558\uc2b5\ub2c8\ub2e4. \uc544\ubb34 \uac83\ub3c4 \uc81c\uac70\ub418\uc9c0 \uc54a\uc558\uc2b5\ub2c8\ub2e4.");

	/* ----- Library edit dialog ----- */
	translations[STRING_ID::STR_LIBRARY_EDIT_TITLE_FMT] = wxT("%s \ud3b8\uc9d1");
	translations[STRING_ID::STR_LIBRARY_EDIT_NAME]      = wxT("\uc774\ub984:");
	translations[STRING_ID::STR_LIBRARY_EDIT_DETAILS]   = wxT("\uc138\ubd80 \uc815\ubcf4:");
	translations[STRING_ID::STR_LIBRARY_EDIT_NOTE] =
		wxT("\ucc38\uace0: \uc800\uc7a5 \uae30\ub2a5\uc740 \uc544\uc9c1 \uad6c\ud604\ub418\uc9c0 \uc54a\uc558\uc2b5\ub2c8\ub2e4. \ubcc0\uacbd \uc0ac\ud56d\uc774 \uc720\uc9c0\ub418\uc9c0 "
		    "\uc54a\uc2b5\ub2c8\ub2e4.");

	/* ----- Catalog view controller ----- */
	translations[STRING_ID::STR_CATALOG_NO_FILE_SELECTED] = wxT("\uc0ad\uc81c\ud560 \ud30c\uc77c\uc774 \uc120\ud0dd\ub418\uc9c0 \uc54a\uc558\uc2b5\ub2c8\ub2e4.");
	translations[STRING_ID::STR_CATALOG_REMOVE_FILE_CONFIRM_FMT] =
		wxT("\uce74\ud0c8\ub85c\uadf8\uc5d0\uc11c \uc774 \ud30c\uc77c\uc744 \uc81c\uac70\ud558\uc2dc\uaca0\uc2b5\ub2c8\uae4c?\n\n%s\n\n\ud30c\uc77c \ud589\uacfc \uc774 "
		    "\ud30c\uc77c\uc758 \ubaa8\ub4e0 \ud0dc\uadf8, \uc18d\uc131, \uc5d4\ud2f0\ud2f0 \uc5f0\uacb0\uc774 \ub370\uc774\ud130\ubca0\uc774\uc2a4\uc5d0\uc11c \uc81c\uac70\ub429\ub2c8\ub2e4. "
		    "\uae30\uc874 \ud0dc\uadf8, \uc18d\uc131, \uc5d4\ud2f0\ud2f0\ub294 \uc0ad\uc81c\ub418\uc9c0 \uc54a\uc2b5\ub2c8\ub2e4.");
	translations[STRING_ID::STR_CATALOG_REMOVE_FILE_TITLE] = wxT("\ud30c\uc77c \uc81c\uac70 \ud655\uc778");

	/* ----- File info sub-panel user warnings ----- */
	translations[STRING_ID::STR_TAG_ALREADY_ON_FILE]     = wxT("\ud574\ub2f9 \ud0dc\uadf8\ub294 \uc774\ubbf8 \uc774 \ud30c\uc77c\uc5d0 \uc788\uc2b5\ub2c8\ub2e4.");
	translations[STRING_ID::STR_SELECT_TAG_TO_REMOVE]    = wxT("\uc81c\uac70\ud560 \ud0dc\uadf8\ub97c \ubaa9\ub85d\uc5d0\uc11c \uc120\ud0dd\ud558\uc138\uc694.");
	translations[STRING_ID::STR_SELECT_ATTR_TO_REMOVE]   = wxT("\uc81c\uac70\ud560 \uc18d\uc131\uc744 \ubaa9\ub85d\uc5d0\uc11c \uc120\ud0dd\ud558\uc138\uc694.");
	translations[STRING_ID::STR_SELECT_ENTITY_TO_REMOVE] = wxT("\uc81c\uac70\ud560 \uc5d4\ud2f0\ud2f0\ub97c \ubaa9\ub85d\uc5d0\uc11c \uc120\ud0dd\ud558\uc138\uc694.");

	return translations;
}

} /* anonymous namespace */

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
	EnsureTranslationsLoaded(Language::English);
	Load();
}

void Localization::Load()
{
	wxFileConfig config(wxEmptyString, wxEmptyString,
		LOCALIZATION_CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);

	config.SetPath(LOCALIZATION_CONFIG_GROUP);
	wxString sLanguage;
	if (config.Read(LOCALIZATION_CONFIG_KEY, &sLanguage, wxT("english")))
	{
		m_kCurrentLanguage = LanguageFromConfigString(sLanguage);
	}
	else
	{
		m_kCurrentLanguage = Language::English;
	}

	EnsureTranslationsLoaded(m_kCurrentLanguage);
}

void Localization::Save()
{
	wxFileConfig config(wxEmptyString, wxEmptyString,
		LOCALIZATION_CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);

	config.SetPath(LOCALIZATION_CONFIG_GROUP);
	config.Write(LOCALIZATION_CONFIG_KEY, LanguageToConfigString(m_kCurrentLanguage));
	config.Flush();
}

Language Localization::CurrentLanguage() const
{
	return m_kCurrentLanguage;
}

void Localization::SetLanguage(Language lang)
{
	EnsureTranslationsLoaded(lang);
	m_kCurrentLanguage = lang;
}

std::vector<Language> Localization::AvailableLanguages() const
{
	return std::vector<Language>{ Language::English, Language::Korean };
}

wxString Localization::LanguageDisplayName(Language lang) const
{
	switch (lang)
	{
	case Language::English:
		return GetString(STRING_ID::STR_LANG_ENGLISH);
	case Language::Korean:
		return GetString(STRING_ID::STR_LANG_KOREAN);
	}
	return wxEmptyString;
}

Language Localization::LanguageFromConfigString(const wxString& sValue)
{
	if (sValue.CmpNoCase(wxT("english")) == 0)
	{
		return Language::English;
	}
	if (sValue.CmpNoCase(wxT("korean")) == 0)
	{
		return Language::Korean;
	}
	return Language::English;
}

wxString Localization::LanguageToConfigString(Language lang)
{
	switch (lang)
	{
	case Language::English:
		return wxT("english");
	case Language::Korean:
		return wxT("korean");
	}
	return wxT("english");
}

void Localization::EnsureTranslationsLoaded(Language lang)
{
	if (m_Translations.find(lang) != m_Translations.end())
	{
		return;
	}

	switch (lang)
	{
	case Language::English:
		m_Translations[Language::English] = LoadTranslationFile(wxT("English.txt"));
		break;
	case Language::Korean:
		m_Translations[Language::Korean] = BuildKoreanTranslations();
		break;
	}
}

std::map<STRING_ID, wxString> Localization::LoadTranslationFile(const wxString& sFilePath)
{
	(void)sFilePath;

	/* File format is undecided; for now populate a hardcoded English
	   dictionary. When a format is chosen, parse sFilePath here. */
	std::map<STRING_ID, wxString> translations;

	/* ----- Shared kind labels ----- */
	translations[STRING_ID::STR_KIND_TAG]        = wxT("Tag");
	translations[STRING_ID::STR_KIND_ATTRIBUTE]  = wxT("Attribute");
	translations[STRING_ID::STR_KIND_ENTITY]     = wxT("Entity");
	translations[STRING_ID::STR_KIND_FILE]       = wxT("File");

	/* ----- App frame / menus ----- */
	translations[STRING_ID::STR_APP_TITLE]               = wxT("Taggin");
	translations[STRING_ID::STR_STATUS_DEFAULT]          = wxT("We do a lil' Taggin");
	translations[STRING_ID::STR_STATUS_UNDO]             = wxT("Undo");
	translations[STRING_ID::STR_STATUS_REDO]             = wxT("Redo");
	translations[STRING_ID::STR_SEARCH_TOGGLE_TOOLTIP]   = wxT("Search");
	translations[STRING_ID::STR_ABOUT_MESSAGE]           = wxT("We do a lil' Taggin here");
	translations[STRING_ID::STR_ABOUT_TITLE]             = wxT("About Taggin");
	translations[STRING_ID::STR_ADD_FILE_DIALOG_TITLE]   = wxT("Add a file");
	translations[STRING_ID::STR_MENU_FILE]               = wxT("&File");
	translations[STRING_ID::STR_MENU_EDIT]               = wxT("&Edit");
	translations[STRING_ID::STR_MENU_VIEW]               = wxT("&View");
	translations[STRING_ID::STR_MENU_TRAIN]              = wxT("&Train");
	translations[STRING_ID::STR_MENU_HELP]               = wxT("&Help");
	translations[STRING_ID::STR_MENU_ADD_FILE]           = wxT("&Add File");
	translations[STRING_ID::STR_MENU_UNDO]               = wxT("&Undo\tCtrl+Z");
	translations[STRING_ID::STR_MENU_REDO]               = wxT("&Redo\tCtrl+Y");
	translations[STRING_ID::STR_MENU_CATALOG]            = wxT("&Catalog");
	translations[STRING_ID::STR_MENU_LIBRARY]            = wxT("&Library\tCtrl+L");
	translations[STRING_ID::STR_MENU_SETTINGS]           = wxT("&Settings");
	translations[STRING_ID::STR_MENU_DARK_MODE]          = wxT("&Dark Mode");
	translations[STRING_ID::STR_MENU_TRAIN_DEEPDANBOORU] = wxT("&Train DeepDanbooru");

	/* ----- Settings view ----- */
	translations[STRING_ID::STR_SETTINGS_TITLE]             = wxT("Settings");
	translations[STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE] = wxT("Language");
	translations[STRING_ID::STR_SETTINGS_LANGUAGE_LABEL]    = wxT("Language:");
	translations[STRING_ID::STR_SETTINGS_RESTART_NOTE]      =
		wxT("Language changes take effect after you restart the application.");
	translations[STRING_ID::STR_LANG_ENGLISH]               = wxT("English");
	translations[STRING_ID::STR_LANG_KOREAN]              = wxT("\ud55c\uad6d\uc5b4");

	/* ----- FilesPanel ----- */
	translations[STRING_ID::STR_FILES_PANEL_TITLE]             = wxT("Files");
	translations[STRING_ID::STR_FILES_PANEL_PREV]              = wxT("Prev");
	translations[STRING_ID::STR_FILES_PANEL_NEXT]              = wxT("Next");
	translations[STRING_ID::STR_FILES_PANEL_PAGE_PLACEHOLDER]  = wxT("-");
	translations[STRING_ID::STR_FILTER_ICON_TOOLTIP]           = wxT("Filter");

	/* ----- File info sub-panels ----- */
	translations[STRING_ID::STR_FILE_TAGS_PANEL_TITLE]      = wxT("Tags");
	translations[STRING_ID::STR_FILE_ATTRS_PANEL_TITLE]     = wxT("Attributes");
	translations[STRING_ID::STR_FILE_ENTITIES_PANEL_TITLE]  = wxT("Entities");
	translations[STRING_ID::STR_FILE_INFO_ENTER_TAG_PROMPT] = wxT("Enter tag");

	/* ----- Entity creation dialog ----- */
	translations[STRING_ID::STR_ENTITY_CREATION_TITLE]             = wxT("Create Entity");
	translations[STRING_ID::STR_ENTITY_CREATION_NAME_LABEL]        = wxT("Enter Entity Name:");
	translations[STRING_ID::STR_ENTITY_CREATION_TAGS_LABEL]        = wxT("Tags");
	translations[STRING_ID::STR_ENTITY_CREATION_TAGS_PLACEHOLDER]  = wxT("Enter Tags here");
	translations[STRING_ID::STR_ENTITY_CREATION_ATTRS_LABEL]       = wxT("Attributes");
	translations[STRING_ID::STR_ENTITY_CREATION_CREATE_ATTR]       = wxT("Create Attribute");

	/* ----- TagCreationForm ----- */
	translations[STRING_ID::STR_TAG_CREATION_TITLE]          = wxT("Create Tag");
	translations[STRING_ID::STR_TAG_CREATION_ENTER_NEW_TAG]  = wxT("Enter new tag:");
	translations[STRING_ID::STR_TAG_CREATION_SUGGESTED_TAGS] = wxT("Suggested Tags");
	translations[STRING_ID::STR_TAG_CREATION_INTERROGATE]    = wxT("Interrogate");
	translations[STRING_ID::STR_TAG_CREATION_ADD_TAG]        = wxT("Add Tag [->]");
	translations[STRING_ID::STR_TAG_CREATION_REMOVE_TAG]     = wxT("Remove Tag [X]");
	translations[STRING_ID::STR_TAG_CREATION_EDIT_TAG]       = wxT("Edit Tag");
	translations[STRING_ID::STR_TAG_CREATION_ADD_ALL]        = wxT("Add All");
	translations[STRING_ID::STR_TAG_CREATION_FILE_TAGS]      = wxT("File tags");

	/* ----- AttributeCreationForm ----- */
	translations[STRING_ID::STR_ATTR_CREATION_TITLE]            = wxT("Create Attribute");
	translations[STRING_ID::STR_ATTR_CREATION_NAME_PLACEHOLDER] = wxT("Enter Attribute Name...");

	/* ----- Details views ----- */
	translations[STRING_ID::STR_DETAILS_MODIFY]           = wxT("Modify");
	translations[STRING_ID::STR_DETAILS_DELETE]           = wxT("Delete");
	translations[STRING_ID::STR_TAG_DETAILS_LABEL_PREFIX] = wxT("Tag: ");
	translations[STRING_ID::STR_DETAIL_SECTION_TAGS]        = wxT("Tags");
	translations[STRING_ID::STR_DETAIL_SECTION_ATTRIBUTES]  = wxT("Attributes");
	translations[STRING_ID::STR_DETAIL_SECTION_ENTITIES]    = wxT("Entities");
	translations[STRING_ID::STR_DETAIL_SECTION_SUBENTITIES] = wxT("Sub-entities");
	translations[STRING_ID::STR_DETAIL_SECTION_USED_BY]     = wxT("Used by");
	translations[STRING_ID::STR_DETAIL_PATH_LABEL]          = wxT("Path: ");
	translations[STRING_ID::STR_DETAIL_ID_LABEL]            = wxT("ID: ");
	translations[STRING_ID::STR_DETAIL_NO_TAGS]             = wxT("No tags");
	translations[STRING_ID::STR_DETAIL_NO_ATTRIBUTES]       = wxT("No attributes");
	translations[STRING_ID::STR_DETAIL_NO_ENTITIES]         = wxT("No entities");
	translations[STRING_ID::STR_DETAIL_NOT_USED_YET]        = wxT("Not used yet");
	translations[STRING_ID::STR_DETAIL_SHOW_RAW]            = wxT("Show raw JSON");

	/* ----- Search results view / search widgets ----- */
	translations[STRING_ID::STR_SEARCH_CLOSE]       = wxT("\u2715 Close Search");
	translations[STRING_ID::STR_SEARCH_DESCRIPTIVE] = wxT("Search files, tags, attributes...");
	translations[STRING_ID::STR_SUGGEST_TAGS]       = wxT("Tags");
	translations[STRING_ID::STR_SUGGEST_ATTRIBUTES] = wxT("Attributes");
	translations[STRING_ID::STR_SUGGEST_ENTITIES]   = wxT("Entities");
	translations[STRING_ID::STR_SUGGEST_FILES]      = wxT("Files");

	/* ----- Library view ----- */
	translations[STRING_ID::STR_LIBRARY_KIND_LABEL]           = wxT("Kind:");
	translations[STRING_ID::STR_LIBRARY_KIND_ALL]             = wxT("All");
	translations[STRING_ID::STR_LIBRARY_KIND_TAGS]            = wxT("Tags");
	translations[STRING_ID::STR_LIBRARY_KIND_ATTRIBUTES]      = wxT("Attributes");
	translations[STRING_ID::STR_LIBRARY_KIND_ENTITIES]        = wxT("Entities");
	translations[STRING_ID::STR_LIBRARY_KIND_FILES]           = wxT("Files");
	translations[STRING_ID::STR_LIBRARY_SORT_LABEL]           = wxT("Sort:");
	translations[STRING_ID::STR_LIBRARY_SORT_NAME]            = wxT("Name");
	translations[STRING_ID::STR_LIBRARY_SORT_DATE_ADDED]      = wxT("Date Added");
	translations[STRING_ID::STR_LIBRARY_SORT_ASC]             = wxT("Asc \u25B2");
	translations[STRING_ID::STR_LIBRARY_SORT_DESC]            = wxT("Desc \u25BC");
	translations[STRING_ID::STR_LIBRARY_FILTER_TOOLTIP]       = wxT("Filter the list");
	translations[STRING_ID::STR_LIBRARY_PREV]                 = wxT("\u25C0 Prev");
	translations[STRING_ID::STR_LIBRARY_NEXT]                 = wxT("Next \u25B6");
	translations[STRING_ID::STR_LIBRARY_PAGE_DEFAULT]         = wxT("Page 1 / 1");
	translations[STRING_ID::STR_LIBRARY_VIEW_DETAILS]         = wxT("View Details");
	translations[STRING_ID::STR_LIBRARY_EDIT]                 = wxT("Edit...");
	translations[STRING_ID::STR_LIBRARY_DELETE]               = wxT("Delete...");
	translations[STRING_ID::STR_LIBRARY_SELECT_ITEM_FIRST]    = wxT("Select an item first.");
	translations[STRING_ID::STR_LIBRARY_PAGE_STATUS_FMT]      = wxT("Page %u / %u  (%u items)");
	translations[STRING_ID::STR_LIBRARY_EDIT_NOT_IMPLEMENTED] =
		wxT("Edit is not yet implemented - no changes were saved.");
	translations[STRING_ID::STR_LIBRARY_DELETE_CONFIRM_FMT] =
		wxT("Delete this %s?\n\n%s\n\nDeletion is not yet implemented - nothing "
		    "will actually be removed.");
	translations[STRING_ID::STR_LIBRARY_DELETE_CONFIRM_TITLE] = wxT("Confirm delete");
	translations[STRING_ID::STR_LIBRARY_DELETE_NOT_IMPLEMENTED] =
		wxT("Delete is not yet implemented - nothing was removed.");

	/* ----- Library edit dialog ----- */
	translations[STRING_ID::STR_LIBRARY_EDIT_TITLE_FMT] = wxT("Edit %s");
	translations[STRING_ID::STR_LIBRARY_EDIT_NAME]      = wxT("Name:");
	translations[STRING_ID::STR_LIBRARY_EDIT_DETAILS]   = wxT("Details:");
	translations[STRING_ID::STR_LIBRARY_EDIT_NOTE] =
		wxT("Note: saving is not yet implemented - changes will not be persisted.");

	/* ----- Catalog view controller ----- */
	translations[STRING_ID::STR_CATALOG_NO_FILE_SELECTED] = wxT("No file selected for deletion.");
	translations[STRING_ID::STR_CATALOG_REMOVE_FILE_CONFIRM_FMT] =
		wxT("Remove this file from the catalog?\n\n%s\n\nThe file row and all tag, "
		    "attribute, and entity links for this file will be removed from the "
		    "database. Existing tags, attributes, and entities are not deleted.");
	translations[STRING_ID::STR_CATALOG_REMOVE_FILE_TITLE] = wxT("Confirm remove file");

	/* ----- File info sub-panel user warnings ----- */
	translations[STRING_ID::STR_TAG_ALREADY_ON_FILE]     = wxT("That tag is already on this file.");
	translations[STRING_ID::STR_SELECT_TAG_TO_REMOVE]    = wxT("Select a tag in the list to remove it.");
	translations[STRING_ID::STR_SELECT_ATTR_TO_REMOVE]   = wxT("Select an attribute in the list to remove it.");
	translations[STRING_ID::STR_SELECT_ENTITY_TO_REMOVE] = wxT("Select an entity in the list to remove it.");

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
