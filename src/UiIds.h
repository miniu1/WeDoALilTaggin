#ifndef UI_IDS_H
#define UI_IDS_H

#include <wx/defs.h> /* wxID_LAST */

/* ========================================================================= */
/* ============================ Shared UI ids ============================== */
/* ========================================================================= */
/* Window/command ids and layout constants that are referenced by more than
   one translation unit (Ui.cpp, FilesPanel.cpp, FileInfoPanel.cpp, ...).
   Keep frame-only constants (window title, etc.) local to Ui.cpp. */

/* Wrapped thumbnail tiles: narrower panel -> fewer tiles per row, wider -> more. */
#define FILES_PANEL_THUMB_MIN_LENGTH_PX 112
/* Outer cell = image box + symmetric margin (matches former wxSizer wxALL spacing). */
#define FILES_PANEL_THUMB_CELL_MARGIN_PX 5
#define FILES_PANEL_THUMB_CELL_STRIDE_PX \
	(FILES_PANEL_THUMB_MIN_LENGTH_PX + 2 * FILES_PANEL_THUMB_CELL_MARGIN_PX)

/* User-selectable thumbnail tile lengths (image box edge, in pixels). The
   matching cell stride adds the symmetric margin on both sides. Medium keeps
   the historical default so existing layouts are unchanged out of the box. */
#define FILES_PANEL_THUMB_LENGTH_SMALL_PX  72
#define FILES_PANEL_THUMB_LENGTH_MEDIUM_PX FILES_PANEL_THUMB_MIN_LENGTH_PX
#define FILES_PANEL_THUMB_LENGTH_LARGE_PX  168
#define FILES_PANEL_THUMB_STRIDE_FROM_LENGTH(len) \
	((len) + 2 * FILES_PANEL_THUMB_CELL_MARGIN_PX)

#define NEW_FILES_FILEPATH "new_files.txt"

enum GUI_IDS
{
	GUI_ADD_TAG_BUTTON_ID = wxID_LAST + 1,
	GUI_ADD_ATTR_BUTTON_ID,
	GUI_ADD_ENTITY_BUTTON_ID,
	GUI_SAVE_NEW_ATTRIBUTE_BUTTON_ID,
	GUI_CANCEL_NEW_ATTRIBUTE_BUTTON_ID,
	GUI_ID_ATTR_NAME_INPUT,
	GUI_ID_ATTR_VALUES_INPUT,
	GUI_ID_ATTR_ADD_VALUE_BTN,
	GUI_ID_ENTITY_NAME_INPUT,
	GUI_ID_ENTITY_TAG_INPUT,
	GUI_ID_ENTITY_ADD_TAG_BTN,
	GUI_ID_ENTITY_ATTR_INPUT,
	GUI_ID_ENTITY_ADD_ATTR_BTN,
	GUI_ID_ENTITY_ADD_ATTR,
	GUI_ID_TAG_ENTER,
	GUI_ID_INTERROGATE_BTN_PRESS,
	GUI_ID_TAG_CREATION_FORM_ADD_SUGGESTED_TAG,
	GUI_ID_TAG_CREATION_FORM_REMOVE_TAG,
	GUI_ID_TAG_CREATION_FORM_EDIT_TAG,
	GUI_ID_TAG_CREATION_FORM_ADD_ALL_SUGGESTED_TAGS,
	GUI_ID_TAG_SUGGEST_SELECT_ALL,
	GUI_ID_TAG_SUGGEST_SELECT_NONE,
	GUI_ID_SETTINGS_DD_ROOT,
	GUI_ID_SETTINGS_DD_PROJECT,
	GUI_ID_SETTINGS_DD_PYTHON,
	GUI_ID_SETTINGS_DD_DATABASE,
	GUI_ID_SETTINGS_DD_IMAGES,
	GUI_ID_SETTINGS_DD_THRESHOLD,
	GUI_ID_SETTINGS_DD_AUTO_ADD,
	GUI_ID_TRAIN_DEEPDANBOORU,
	GUI_REMOVE_TAG_BUTTON_ID,
	GUI_ID_FILES_PANEL_PAGE_PREV,
	GUI_ID_FILES_PANEL_PAGE_NEXT,
	GUI_ID_FILES_PANEL_FILTER,
	GUI_ID_FILES_PANEL_THUMB_SIZE_SMALL,
	GUI_ID_FILES_PANEL_THUMB_SIZE_MEDIUM,
	GUI_ID_FILES_PANEL_THUMB_SIZE_LARGE,
	GUI_ID_FILE_TAGS_QUICK_INPUT,
	GUI_ID_FILE_ATTRS_QUICK_INPUT,
	GUI_ID_FILE_ENTITIES_QUICK_INPUT,
	GUI_ID_LIBRARY_FILTER,
	GUI_ID_SEARCH_TOGGLE,
	GUI_ID_VIEW_CATALOG,
	GUI_ID_VIEW_LIBRARY,
	GUI_ID_VIEW_SETTINGS,
	GUI_ID_VIEW_DARK_MODE
};

enum GUI_FILE_COMMANDS
{
	GUI_ID_ADD_FILE = 1,
	GUI_ID_ADD_TAG,
	GUI_ID_ADD_ATTRIBUTE,
	GUI_ID_ADD_ENTITY
};

#endif
