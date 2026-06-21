#include "Localization.h"

#include <wx/fileconf.h>
#include <wx/log.h>
#include <wx/xml/xml.h>

namespace {

const wxChar* const LOCALIZATION_CONFIG_PATH  = wxT("settings.ini");
const wxChar* const LOCALIZATION_CONFIG_GROUP = wxT("localization");
const wxChar* const LOCALIZATION_CONFIG_KEY   = wxT("language");

struct StringEntry
{
	STRING_ID     id;
	const wxChar* key;
	const wxChar* english;
};

static const StringEntry kStringTable[] = {
	{ STRING_ID::STR_KIND_TAG, wxT("STR_KIND_TAG"), wxT("Tag") },
	{ STRING_ID::STR_KIND_ATTRIBUTE, wxT("STR_KIND_ATTRIBUTE"), wxT("Attribute") },
	{ STRING_ID::STR_KIND_ENTITY, wxT("STR_KIND_ENTITY"), wxT("Entity") },
	{ STRING_ID::STR_KIND_FILE, wxT("STR_KIND_FILE"), wxT("File") },
	{ STRING_ID::STR_APP_TITLE, wxT("STR_APP_TITLE"), wxT("Taggin") },
	{ STRING_ID::STR_STATUS_DEFAULT, wxT("STR_STATUS_DEFAULT"), wxT("We do a lil' Taggin") },
	{ STRING_ID::STR_STATUS_UNDO, wxT("STR_STATUS_UNDO"), wxT("Undo") },
	{ STRING_ID::STR_STATUS_REDO, wxT("STR_STATUS_REDO"), wxT("Redo") },
	{ STRING_ID::STR_SEARCH_TOGGLE_TOOLTIP, wxT("STR_SEARCH_TOGGLE_TOOLTIP"), wxT("Search") },
	{ STRING_ID::STR_ABOUT_MESSAGE, wxT("STR_ABOUT_MESSAGE"), wxT("We do a lil' Taggin here") },
	{ STRING_ID::STR_ABOUT_TITLE, wxT("STR_ABOUT_TITLE"), wxT("About Taggin") },
	{ STRING_ID::STR_ADD_FILE_DIALOG_TITLE, wxT("STR_ADD_FILE_DIALOG_TITLE"), wxT("Add a file") },
	{ STRING_ID::STR_MENU_FILE, wxT("STR_MENU_FILE"), wxT("&File") },
	{ STRING_ID::STR_MENU_EDIT, wxT("STR_MENU_EDIT"), wxT("&Edit") },
	{ STRING_ID::STR_MENU_VIEW, wxT("STR_MENU_VIEW"), wxT("&View") },
	{ STRING_ID::STR_MENU_TRAIN, wxT("STR_MENU_TRAIN"), wxT("&Train") },
	{ STRING_ID::STR_MENU_HELP, wxT("STR_MENU_HELP"), wxT("&Help") },
	{ STRING_ID::STR_MENU_ADD_FILE, wxT("STR_MENU_ADD_FILE"), wxT("&Add File") },
	{ STRING_ID::STR_MENU_UNDO, wxT("STR_MENU_UNDO"), wxT("&Undo\tCtrl+Z") },
	{ STRING_ID::STR_MENU_REDO, wxT("STR_MENU_REDO"), wxT("&Redo\tCtrl+Y") },
	{ STRING_ID::STR_MENU_CATALOG, wxT("STR_MENU_CATALOG"), wxT("&Catalog") },
	{ STRING_ID::STR_MENU_LIBRARY, wxT("STR_MENU_LIBRARY"), wxT("&Library\tCtrl+L") },
	{ STRING_ID::STR_MENU_SETTINGS, wxT("STR_MENU_SETTINGS"), wxT("&Settings") },
	{ STRING_ID::STR_MENU_DARK_MODE, wxT("STR_MENU_DARK_MODE"), wxT("&Dark Mode") },
	{ STRING_ID::STR_MENU_TRAIN_DEEPDANBOORU, wxT("STR_MENU_TRAIN_DEEPDANBOORU"), wxT("&Train DeepDanbooru") },
	{ STRING_ID::STR_SETTINGS_TITLE, wxT("STR_SETTINGS_TITLE"), wxT("Settings") },
	{ STRING_ID::STR_SETTINGS_CATEGORY_LANGUAGE, wxT("STR_SETTINGS_CATEGORY_LANGUAGE"), wxT("Language") },
	{ STRING_ID::STR_SETTINGS_LANGUAGE_LABEL, wxT("STR_SETTINGS_LANGUAGE_LABEL"), wxT("Language:") },
	{ STRING_ID::STR_SETTINGS_RESTART_NOTE, wxT("STR_SETTINGS_RESTART_NOTE"), wxT("Language changes take effect after you restart the application.") },
	{ STRING_ID::STR_SETTINGS_CATEGORY_AI_MODEL, wxT("STR_SETTINGS_CATEGORY_AI_MODEL"), wxT("AI model") },
	{ STRING_ID::STR_SETTINGS_DD_ROOT_LABEL, wxT("STR_SETTINGS_DD_ROOT_LABEL"), wxT("DeepDanbooru root:") },
	{ STRING_ID::STR_SETTINGS_DD_PROJECT_LABEL, wxT("STR_SETTINGS_DD_PROJECT_LABEL"), wxT("Project folder:") },
	{ STRING_ID::STR_SETTINGS_DD_PYTHON_LABEL, wxT("STR_SETTINGS_DD_PYTHON_LABEL"), wxT("Python executable:") },
	{ STRING_ID::STR_SETTINGS_DD_DATABASE_LABEL, wxT("STR_SETTINGS_DD_DATABASE_LABEL"), wxT("Training database:") },
	{ STRING_ID::STR_SETTINGS_DD_IMAGES_LABEL, wxT("STR_SETTINGS_DD_IMAGES_LABEL"), wxT("Training images folder:") },
	{ STRING_ID::STR_SETTINGS_DD_THRESHOLD_LABEL, wxT("STR_SETTINGS_DD_THRESHOLD_LABEL"), wxT("Default tag threshold:") },
	{ STRING_ID::STR_SETTINGS_DD_AUTO_ADD_LABEL, wxT("STR_SETTINGS_DD_AUTO_ADD_LABEL"), wxT("Auto-add all interrogation suggestions") },
	{ STRING_ID::STR_SETTINGS_DD_NOTE, wxT("STR_SETTINGS_DD_NOTE"), wxT("For personal training sets, set minimum_tag_count to 1 in project.json.") },
	{ STRING_ID::STR_TAG_SUGGESTION_TITLE, wxT("STR_TAG_SUGGESTION_TITLE"), wxT("Suggested tags") },
	{ STRING_ID::STR_TAG_SUGGESTION_PROMPT, wxT("STR_TAG_SUGGESTION_PROMPT"), wxT("Select tags to add to this file:") },
	{ STRING_ID::STR_TAG_SUGGESTION_SELECT_ALL, wxT("STR_TAG_SUGGESTION_SELECT_ALL"), wxT("Select all") },
	{ STRING_ID::STR_TAG_SUGGESTION_SELECT_NONE, wxT("STR_TAG_SUGGESTION_SELECT_NONE"), wxT("Select none") },
	{ STRING_ID::STR_TAG_INTERROGATE_BUSY, wxT("STR_TAG_INTERROGATE_BUSY"), wxT("Analyzing image...") },
	{ STRING_ID::STR_TAG_INTERROGATE_NONE, wxT("STR_TAG_INTERROGATE_NONE"), wxT("No tag suggestions met the current threshold.") },
	{ STRING_ID::STR_LANG_ENGLISH, wxT("STR_LANG_ENGLISH"), wxT("English") },
	{ STRING_ID::STR_LANG_KOREAN, wxT("STR_LANG_KOREAN"), wxT("\ud55c\uad6d\uc5b4") },
	{ STRING_ID::STR_FILES_PANEL_TITLE, wxT("STR_FILES_PANEL_TITLE"), wxT("Files") },
	{ STRING_ID::STR_FILES_PANEL_PREV, wxT("STR_FILES_PANEL_PREV"), wxT("Prev") },
	{ STRING_ID::STR_FILES_PANEL_NEXT, wxT("STR_FILES_PANEL_NEXT"), wxT("Next") },
	{ STRING_ID::STR_FILES_PANEL_PAGE_PLACEHOLDER, wxT("STR_FILES_PANEL_PAGE_PLACEHOLDER"), wxT("-") },
	{ STRING_ID::STR_FILTER_ICON_TOOLTIP, wxT("STR_FILTER_ICON_TOOLTIP"), wxT("Filter") },
	{ STRING_ID::STR_THUMB_SIZE_SMALL_TOOLTIP, wxT("STR_THUMB_SIZE_SMALL_TOOLTIP"), wxT("Small thumbnails") },
	{ STRING_ID::STR_THUMB_SIZE_MEDIUM_TOOLTIP, wxT("STR_THUMB_SIZE_MEDIUM_TOOLTIP"), wxT("Medium thumbnails") },
	{ STRING_ID::STR_THUMB_SIZE_LARGE_TOOLTIP, wxT("STR_THUMB_SIZE_LARGE_TOOLTIP"), wxT("Large thumbnails") },
	{ STRING_ID::STR_FILE_TAGS_PANEL_TITLE, wxT("STR_FILE_TAGS_PANEL_TITLE"), wxT("Tags") },
	{ STRING_ID::STR_FILE_ATTRS_PANEL_TITLE, wxT("STR_FILE_ATTRS_PANEL_TITLE"), wxT("Attributes") },
	{ STRING_ID::STR_FILE_ENTITIES_PANEL_TITLE, wxT("STR_FILE_ENTITIES_PANEL_TITLE"), wxT("Entities") },
	{ STRING_ID::STR_FILE_INFO_ENTER_TAG_PROMPT, wxT("STR_FILE_INFO_ENTER_TAG_PROMPT"), wxT("Enter tag") },
	{ STRING_ID::STR_ATTR_ADD_TOOLTIP, wxT("STR_ATTR_ADD_TOOLTIP"), wxT("Create a new attribute") },
	{ STRING_ID::STR_ENTITY_ADD_TOOLTIP, wxT("STR_ENTITY_ADD_TOOLTIP"), wxT("Create a new entity") },
	{ STRING_ID::STR_TAG_ADD_TOOLTIP, wxT("STR_TAG_ADD_TOOLTIP"), wxT("Create a new tag") },
	{ STRING_ID::STR_TAG_INTERROGATE_TOOLTIP, wxT("STR_TAG_INTERROGATE_TOOLTIP"), wxT("Suggest tags with AI model") },
	{ STRING_ID::STR_ENTITY_CREATION_TITLE, wxT("STR_ENTITY_CREATION_TITLE"), wxT("Create Entity") },
	{ STRING_ID::STR_ENTITY_CREATION_NAME_LABEL, wxT("STR_ENTITY_CREATION_NAME_LABEL"), wxT("Name:") },
	{ STRING_ID::STR_ENTITY_CREATION_NAME_PLACEHOLDER, wxT("STR_ENTITY_CREATION_NAME_PLACEHOLDER"), wxT("Enter entity name...") },
	{ STRING_ID::STR_ENTITY_CREATION_TAGS_LABEL, wxT("STR_ENTITY_CREATION_TAGS_LABEL"), wxT("Tags:") },
	{ STRING_ID::STR_ENTITY_CREATION_TAGS_PLACEHOLDER, wxT("STR_ENTITY_CREATION_TAGS_PLACEHOLDER"), wxT("Enter Tags here") },
	{ STRING_ID::STR_ENTITY_CREATION_TAG_PLACEHOLDER, wxT("STR_ENTITY_CREATION_TAG_PLACEHOLDER"), wxT("Enter tag...") },
	{ STRING_ID::STR_ENTITY_CREATION_ATTRS_LABEL, wxT("STR_ENTITY_CREATION_ATTRS_LABEL"), wxT("Attributes:") },
	{ STRING_ID::STR_ENTITY_CREATION_ATTR_PLACEHOLDER, wxT("STR_ENTITY_CREATION_ATTR_PLACEHOLDER"), wxT("Search attribute...") },
	{ STRING_ID::STR_ENTITY_CREATION_CREATE_ATTR, wxT("STR_ENTITY_CREATION_CREATE_ATTR"), wxT("Create Attribute") },
	{ STRING_ID::STR_ENTITY_CREATION_EMPTY_NAME, wxT("STR_ENTITY_CREATION_EMPTY_NAME"), wxT("Enter an entity name before saving.") },
	{ STRING_ID::STR_ENTITY_CREATION_SAVE_FAILED, wxT("STR_ENTITY_CREATION_SAVE_FAILED"), wxT("Failed to save the entity to the database.") },
	{ STRING_ID::STR_TAG_CREATION_TITLE, wxT("STR_TAG_CREATION_TITLE"), wxT("Create Tag") },
	{ STRING_ID::STR_TAG_CREATION_ENTER_NEW_TAG, wxT("STR_TAG_CREATION_ENTER_NEW_TAG"), wxT("Enter new tag:") },
	{ STRING_ID::STR_TAG_CREATION_SUGGESTED_TAGS, wxT("STR_TAG_CREATION_SUGGESTED_TAGS"), wxT("Suggested Tags") },
	{ STRING_ID::STR_TAG_CREATION_INTERROGATE, wxT("STR_TAG_CREATION_INTERROGATE"), wxT("Interrogate") },
	{ STRING_ID::STR_TAG_CREATION_ADD_TAG, wxT("STR_TAG_CREATION_ADD_TAG"), wxT("Add Tag [->]") },
	{ STRING_ID::STR_TAG_CREATION_REMOVE_TAG, wxT("STR_TAG_CREATION_REMOVE_TAG"), wxT("Remove Tag [X]") },
	{ STRING_ID::STR_TAG_CREATION_EDIT_TAG, wxT("STR_TAG_CREATION_EDIT_TAG"), wxT("Edit Tag") },
	{ STRING_ID::STR_TAG_CREATION_ADD_ALL, wxT("STR_TAG_CREATION_ADD_ALL"), wxT("Add All") },
	{ STRING_ID::STR_TAG_CREATION_FILE_TAGS, wxT("STR_TAG_CREATION_FILE_TAGS"), wxT("File tags") },
	{ STRING_ID::STR_ATTR_CREATION_TITLE, wxT("STR_ATTR_CREATION_TITLE"), wxT("Create Attribute") },
	{ STRING_ID::STR_ATTR_CREATION_NAME_LABEL, wxT("STR_ATTR_CREATION_NAME_LABEL"), wxT("Name:") },
	{ STRING_ID::STR_ATTR_CREATION_NAME_PLACEHOLDER, wxT("STR_ATTR_CREATION_NAME_PLACEHOLDER"), wxT("Enter Attribute Name...") },
	{ STRING_ID::STR_ATTR_CREATION_VALUES_LABEL, wxT("STR_ATTR_CREATION_VALUES_LABEL"), wxT("Values:") },
	{ STRING_ID::STR_ATTR_CREATION_VALUE_PLACEHOLDER, wxT("STR_ATTR_CREATION_VALUE_PLACEHOLDER"), wxT("Enter value...") },
	{ STRING_ID::STR_ATTR_CREATION_ADD_VALUE_TOOLTIP, wxT("STR_ATTR_CREATION_ADD_VALUE_TOOLTIP"), wxT("Add another value") },
	{ STRING_ID::STR_DETAILS_MODIFY, wxT("STR_DETAILS_MODIFY"), wxT("Modify") },
	{ STRING_ID::STR_DETAILS_DELETE, wxT("STR_DETAILS_DELETE"), wxT("Delete") },
	{ STRING_ID::STR_TAG_DETAILS_LABEL_PREFIX, wxT("STR_TAG_DETAILS_LABEL_PREFIX"), wxT("Tag: ") },
	{ STRING_ID::STR_DETAIL_SECTION_TAGS, wxT("STR_DETAIL_SECTION_TAGS"), wxT("Tags") },
	{ STRING_ID::STR_DETAIL_SECTION_ATTRIBUTES, wxT("STR_DETAIL_SECTION_ATTRIBUTES"), wxT("Attributes") },
	{ STRING_ID::STR_DETAIL_SECTION_ENTITIES, wxT("STR_DETAIL_SECTION_ENTITIES"), wxT("Entities") },
	{ STRING_ID::STR_DETAIL_SECTION_SUBENTITIES, wxT("STR_DETAIL_SECTION_SUBENTITIES"), wxT("Sub-entities") },
	{ STRING_ID::STR_DETAIL_SECTION_USED_BY, wxT("STR_DETAIL_SECTION_USED_BY"), wxT("Used by") },
	{ STRING_ID::STR_DETAIL_PATH_LABEL, wxT("STR_DETAIL_PATH_LABEL"), wxT("Path: ") },
	{ STRING_ID::STR_DETAIL_ID_LABEL, wxT("STR_DETAIL_ID_LABEL"), wxT("ID: ") },
	{ STRING_ID::STR_DETAIL_NO_TAGS, wxT("STR_DETAIL_NO_TAGS"), wxT("No tags") },
	{ STRING_ID::STR_DETAIL_NO_ATTRIBUTES, wxT("STR_DETAIL_NO_ATTRIBUTES"), wxT("No attributes") },
	{ STRING_ID::STR_DETAIL_NO_ENTITIES, wxT("STR_DETAIL_NO_ENTITIES"), wxT("No entities") },
	{ STRING_ID::STR_DETAIL_NOT_USED_YET, wxT("STR_DETAIL_NOT_USED_YET"), wxT("Not used yet") },
	{ STRING_ID::STR_DETAIL_SHOW_RAW, wxT("STR_DETAIL_SHOW_RAW"), wxT("Show raw JSON") },
	{ STRING_ID::STR_SEARCH_CLOSE, wxT("STR_SEARCH_CLOSE"), wxT("\u2715 Close Search") },
	{ STRING_ID::STR_SEARCH_DESCRIPTIVE, wxT("STR_SEARCH_DESCRIPTIVE"), wxT("Search files, tags, attributes...") },
	{ STRING_ID::STR_SUGGEST_TAGS, wxT("STR_SUGGEST_TAGS"), wxT("Tags") },
	{ STRING_ID::STR_SUGGEST_ATTRIBUTES, wxT("STR_SUGGEST_ATTRIBUTES"), wxT("Attributes") },
	{ STRING_ID::STR_SUGGEST_ENTITIES, wxT("STR_SUGGEST_ENTITIES"), wxT("Entities") },
	{ STRING_ID::STR_SUGGEST_FILES, wxT("STR_SUGGEST_FILES"), wxT("Files") },
	{ STRING_ID::STR_LIBRARY_KIND_LABEL, wxT("STR_LIBRARY_KIND_LABEL"), wxT("Kind:") },
	{ STRING_ID::STR_LIBRARY_KIND_ALL, wxT("STR_LIBRARY_KIND_ALL"), wxT("All") },
	{ STRING_ID::STR_LIBRARY_KIND_TAGS, wxT("STR_LIBRARY_KIND_TAGS"), wxT("Tags") },
	{ STRING_ID::STR_LIBRARY_KIND_ATTRIBUTES, wxT("STR_LIBRARY_KIND_ATTRIBUTES"), wxT("Attributes") },
	{ STRING_ID::STR_LIBRARY_KIND_ENTITIES, wxT("STR_LIBRARY_KIND_ENTITIES"), wxT("Entities") },
	{ STRING_ID::STR_LIBRARY_KIND_FILES, wxT("STR_LIBRARY_KIND_FILES"), wxT("Files") },
	{ STRING_ID::STR_LIBRARY_SORT_LABEL, wxT("STR_LIBRARY_SORT_LABEL"), wxT("Sort:") },
	{ STRING_ID::STR_LIBRARY_SORT_NAME, wxT("STR_LIBRARY_SORT_NAME"), wxT("Name") },
	{ STRING_ID::STR_LIBRARY_SORT_DATE_ADDED, wxT("STR_LIBRARY_SORT_DATE_ADDED"), wxT("Date Added") },
	{ STRING_ID::STR_LIBRARY_SORT_ASC, wxT("STR_LIBRARY_SORT_ASC"), wxT("Asc \u25b2") },
	{ STRING_ID::STR_LIBRARY_SORT_DESC, wxT("STR_LIBRARY_SORT_DESC"), wxT("Desc \u25bc") },
	{ STRING_ID::STR_LIBRARY_FILTER_TOOLTIP, wxT("STR_LIBRARY_FILTER_TOOLTIP"), wxT("Filter the list") },
	{ STRING_ID::STR_LIBRARY_PREV, wxT("STR_LIBRARY_PREV"), wxT("\u25c0 Prev") },
	{ STRING_ID::STR_LIBRARY_NEXT, wxT("STR_LIBRARY_NEXT"), wxT("Next \u25b6") },
	{ STRING_ID::STR_LIBRARY_PAGE_DEFAULT, wxT("STR_LIBRARY_PAGE_DEFAULT"), wxT("Page 1 / 1") },
	{ STRING_ID::STR_LIBRARY_VIEW_DETAILS, wxT("STR_LIBRARY_VIEW_DETAILS"), wxT("View Details") },
	{ STRING_ID::STR_LIBRARY_EDIT, wxT("STR_LIBRARY_EDIT"), wxT("Edit...") },
	{ STRING_ID::STR_LIBRARY_DELETE, wxT("STR_LIBRARY_DELETE"), wxT("Delete...") },
	{ STRING_ID::STR_LIBRARY_SELECT_ITEM_FIRST, wxT("STR_LIBRARY_SELECT_ITEM_FIRST"), wxT("Select an item first.") },
	{ STRING_ID::STR_LIBRARY_PAGE_STATUS_FMT, wxT("STR_LIBRARY_PAGE_STATUS_FMT"), wxT("Page %u / %u  (%u items)") },
	{ STRING_ID::STR_LIBRARY_EDIT_NOT_IMPLEMENTED, wxT("STR_LIBRARY_EDIT_NOT_IMPLEMENTED"), wxT("Edit is not yet implemented - no changes were saved.") },
	{ STRING_ID::STR_LIBRARY_DELETE_CONFIRM_FMT, wxT("STR_LIBRARY_DELETE_CONFIRM_FMT"), wxT("Delete this %s?\n\n%s\n\nDeletion is not yet implemented - nothing will actually be removed.") },
	{ STRING_ID::STR_LIBRARY_DELETE_CONFIRM_TITLE, wxT("STR_LIBRARY_DELETE_CONFIRM_TITLE"), wxT("Confirm delete") },
	{ STRING_ID::STR_LIBRARY_DELETE_NOT_IMPLEMENTED, wxT("STR_LIBRARY_DELETE_NOT_IMPLEMENTED"), wxT("Delete is not yet implemented - nothing was removed.") },
	{ STRING_ID::STR_LIBRARY_EDIT_TITLE_FMT, wxT("STR_LIBRARY_EDIT_TITLE_FMT"), wxT("Edit %s") },
	{ STRING_ID::STR_LIBRARY_EDIT_NAME, wxT("STR_LIBRARY_EDIT_NAME"), wxT("Name:") },
	{ STRING_ID::STR_LIBRARY_EDIT_DETAILS, wxT("STR_LIBRARY_EDIT_DETAILS"), wxT("Details:") },
	{ STRING_ID::STR_LIBRARY_EDIT_NOTE, wxT("STR_LIBRARY_EDIT_NOTE"), wxT("Note: saving is not yet implemented - changes will not be persisted.") },
	{ STRING_ID::STR_CATALOG_NO_FILE_SELECTED, wxT("STR_CATALOG_NO_FILE_SELECTED"), wxT("No file selected for deletion.") },
	{ STRING_ID::STR_CATALOG_REMOVE_FILE_CONFIRM_FMT, wxT("STR_CATALOG_REMOVE_FILE_CONFIRM_FMT"), wxT("Remove this file from the catalog?\n\n%s\n\nThe file row and all tag, attribute, and entity links for this file will be removed from the database. Existing tags, attributes, and entities are not deleted.") },
	{ STRING_ID::STR_CATALOG_REMOVE_FILE_TITLE, wxT("STR_CATALOG_REMOVE_FILE_TITLE"), wxT("Confirm remove file") },
	{ STRING_ID::STR_TAG_ALREADY_ON_FILE, wxT("STR_TAG_ALREADY_ON_FILE"), wxT("That tag is already on this file.") },
	{ STRING_ID::STR_SELECT_TAG_TO_REMOVE, wxT("STR_SELECT_TAG_TO_REMOVE"), wxT("Select a tag in the list to remove it.") },
	{ STRING_ID::STR_SELECT_ATTR_TO_REMOVE, wxT("STR_SELECT_ATTR_TO_REMOVE"), wxT("Select an attribute in the list to remove it.") },
	{ STRING_ID::STR_SELECT_ENTITY_TO_REMOVE, wxT("STR_SELECT_ENTITY_TO_REMOVE"), wxT("Select an entity in the list to remove it.") },
	{ STRING_ID::STR_TAG_CREATE_FAILED_FMT, wxT("STR_TAG_CREATE_FAILED_FMT"), wxT("Failed to create tag for value: %s") },
	{ STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD, wxT("STR_TAG_NO_SELECTED_FILE_ADD"), wxT("There is no selected file - cannot add a tag to a non-existent file.") },
	{ STRING_ID::STR_TAG_NO_SELECTED_FILE_INTERROGATE, wxT("STR_TAG_NO_SELECTED_FILE_INTERROGATE"), wxT("There is no selected file - cannot interrogate a non-existent file.") },
	{ STRING_ID::STR_TAG_NO_SELECTED_FILE_REMOVE, wxT("STR_TAG_NO_SELECTED_FILE_REMOVE"), wxT("There is no selected file - cannot remove a tag.") },
	{ STRING_ID::STR_TAG_SELECTION_OUT_OF_RANGE, wxT("STR_TAG_SELECTION_OUT_OF_RANGE"), wxT("Tag selection is out of range.") },
	{ STRING_ID::STR_TAG_NULL_AT_INDEX, wxT("STR_TAG_NULL_AT_INDEX"), wxT("Tag is NULL at the selected index.") },
	{ STRING_ID::STR_TAG_REMOVE_DB_FAILED, wxT("STR_TAG_REMOVE_DB_FAILED"), wxT("The tag was removed from the file in memory, but removing it from the database failed.") },
};

std::map<STRING_ID, wxString> BuildBuiltinEnglish()
{
	std::map<STRING_ID, wxString> translations;
	for (const StringEntry& entry : kStringTable)
	{
		translations[entry.id] = entry.english;
	}
	return translations;
}

std::map<wxString, STRING_ID> BuildKeyLookup()
{
	std::map<wxString, STRING_ID> lookup;
	for (const StringEntry& entry : kStringTable)
	{
		lookup[entry.key] = entry.id;
	}
	return lookup;
}

wxString UnescapeTranslationValue(const wxString& sRaw)
{
	wxString out;
	out.reserve(sRaw.length());
	for (size_t i = 0; i < sRaw.length(); ++i)
	{
		if (sRaw[i] == wxT('\\') && i + 1 < sRaw.length())
		{
			const wxChar next = sRaw[i + 1];
			if (next == wxT('n'))
			{
				out += wxT('\n');
				++i;
			}
			else if (next == wxT('t'))
			{
				out += wxT('\t');
				++i;
			}
			else if (next == wxT('\\'))
			{
				out += wxT('\\');
				++i;
			}
			else
			{
				out += sRaw[i];
			}
		}
		else
		{
			out += sRaw[i];
		}
	}
	return out;
}

void OverlayTranslationFile(std::map<STRING_ID, wxString>& translations, const wxString& sFilePath)
{
	if (!wxFileExists(sFilePath))
	{
		wxLogWarning(wxT("Localization: translation file not found: %s"), sFilePath.c_str());
		return;
	}

	wxXmlDocument doc;
	if (!doc.Load(sFilePath))
	{
		wxLogWarning(wxT("Localization: failed to parse translation file: %s"), sFilePath.c_str());
		return;
	}

	wxXmlNode* pRoot = doc.GetRoot();
	if ((NULL == pRoot) || (pRoot->GetName() != wxT("translations")))
	{
		wxLogWarning(wxT("Localization: invalid root in translation file: %s"), sFilePath.c_str());
		return;
	}

	static const std::map<wxString, STRING_ID> keyLookup = BuildKeyLookup();

	for (wxXmlNode* pChild = pRoot->GetChildren(); NULL != pChild; pChild = pChild->GetNext())
	{
		if (pChild->GetName() != wxT("string"))
		{
			continue;
		}

		const wxString sKey = pChild->GetAttribute(wxT("key"));
		const std::map<wxString, STRING_ID>::const_iterator keyIt = keyLookup.find(sKey);
		if (keyIt == keyLookup.end())
		{
			wxLogWarning(
				wxT("Localization: unknown string key in %s: %s"),
				sFilePath.c_str(),
				sKey.c_str());
			continue;
		}

		translations[keyIt->second] = UnescapeTranslationValue(pChild->GetNodeContent());
	}
}

wxString LanguageToFileName(Language lang)
{
	switch (lang)
	{
	case Language::English:
		return wxT("lang/English.xml");
	case Language::Korean:
		return wxT("lang/Korean.xml");
	}
	return wxT("lang/English.xml");
}

} /* anonymous namespace */

Localization& Localization::instance()
{
	static Localization s;
	return s;
}

Localization::Localization()
	: m_kCurrentLanguage(Language::English),
	  m_nNextListenerId(1)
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
	if (m_kCurrentLanguage == lang)
	{
		return;
	}
	m_kCurrentLanguage = lang;
	NotifyLanguageChanged();
}

LanguageListenerId Localization::AddLanguageChangedListener(LanguageChangedListener fn)
{
	const LanguageListenerId id = m_nNextListenerId++;
	m_Listeners[id] = std::move(fn);
	return id;
}

void Localization::RemoveLanguageChangedListener(LanguageListenerId id)
{
	m_Listeners.erase(id);
}

void Localization::NotifyLanguageChanged()
{
	/* Copy listeners so a callback that registers/unregisters cannot
	   invalidate the iterator mid-flight. */
	const std::map<LanguageListenerId, LanguageChangedListener> listeners = m_Listeners;
	for (std::map<LanguageListenerId, LanguageChangedListener>::const_iterator it =
		     listeners.begin();
	     it != listeners.end();
	     ++it)
	{
		if (it->second)
		{
			it->second();
		}
	}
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

	m_Translations[lang] = LoadTranslationFile(LanguageToFileName(lang));
}

std::map<STRING_ID, wxString> Localization::LoadTranslationFile(const wxString& sFilePath)
{
	std::map<STRING_ID, wxString> translations = BuildBuiltinEnglish();
	OverlayTranslationFile(translations, sFilePath);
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
