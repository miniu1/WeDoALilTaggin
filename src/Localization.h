#ifndef LOCALIZATION_H
#define LOCALIZATION_H

#include <functional>
#include <map>
#include <vector>

#include <wx/string.h>

/* ========================================================================= */
/* ============================== Localization ============================= */
/* ========================================================================= */
/* Singleton that owns UI string translations keyed by Language and
   STRING_ID. Call Init() once at application startup, then use GetString()
   anywhere a user-facing label is needed. */

enum class Language
{
	English,
	Korean
};

enum class STRING_ID
{
	/* ----- Shared kind labels (Tag/Attribute/Entity/File) ----- */
	STR_KIND_TAG,
	STR_KIND_ATTRIBUTE,
	STR_KIND_ENTITY,
	STR_KIND_FILE,

	/* ----- App frame / menus (Ui.cpp) ----- */
	STR_APP_TITLE,
	STR_STATUS_DEFAULT,
	STR_STATUS_UNDO,
	STR_STATUS_REDO,
	STR_SEARCH_TOGGLE_TOOLTIP,
	STR_ABOUT_MESSAGE,
	STR_ABOUT_TITLE,
	STR_ADD_FILE_DIALOG_TITLE,
	STR_MENU_FILE,
	STR_MENU_EDIT,
	STR_MENU_VIEW,
	STR_MENU_TRAIN,
	STR_MENU_HELP,
	STR_MENU_ADD_FILE,
	STR_MENU_UNDO,
	STR_MENU_REDO,
	STR_MENU_CATALOG,
	STR_MENU_LIBRARY,
	STR_MENU_SETTINGS,
	STR_MENU_DARK_MODE,
	STR_MENU_TRAIN_DEEPDANBOORU,

	/* ----- Settings view ----- */
	STR_SETTINGS_TITLE,
	STR_SETTINGS_CATEGORY_LANGUAGE,
	STR_SETTINGS_LANGUAGE_LABEL,
	STR_SETTINGS_RESTART_NOTE,
	STR_SETTINGS_CATEGORY_AI_MODEL,
	STR_SETTINGS_DD_ROOT_LABEL,
	STR_SETTINGS_DD_PROJECT_LABEL,
	STR_SETTINGS_DD_PYTHON_LABEL,
	STR_SETTINGS_DD_DATABASE_LABEL,
	STR_SETTINGS_DD_IMAGES_LABEL,
	STR_SETTINGS_DD_THRESHOLD_LABEL,
	STR_SETTINGS_DD_AUTO_ADD_LABEL,
	STR_SETTINGS_DD_NOTE,
	STR_TAG_SUGGESTION_TITLE,
	STR_TAG_SUGGESTION_PROMPT,
	STR_TAG_SUGGESTION_SELECT_ALL,
	STR_TAG_SUGGESTION_SELECT_NONE,
	STR_TAG_INTERROGATE_BUSY,
	STR_TAG_INTERROGATE_NONE,
	STR_LANG_ENGLISH,
	STR_LANG_KOREAN,

	/* ----- FilesPanel ----- */
	STR_FILES_PANEL_TITLE,
	STR_FILES_PANEL_PREV,
	STR_FILES_PANEL_NEXT,
	STR_FILES_PANEL_PAGE_PLACEHOLDER,
	STR_FILTER_ICON_TOOLTIP,
	STR_THUMB_SIZE_SMALL_TOOLTIP,
	STR_THUMB_SIZE_MEDIUM_TOOLTIP,
	STR_THUMB_SIZE_LARGE_TOOLTIP,

	/* ----- File info sub-panels ----- */
	STR_FILE_TAGS_PANEL_TITLE,
	STR_FILE_ATTRS_PANEL_TITLE,
	STR_FILE_ENTITIES_PANEL_TITLE,
	STR_FILE_INFO_ENTER_TAG_PROMPT,
	STR_ATTR_ADD_TOOLTIP,
	STR_ENTITY_ADD_TOOLTIP,
	STR_TAG_ADD_TOOLTIP,
	STR_TAG_INTERROGATE_TOOLTIP,

	/* ----- Entity creation dialog (FileEntitiesPanel) ----- */
	STR_ENTITY_CREATION_TITLE,
	STR_ENTITY_CREATION_NAME_LABEL,
	STR_ENTITY_CREATION_NAME_PLACEHOLDER,
	STR_ENTITY_CREATION_TAGS_LABEL,
	STR_ENTITY_CREATION_TAGS_PLACEHOLDER,
	STR_ENTITY_CREATION_TAG_PLACEHOLDER,
	STR_ENTITY_CREATION_ATTRS_LABEL,
	STR_ENTITY_CREATION_ATTR_PLACEHOLDER,
	STR_ENTITY_CREATION_CREATE_ATTR,
	STR_ENTITY_CREATION_EMPTY_NAME,
	STR_ENTITY_CREATION_SAVE_FAILED,

	/* ----- TagCreationForm ----- */
	STR_TAG_CREATION_TITLE,
	STR_TAG_CREATION_ENTER_NEW_TAG,
	STR_TAG_CREATION_SUGGESTED_TAGS,
	STR_TAG_CREATION_INTERROGATE,
	STR_TAG_CREATION_ADD_TAG,
	STR_TAG_CREATION_REMOVE_TAG,
	STR_TAG_CREATION_EDIT_TAG,
	STR_TAG_CREATION_ADD_ALL,
	STR_TAG_CREATION_FILE_TAGS,

	/* ----- AttributeCreationForm ----- */
	STR_ATTR_CREATION_TITLE,
	STR_ATTR_CREATION_NAME_LABEL,
	STR_ATTR_CREATION_NAME_PLACEHOLDER,
	STR_ATTR_CREATION_VALUES_LABEL,
	STR_ATTR_CREATION_VALUE_PLACEHOLDER,
	STR_ATTR_CREATION_ADD_VALUE_TOOLTIP,

	/* ----- Details views ----- */
	STR_DETAILS_MODIFY,
	STR_DETAILS_DELETE,
	STR_TAG_DETAILS_LABEL_PREFIX,
	STR_DETAIL_SECTION_TAGS,
	STR_DETAIL_SECTION_ATTRIBUTES,
	STR_DETAIL_SECTION_ENTITIES,
	STR_DETAIL_SECTION_SUBENTITIES,
	STR_DETAIL_SECTION_USED_BY,
	STR_DETAIL_PATH_LABEL,
	STR_DETAIL_ID_LABEL,
	STR_DETAIL_NO_TAGS,
	STR_DETAIL_NO_ATTRIBUTES,
	STR_DETAIL_NO_ENTITIES,
	STR_DETAIL_NOT_USED_YET,
	STR_DETAIL_SHOW_RAW,

	/* ----- Search results view / search widgets ----- */
	STR_SEARCH_CLOSE,
	STR_SEARCH_DESCRIPTIVE,
	STR_SUGGEST_TAGS,
	STR_SUGGEST_ATTRIBUTES,
	STR_SUGGEST_ENTITIES,
	STR_SUGGEST_FILES,

	/* ----- Library view ----- */
	STR_LIBRARY_KIND_LABEL,
	STR_LIBRARY_KIND_ALL,
	STR_LIBRARY_KIND_TAGS,
	STR_LIBRARY_KIND_ATTRIBUTES,
	STR_LIBRARY_KIND_ENTITIES,
	STR_LIBRARY_KIND_FILES,
	STR_LIBRARY_SORT_LABEL,
	STR_LIBRARY_SORT_NAME,
	STR_LIBRARY_SORT_DATE_ADDED,
	STR_LIBRARY_SORT_ASC,
	STR_LIBRARY_SORT_DESC,
	STR_LIBRARY_FILTER_TOOLTIP,
	STR_LIBRARY_PREV,
	STR_LIBRARY_NEXT,
	STR_LIBRARY_PAGE_DEFAULT,
	STR_LIBRARY_VIEW_DETAILS,
	STR_LIBRARY_EDIT,
	STR_LIBRARY_DELETE,
	STR_LIBRARY_SELECT_ITEM_FIRST,
	STR_LIBRARY_PAGE_STATUS_FMT,
	STR_LIBRARY_EDIT_NOT_IMPLEMENTED,
	STR_LIBRARY_DELETE_CONFIRM_FMT,
	STR_LIBRARY_DELETE_CONFIRM_TITLE,
	STR_LIBRARY_DELETE_NOT_IMPLEMENTED,

	/* ----- Library edit dialog ----- */
	STR_LIBRARY_EDIT_TITLE_FMT,
	STR_LIBRARY_EDIT_NAME,
	STR_LIBRARY_EDIT_DETAILS,
	STR_LIBRARY_EDIT_NOTE,

	/* ----- Catalog view controller ----- */
	STR_CATALOG_NO_FILE_SELECTED,
	STR_CATALOG_REMOVE_FILE_CONFIRM_FMT,
	STR_CATALOG_REMOVE_FILE_TITLE,

	/* ----- File info sub-panel user warnings ----- */
	STR_TAG_ALREADY_ON_FILE,
	STR_SELECT_TAG_TO_REMOVE,
	STR_SELECT_ATTR_TO_REMOVE,
	STR_SELECT_ENTITY_TO_REMOVE,

	/* ----- Tag panel controller errors ----- */
	STR_TAG_CREATE_FAILED_FMT,
	STR_TAG_NO_SELECTED_FILE_ADD,
	STR_TAG_NO_SELECTED_FILE_INTERROGATE,
	STR_TAG_NO_SELECTED_FILE_REMOVE,
	STR_TAG_SELECTION_OUT_OF_RANGE,
	STR_TAG_NULL_AT_INDEX,
	STR_TAG_REMOVE_DB_FAILED
};

using LanguageChangedListener = std::function<void()>;
using LanguageListenerId      = size_t;

class Localization
{
public:
	static Localization& instance();

	Localization(const Localization&)            = delete;
	Localization& operator=(const Localization&) = delete;
	Localization(Localization&&)                 = delete;
	Localization& operator=(Localization&&)      = delete;

	void Init();
	void Save();

	wxString GetString(STRING_ID kStringId) const;

	Language CurrentLanguage() const;
	void     SetLanguage(Language lang);

	std::vector<Language> AvailableLanguages() const;
	wxString              LanguageDisplayName(Language lang) const;

	std::map<STRING_ID, wxString> LoadTranslationFile(const wxString& sFilePath);

	/* Register for notification when the active language changes (including
	   the initial NotifyLanguageChanged() fired after startup wiring). */
	LanguageListenerId AddLanguageChangedListener(LanguageChangedListener fn);
	void               RemoveLanguageChangedListener(LanguageListenerId id);

	/* Broadcast the current language to every registered listener. Called once
	   after all views/controllers are constructed so labels are initialized. */
	void NotifyLanguageChanged();

private:
	Localization();

	void Load();
	static Language LanguageFromConfigString(const wxString& sValue);
	static wxString LanguageToConfigString(Language lang);
	void EnsureTranslationsLoaded(Language lang);

	std::map<Language, std::map<STRING_ID, wxString>> m_Translations;
	Language                                          m_kCurrentLanguage;
	std::map<LanguageListenerId, LanguageChangedListener> m_Listeners;
	LanguageListenerId                                    m_nNextListenerId;
};

#endif
