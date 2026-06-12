#include "Localization.h"

#include <wx/fileconf.h>

namespace {

const wxChar* const LOCALIZATION_CONFIG_PATH  = wxT("settings.ini");
const wxChar* const LOCALIZATION_CONFIG_GROUP = wxT("localization");
const wxChar* const LOCALIZATION_CONFIG_KEY   = wxT("language");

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
	return std::vector<Language>(1, Language::English);
}

wxString Localization::LanguageDisplayName(Language lang) const
{
	switch (lang)
	{
	case Language::English:
		return GetString(STRING_ID::STR_LANG_ENGLISH);
	}
	return wxEmptyString;
}

Language Localization::LanguageFromConfigString(const wxString& sValue)
{
	if (sValue.CmpNoCase(wxT("english")) == 0)
	{
		return Language::English;
	}
	return Language::English;
}

wxString Localization::LanguageToConfigString(Language lang)
{
	switch (lang)
	{
	case Language::English:
		return wxT("english");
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
