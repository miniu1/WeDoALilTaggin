/* wxWidgets Includes */
#include <wx/wx.h>
#include <wx/filedlg.h>
#include <wx/wfstream.h>
#include <wx/image.h>
#include <wx/bitmap.h>
#include <wx/string.h>
#include <wx/sizer.h>
#include <wx/grid.h>
#include <wx/colour.h>
#include <wx/brush.h>
#include <wx/event.h>
#include <wx/dialog.h>
#include <wx/arrstr.h>
#include <wx/statline.h>
#include <wx/stc/stc.h>
#include <wx/dnd.h>
#include <wx/settings.h>
#include <wx/utils.h>
#include <wx/weakref.h>
#include <wx/button.h>
#include <wx/textctrl.h>
#include <wx/srchctrl.h>
#include <wx/popupwin.h>
#include <wx/listbox.h>
#include <wx/wrapsizer.h>
#include <wx/dcbuffer.h>
#include <wx/artprov.h>
#include <wx/bmpbuttn.h>
#include <wx/busyinfo.h>

#include <algorithm>
#include <vector>
#include <string>
#include <fstream>
#include <direct.h>
#include <format>
#include <functional>
#include <utility>

#include "Top.h"
#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"
#include "File.h"

#include "Ai/AiTrainReviewDialog.h"
#include "Ai/CAiManager.h"
#include "Ai/DeepDanbooruTrainReviewPresenter.h"

#include "HistoryManager.h"
#include "Localization.h"
#include "Theme.h"
#include "ThemeWidgets.h"
#include "SearchEngine.h"
#include "SearchFilter.h"
#include "SearchResultsView.h"
#include "SearchResultsViewController.h"
#include "SearchWidgets.h"
#include "TagManager.h"
#include "TagDetailsView.h"
#include "ViewManager.h"
#include "ViewLayout.h"
#include "IModelProvider.h"
#include "ModelProvider.h"

/* Panel declarations extracted into their own headers. FilesPanel,
   FileInfoPanel, FileTagsPanel, FileAttributesPanel, FileEntitiesPanel, and
   ImageViewer have their own .cpp files and expose their declarations via
   headers so the extracted translation units can compose them. */
#include "UiIds.h"
#include "UiLayout.h"
#include "FilesPanel.h"
#include "FileInfoPanel.h"
#include "CatalogView.h"
#include "FileDetailsView.h"
#include "ImageViewer.h"

/* ========================================================================= */
/* ================================ Defines ================================ */
/* ========================================================================= */
#define LOGERR()

#define NEW_SCOPE


#define GUI_APP_TITLE        "Taggin"
#define GUI_NO_PARENT_WINDOW NULL

#define BUFFER_SIZE 128

/* Matches prior default window dimensions; frame cannot shrink below this. */
#define TAGGIN_FRAME_MIN_SIZE_DIM_PX   768
/* FILES_PANEL_THUMB_* layout constants now live in UiIds.h (shared with
   FilesPanel.cpp). */

#define DEEPDANBOORU_DATABASE_TABLE_NAME "posts"
#define DEEPDANBOORU_DATABASE_SELECT_SQL_QUERY(filename_no_ext) "SELECT * FROM " DEEPDANBOORU_DATABASE_TABLE_NAME " WHERE md5='" + filename_no_ext + "';"


/* NEW_FILES_FILEPATH now lives in UiIds.h (shared with FilesPanel.cpp). */

using namespace std;

/* GUI_IDS and GUI_FILE_COMMANDS enums now live in UiIds.h (shared with
   FilesPanel.cpp / FileInfoPanel.cpp). */

/* ========================================================================= */
/* ============================== Prototypes =============================== */
/* ========================================================================= */
/* DeepDanbooru / CLIP interrogation helpers now live in the DeepDanbooru
   module (see DeepDanbooru.h). */

//PFile   GetFile(const PFile pFile);

PEntity GetEntity(const PEntity pEntity);
PEntity GetEntity(const REntity rEntity);
PEntity GetEntity(const std::string& rEntityName);
PEntity GetEntity(const wxString& rEntityName);
PAttr   GetAttribute(const PAttr pAttr);
PAttr   GetAttribute(const RAttr rAttr);
PAttr   GetAttribute(const std::string& rAttrName);
PAttr   GetAttribute(const wxString& rAttrName);
PTag    GetTag(const PTag pTag);
PTag    GetTag(const RTag rTag);
PTag    GetTag(const std::string& rTag);
PTag    GetTag(const wxString& rTag);
Tag*    GetTag(const unsigned char* pszTagName);

Tag*    GetTagById(const ENTITY_ID_T unTagId);
Attr*   GetAttrById(const ENTITY_ID_T unAttrId);
Entity* GetEntityById(const ENTITY_ID_T unEntityId);

PTag    CreateTag(PTag pTag);
PTag    CreateTag(RTag rTag);
PTag    CreateTag(std::string& rTag);
PTag    CreateTag(wxString& rTag);
PAttr   CreateAttribute(PAttr pAttr);
PAttr   CreateAttribute(RAttr rAttr);
PAttr   CreateAttribute(std::string& rAttrName, std::vector<PTag>& rAttrVals);
PAttr   CreateAttribute(std::string& rAttrName, std::vector<std::string*>& rAttrVals);
PAttr   CreateAttribute(std::string& rAttrName, std::vector<wxString*>& rAttrVals);
PAttr   CreateAttribute(wxString& rAttrName, std::vector<PTag>& rAttrVals);
PAttr   CreateAttribute(PTag pAttrName, std::vector<PTag>& rAttrVals);
PAttr   CreateAttribute(RTag rAttrName, std::vector<PTag>& rAttrVals);
PEntity CreateEntity(PTag pTag);
PEntity CreateEntity(PTag pTag);
PEntity CreateEntity(PTag pTag);

/* ========================================================================= */
/* ============================== Definitions ============================== */
/* ========================================================================= */

PEntity GetEntity(const PEntity pEntity)
{
	Entity* pEntityRet = NULL;
	
	if (NULL != pEntity)
	{
		pEntityRet = GetEntity(*pEntity);
	}
	
	return pEntityRet;
}

Entity* GetEntity(const REntity rEntity)
{
	Entity* pEntityRet = NULL;

	const std::vector<PEntity>& entities = TagManager::instance().entities();
	for (auto it = entities.cbegin(); it != entities.cend(); it++)
	{
		if (*(*it) == rEntity)
		{
			pEntityRet = (*it);
			break;
		}
	}

	return pEntityRet;
}

PEntity GetEntity(const std::string rEntityName)
{
	PEntity pEntityRet = NULL;

	const std::vector<PEntity>& entities = TagManager::instance().entities();
	for (auto it = entities.cbegin(); it != entities.cend(); it++)
	{
		if (*(*it)->GetAttribute("name")->getName() == rEntityName)
		{
			pEntityRet = (*it);
			break;
		}
	}

	return pEntityRet;
}

PAttr GetAttribute(const PAttr pAttribute)
{
	PAttr pAttrRet = NULL;

	if (NULL != pAttribute)
	{
		pAttrRet = GetAttribute(*pAttribute);
	}

	return pAttrRet;
}

PAttr GetAttribute(const RAttr rAttribute)
{
	PAttr pAttrRet = NULL;

	const std::vector<PAttr>& attributes = TagManager::instance().attributes();
	for (auto it = attributes.cbegin(); it != attributes.cend(); it++) 
	{
		if (*(*it) == rAttribute) 
		{
			pAttrRet = (*it);
			break;
		}
	}

	return pAttrRet;
}

PAttr GetAttribute(const std::string& rAttrName)
{
	PAttr pAttrRet = NULL;

	const std::vector<PAttr>& attributes = TagManager::instance().attributes();
	for (auto it = attributes.cbegin(); it != attributes.cend(); it++)
	{
		if (*(*it)->getName() == rAttrName)
		{
			pAttrRet = (*it);
			break;
		}
	}

	return pAttrRet;
}

PTag GetTag(const PTag pTag)
{
	PTag pTagRet = NULL;

	if (NULL != pTag)
	{
		pTagRet = GetTag(*pTag);
	}

	return pTagRet;
}

PTag GetTag(const RTag rTag)
{
	PTag pTagRet = NULL;

	for (auto it = TagManager::instance().tags().cbegin(); it != TagManager::instance().tags().cend(); it++)
	{
		if (*(*it) == rTag)
		{
			pTagRet = (*it);
			break;
		}
	}

	return pTagRet;
}

PTag GetTag(const std::string& rTagName)
{
	PTag pTagRet = NULL;

	for (auto it = TagManager::instance().tags().cbegin(); it != TagManager::instance().tags().cend(); it++)
	{
		// Tags have an == operator for std::string
		if (*(*it) == rTagName)
		{
			pTagRet = (*it);
			break;
		}
	}

	return pTagRet;
}

Tag* GetTag(const unsigned char* pszTagName)
{
	Tag* pTagRet = NULL;

	if (NULL != pszTagName)
	{
		pTagRet = GetTag(std::string((const char*) pszTagName));
	}

	return pTagRet;
}

Tag* GetTagById(const ENTITY_ID_T unTagId)
{
	Tag* pTagRet = NULL;

	for (auto it = TagManager::instance().tags().cbegin(); it != TagManager::instance().tags().cend(); it++)
	{
		if ((*it)->GetId() == unTagId)
		{
			pTagRet = (*it);
			break;
		}
	}

	return pTagRet;
}

Attr* GetAttrById(const ENTITY_ID_T unAttrId)
{
	return TagManager::instance().getAttributeById(unAttrId);
}

Entity* GetEntityById(const ENTITY_ID_T unEntityId)
{
	return TagManager::instance().getEntityById(unEntityId);
}

Tag* CreateTag(Tag& rTag)
{
	return CreateTag(&rTag);
}

// TODO: Not sure if a copy should be made here
Tag* CreateTag(Tag* pTag)
{
	Tag* pTagRet = NULL;

	pTagRet = GetTag(pTag);
	if (NULL == pTagRet)
	{
		TagManager::instance().addTag(pTag);
		pTagRet = pTag;

		TagManager::instance().SaveTagToDatabase(pTag);
	}

	return pTagRet;
}

/**
 * This function either creates a new tag if it doesn't already exist and returns it, 
 * or it returns the address to the tag if it already exists.
 */
Tag* CreateTag(std::string sTag)
{
	Tag* pTagRet = NULL;
	
	pTagRet = GetTag(sTag);
	if (NULL == pTagRet)
	{
		pTagRet = CreateTag(new Tag(sTag));
	}

	return pTagRet;
}

PAttr CreateAttribute(PAttr pAttr)
{
	PAttr pAttrRet = NULL;

	pAttrRet = GetAttribute(pAttr);
	if (NULL == pAttrRet)
	{
		TagManager::instance().addAttribute(pAttr);
		pAttrRet = pAttr;
	}

	return pAttrRet;
}

PAttr CreateAttribute(PTag pAttrName, std::vector<PTag>& rAttrVals)
{
	PAttr pAttrRet = NULL;
	PAttr pTempAttr = NULL;

	pTempAttr = new Attr(pAttrName, rAttrVals);
	pAttrRet = GetAttribute(pTempAttr);
	if (NULL == pAttrRet)
	{
		TagManager::instance().addAttribute(pTempAttr);
		pAttrRet = pTempAttr;
	}
	else
	{
		delete pTempAttr;
		pTempAttr = NULL;
	}

	return pAttrRet;
}

/* ========================================================================= */
/* ============================== TagginFrame ============================== */
/* ========================================================================= */

/* FilesPanel::BuildInlineSearchBar / OnFilterIconClicked now live in
   FilesPanel.cpp. */

class TagginFrame : public wxFrame
{
public:
	TagginFrame(wxWindow* parent);
	~TagginFrame();

	/** Highlight the given thumbnail. Forwards into the catalog view; kept
	    on the frame because TagginApp's global click handler talks to the
	    frame, not the catalog. */
	void SetSelectedImageViewer(ImageViewer* pViewer);

	/** Route a thumbnail click with modifier keys into the catalog view. */
	void HandleThumbnailClick(ImageViewer* pViewer, bool bCtrl, bool bShift);

	/** Same as a successful File -> Add File for one path (used from menu and
	    drag-and-drop). Forwards to the catalog view. */
	void AddFileFromPath(const wxString& path);

private:
	void OnAddFile           (wxCommandEvent& rEvent);
	void OnExit              (wxCommandEvent& rEvent);
	void OnAbout             (wxCommandEvent& rEvent);
	void OnClick             (wxMouseEvent&   rEvent);
	void OnEnter             (wxMouseEvent&   rEvent);
	void OnTrainDeepDanbooru (wxCommandEvent& rEvent);
	void OnCharHook          (wxKeyEvent&     rEvent);
	void OnUndo              (wxCommandEvent& rEvent);
	void OnRedo              (wxCommandEvent& rEvent);
	/* View menu: switch the top-level browse view via the ViewManager. */
	void OnViewCatalog       (wxCommandEvent& rEvent);
	void OnViewLibrary       (wxCommandEvent& rEvent);
	void OnViewSettings      (wxCommandEvent& rEvent);
	void OnToggleDarkMode    (wxCommandEvent& rEvent);
	/* Toolbar search icon: reveal / collapse the global search bar. */
	void OnToggleSearchBar   (wxCommandEvent& rEvent);
	/* Drives the enabled state of the Edit > Undo / Redo menu items. */
	void OnUpdateUndo        (wxUpdateUIEvent& rEvent);
	void OnUpdateRedo        (wxUpdateUIEvent& rEvent);

	/* Refresh frame chrome (title, menus, tooltips) for the active language. */
	void UpdateFrameLabels();

	/* Refresh frame-owned chrome for the active theme. Content views self-theme
	   via ViewController listeners registered in Init(). */
	void ApplyFrameTheme();

	/* Sync visible file panels after Undo/Redo mutates in-memory state. */
	void RefreshAfterHistoryChange();

	/* Switch to the single-tag detail view (TagDetailsView) for pTag. No-op for
	   a NULL tag. Used by both the global search bar's suggestion popup and
	   the SearchResultsView tag rows. */
	void ShowTagDetails(PTag pTag);

	// TODO: ideally the frame doesn't own any views. if it needs to modify or update a view, a message should be sent instead.
	/* Frame owns only frame-level chrome now: the menu bar (+ handlers), the
	   status bar, and the application-wide search bar. The content views and
	   their shared sizer slot are owned by ViewLayout; the frame reaches the
	   concrete views only through that single owner (no cached duplicates) via
	   the Catalog() / Results() accessors below. */
	CatalogView*       Catalog() const
	{
		return (NULL != m_pLayout) ? m_pLayout->GetCatalogView() : NULL;
	}
	SearchResultsView* Results() const
	{
		return (NULL != m_pLayout) ? m_pLayout->GetSearchResultsView() : NULL;
	}

	wxBitmapButton*    m_pSearchToggleBtn;
	SearchBarPanel*    m_pSearchBarPanel;
	ViewLayout*        m_pLayout;
	IModelProvider*    m_pModels;
	LanguageListenerId m_languageListenerId;
	ThemeListenerId    m_themeListenerId;
};

/* CatalogView is declared in CatalogView.h (included above) and implemented
   in CatalogView.cpp. */

/* Drop target installed on the frame as a fallback for drops that land on
   chrome outside the catalog (e.g. the search bar row); it forwards to
   CatalogView::AddFileFromPath. The catalog's own panels install their own
   drop targets internally. */
class TagginFileDropTarget : public wxFileDropTarget
{
public:
	explicit TagginFileDropTarget(CatalogView* pCatalog) : m_pCatalog(pCatalog) {}

	bool OnDropFiles(wxCoord x, wxCoord y, const wxArrayString& filenames) override
	{
		if (NULL == m_pCatalog)
		{
			return false;
		}
		for (size_t i = 0; i < filenames.GetCount(); i++)
		{
			m_pCatalog->AddFileFromPath(filenames[i]);
		}
		return true;
	}

private:
	CatalogView* m_pCatalog;
};


void TagginFrame::SetSelectedImageViewer(ImageViewer* pViewer)
{
	CatalogView* const pCatalog = Catalog();
	if (NULL != pCatalog)
	{
		pCatalog->SetSelectedImageViewer(pViewer);
	}
}

void TagginFrame::HandleThumbnailClick(ImageViewer* pViewer, bool bCtrl, bool bShift)
{
	CatalogView* const pCatalog = Catalog();
	if (NULL != pCatalog)
	{
		pCatalog->HandleThumbnailClick(pViewer, bCtrl, bShift);
	}
}

void TagginFrame::OnEnter(wxMouseEvent& rEvent)
{
	wxLogMessage("Mouse motion detected!");
}

void TagginFrame::OnClick(wxMouseEvent& rEvent)
{
	wxLogMessage("Mouse click detected!");
}

void TagginFrame::OnExit(wxCommandEvent& rEvent)
{
	Close(true);
}

void TagginFrame::OnAbout(wxCommandEvent& rEvent)
{
	wxMessageBox(
		Localization::instance().GetString(STRING_ID::STR_ABOUT_MESSAGE),
		Localization::instance().GetString(STRING_ID::STR_ABOUT_TITLE),
		(wxOK | wxICON_INFORMATION)
	);
}

#define DEFAULT_DIR ""
#define DEFAULT_FILE ""
#define DEFAULT_WILDCARD "*"
void TagginFrame::AddFileFromPath(const wxString& path)
{
	CatalogView* const pCatalog = Catalog();
	if (NULL != pCatalog)
	{
		pCatalog->AddFileFromPath(path);
	}
}

void TagginFrame::OnAddFile(wxCommandEvent& rEvent)
{
	wxFileDialog addFileDialog(
		this, 
		Localization::instance().GetString(STRING_ID::STR_ADD_FILE_DIALOG_TITLE),
		DEFAULT_DIR, 
		DEFAULT_FILE, 
		DEFAULT_WILDCARD, 
		(wxFD_OPEN | wxFD_FILE_MUST_EXIST)
	);
	if (addFileDialog.ShowModal() == wxID_CANCEL)
	{
		wxLogInfo("User cancelled file selection");
	}
	else
	{
		AddFileFromPath(addFileDialog.GetPath());
	}
}

void TagginFrame::OnCharHook(wxKeyEvent& rEvent)
{
	/* Frame-level hook: defer the catalog-specific keys (Delete + arrow
	   navigation) to the catalog view, which self-guards on focus. */
	bool bSkipEvent = true;

	// TODO: ideally the frame has no knowledge of any concrete views, some sort of routing mechanism should be in place to 
	//       trickle the event down to the appropriate view
	CatalogView* const pCatalog = Catalog();
	if (NULL != pCatalog && pCatalog->HandleCharHook(rEvent))
	{
		bSkipEvent = false;
	}

	if (bSkipEvent)
	{
		rEvent.Skip();
	}
}

void TagginFrame::OnTrainDeepDanbooru(wxCommandEvent& rEvent)
{
	(void)rEvent;

	if (NULL == m_pModels)
	{
		return;
	}

	CDeepDanbooruTrainReviewPresenter Presenter(m_pModels->AiTraining());
	if (wxID_OK != AiTrainReviewDialog::ShowModal(this, Presenter))
	{
		return;
	}

	if (Presenter.IsTrainingBlocked())
	{
		return;
	}

	wxBusyInfo busy(
		Localization::instance().GetString(STRING_ID::STR_DD_TRAIN_BUSY),
		this);

	std::string sError;
	if (!Presenter.StartTraining(&sError))
	{
		wxLogError("%s", sError);
	}
}

// This is the actual main window frame
TagginFrame::TagginFrame(wxWindow* parent)
	: wxFrame(parent, wxID_ANY, wxEmptyString),
	  m_languageListenerId(0),
	  m_themeListenerId(0)
{
	const wxSize defaultFrame(TAGGIN_FRAME_MIN_SIZE_DIM_PX, TAGGIN_FRAME_MIN_SIZE_DIM_PX);
	SetMinSize(defaultFrame);
	SetSize(defaultFrame);

	/* Match the child panels' background so the padding around the divider
	   line does not show the default (gray) frame background as a band. */
	SetBackgroundColour(Theme::instance().Get(ColorRole::WindowBg));

	m_pLayout = NULL;
	m_pModels = NULL;

	const Localization& loc = Localization::instance();

	wxMenu* pMenuFile = new wxMenu();
	pMenuFile->Append(GUI_ID_ADD_FILE, loc.GetString(STRING_ID::STR_MENU_ADD_FILE));
	pMenuFile->AppendSeparator();
	pMenuFile->Append(wxID_EXIT);

	/* Standard Edit menu - using the wxID_UNDO / wxID_REDO stock IDs picks
	   up the platform's default labels and keyboard shortcuts (Ctrl+Z /
	   Ctrl+Y on Windows). */
	wxMenu* pMenuEdit = new wxMenu();
	pMenuEdit->Append(wxID_UNDO, loc.GetString(STRING_ID::STR_MENU_UNDO));
	pMenuEdit->Append(wxID_REDO, loc.GetString(STRING_ID::STR_MENU_REDO));

	/* View menu - switches between the top-level browse views. */
	wxMenu* pMenuView = new wxMenu();
	pMenuView->Append(GUI_ID_VIEW_CATALOG, loc.GetString(STRING_ID::STR_MENU_CATALOG));
	pMenuView->Append(GUI_ID_VIEW_LIBRARY, loc.GetString(STRING_ID::STR_MENU_LIBRARY));
	pMenuView->Append(GUI_ID_VIEW_SETTINGS, loc.GetString(STRING_ID::STR_MENU_SETTINGS));
	pMenuView->AppendSeparator();
	wxMenuItem* const pDarkModeItem = pMenuView->AppendCheckItem(
		GUI_ID_VIEW_DARK_MODE,
		loc.GetString(STRING_ID::STR_MENU_DARK_MODE));
	pDarkModeItem->Check(Theme::instance().IsDark());

	wxMenu* pMenuTrain = new wxMenu();
	pMenuTrain->Append(GUI_ID_TRAIN_DEEPDANBOORU,
		loc.GetString(STRING_ID::STR_MENU_TRAIN_DEEPDANBOORU));
	
	wxMenu* pMenuHelp = new wxMenu();
	pMenuHelp->Append(wxID_ABOUT);

	wxMenuBar* pMenuBar = new wxMenuBar();
	pMenuBar->Append(pMenuFile, loc.GetString(STRING_ID::STR_MENU_FILE));
	pMenuBar->Append(pMenuEdit, loc.GetString(STRING_ID::STR_MENU_EDIT));
	pMenuBar->Append(pMenuView, loc.GetString(STRING_ID::STR_MENU_VIEW));
	pMenuBar->Append(pMenuTrain, loc.GetString(STRING_ID::STR_MENU_TRAIN));
	pMenuBar->Append(pMenuHelp, loc.GetString(STRING_ID::STR_MENU_HELP));

	SetMenuBar(pMenuBar);

	CreateStatusBar();
	SetStatusText(loc.GetString(STRING_ID::STR_STATUS_DEFAULT));

	Bind(wxEVT_MENU, &TagginFrame::OnAddFile, this, GUI_ID_ADD_FILE);
	Bind(wxEVT_MENU, &TagginFrame::OnViewCatalog, this, GUI_ID_VIEW_CATALOG);
	Bind(wxEVT_MENU, &TagginFrame::OnViewLibrary, this, GUI_ID_VIEW_LIBRARY);
	Bind(wxEVT_MENU, &TagginFrame::OnViewSettings, this, GUI_ID_VIEW_SETTINGS);
	Bind(wxEVT_MENU, &TagginFrame::OnToggleDarkMode, this, GUI_ID_VIEW_DARK_MODE);
	Bind(wxEVT_MENU, &TagginFrame::OnTrainDeepDanbooru, this, GUI_ID_TRAIN_DEEPDANBOORU);
	Bind(wxEVT_MENU, &TagginFrame::OnAbout, this, wxID_ABOUT);
	Bind(wxEVT_MENU, &TagginFrame::OnExit,  this, wxID_EXIT);
	Bind(wxEVT_MENU, &TagginFrame::OnUndo,  this, wxID_UNDO);
	Bind(wxEVT_MENU, &TagginFrame::OnRedo,  this, wxID_REDO);
	Bind(wxEVT_UPDATE_UI, &TagginFrame::OnUpdateUndo, this, wxID_UNDO);
	Bind(wxEVT_UPDATE_UI, &TagginFrame::OnUpdateRedo, this, wxID_REDO);
	Bind(wxEVT_CHAR_HOOK, &TagginFrame::OnCharHook, this);

	/* Top-of-frame bar is a generic application-wide search input - it does
	   not filter the FilesPanel, so it does not need chips either. The bar
	   owns its own submit/cancel handling (and popup dismissal); we wire its
	   OnSubmit / OnCancel messages to the ViewManager once that exists, just
	   after the outer sizer is built below.

	   The bar is collapsed by default and revealed by a small search icon in
	   the top toolbar (mirrors the FilesPanel filter-icon affordance), so it
	   no longer occupies a permanent row. */
	// TODO: create a toolbar and put this inside it.
	m_pSearchToggleBtn = new wxBitmapButton(
		this, GUI_ID_SEARCH_TOGGLE,
		wxArtProvider::GetBitmap(wxART_FIND, wxART_BUTTON));
	m_pSearchToggleBtn->SetToolTip(
		loc.GetString(STRING_ID::STR_SEARCH_TOGGLE_TOOLTIP));
	m_pSearchToggleBtn->Bind(wxEVT_BUTTON, &TagginFrame::OnToggleSearchBar, this);

	m_pSearchBarPanel = new SearchBarPanel(this, /*bEnableChips=*/false);
	m_pSearchBarPanel->Hide();

	/* The content views (catalog, search results) and their shared sizer slot
	   are owned by ViewLayout. It builds every view (through ViewFactory)
	   parented to this frame; the frame reaches them only through the layout
	   (via Catalog() / Results()) rather than caching its own pointers. */
	m_pModels = new ModelProvider();
	m_pLayout = new ViewLayout(this, m_pModels);
	m_pLayout->Init();

	/* Result-row behaviour (drilling each row kind into its own read-only
	   detail view: Tag / Attribute / Entity / File) lives entirely in the
	   SearchResultsViewController now, so the frame no longer wires any
	   cross-view file-jump glue here. */

	/* Catalog selection feeds the frame's status bar: show the basename of
	   the file the user picks, and clear it when nothing is selected. The
	   controller drives this for every selection path (click, arrow nav,
	   programmatic SelectFile). */
	CatalogView* const pCatalog = Catalog();
	if (NULL != pCatalog)
	{
		pCatalog->SetOnFileSelected(
			[this, &loc](const std::vector<PFile>& rFiles) {
				if (rFiles.size() == 1u)
				{
					SetStatusText(wxString::FromUTF8(rFiles[0]->GetBaseName().c_str()));
				}
				else if (rFiles.size() > 1u)
				{
					SetStatusText(wxString::Format(
						loc.GetString(STRING_ID::STR_CATALOG_MULTI_SELECT_STATUS_FMT),
						static_cast<unsigned long>(rFiles.size())));
				}
				else
				{
					SetStatusText(wxEmptyString);
				}
			}
		);
	}

	/* Outer column: a thin top toolbar holding the search icon, then the
	   (collapsed) global search bar it reveals, then the layout's content
	   slot (which holds the mutually exclusive content views). */
	wxBoxSizer* pTopBar = new wxBoxSizer(wxHORIZONTAL);
	pTopBar->Add(m_pSearchToggleBtn, 0, wxALL, UI_LABEL_TIGHT_BOTTOM_PX);

	wxBoxSizer* pSizer = new wxBoxSizer(wxVERTICAL);
	pSizer->Add(pTopBar,                      0, wxEXPAND);
	pSizer->Add(m_pSearchBarPanel,            0, wxEXPAND);
	pSizer->Add(m_pLayout->GetContentSizer(), 1, wxEXPAND);

	SetSizer(pSizer);

	// TODO: feel like this shouldn't be needed, maybe viewlayout instead?
	/* Mediator that owns catalog <-> results view switching. It drives the
	   ViewLayout to show/hide views; the frame keeps ownership of its own
	   chrome (the global search bar and the relayout), updating it from the
	   OnViewChanged callback the mediator fires after each switch. */
	ViewManager::instance().Init(
		m_pLayout,
		[this](AppView view) {
			(void)view;
			/* The global search bar belongs to the frame and is reveal-on-
			   demand via the toolbar's search icon. Any view switch collapses
			   and clears it so a switch never leaves a stray, populated bar;
			   the user re-opens it with the icon when needed. */
			if (NULL != m_pSearchBarPanel)
			{
				m_pSearchBarPanel->ClearAll();
				m_pSearchBarPanel->Hide();
			}
			Layout();
		}
	);

	/* The global bar asks the mediator to switch views; it no longer needs
	   to know about the results view, and the frame no longer intercepts the
	   bar's raw text events (so the bar's own popup dismissal keeps working).
	   An empty submission or cancel is a "close" gesture - dismiss the current
	   view and return to whatever was beneath it (Catalog when at root). */
	m_pSearchBarPanel->SetOnSubmit(
		[](const wxString& sQuery) {
			if (sQuery.IsEmpty())
			{
				ViewManager::instance().DismissCurrentView();
				return;
			}
			SearchResultsArgs args;
			args.query = sQuery;
			ViewManager::instance().RequestView(AppView::SearchResults, &args);
		}
	);
	m_pSearchBarPanel->SetOnCancel(
		[]() {
			ViewManager::instance().DismissCurrentView();
		}
	);

	// TODO: events should be used instead of wiring callbacks to views from the frame?
	/* Picking a tag in the bar's suggestion popup opens that tag's detail
	   view rather than filtering by it. */
	m_pSearchBarPanel->SetOnTagActivated(
		[this](PTag pTag) {
			ShowTagDetails(pTag);
		}
	);

	/* Search bar stays collapsed until the user clicks the toolbar's search
	   icon; only the icon is shown by default. */

	/* Show the default view through the mediator so visibility + chrome have
	   a single owner (this also fires OnViewChanged for the initial state). */
	ViewManager::instance().RequestView(AppView::Catalog);

	/* Catalog panels install their own drop targets; this frame-level one is
	   a fallback for drops that land on chrome outside the catalog (e.g. the
	   search bar row). */
	SetDropTarget(new TagginFileDropTarget(Catalog()));

	m_themeListenerId = Theme::instance().AddThemeChangedListener(
		[this]() { ApplyFrameTheme(); });
	ApplyFrameTheme();

	m_languageListenerId = Localization::instance().AddLanguageChangedListener(
		[this]() { UpdateFrameLabels(); });
	UpdateFrameLabels();
}

void TagginFrame::ApplyFrameTheme()
{
	const Theme& theme = Theme::instance();
	SetBackgroundColour(theme.Get(ColorRole::WindowBg));

	if (wxMenuBar* const pMenuBar = GetMenuBar())
	{
		wxMenuItem* const pDarkMode = pMenuBar->FindItem(GUI_ID_VIEW_DARK_MODE);
		if (NULL != pDarkMode)
		{
			pDarkMode->Check(theme.IsDark());
		}
	}

	if (wxStatusBar* const pStatusBar = GetStatusBar())
	{
		ThemeWidgets::ApplyToWidget(pStatusBar, theme);
		pStatusBar->Refresh(false);
	}

	if (NULL != m_pSearchToggleBtn)
	{
		ThemeWidgets::ApplyToWidget(m_pSearchToggleBtn, theme);
		m_pSearchToggleBtn->Refresh(false);
	}

	if (NULL != m_pSearchBarPanel)
	{
		m_pSearchBarPanel->ApplyTheme();
	}

	Refresh(false);
}

void TagginFrame::UpdateFrameLabels()
{
	const Localization& loc = Localization::instance();

	SetTitle(loc.GetString(STRING_ID::STR_APP_TITLE));

	wxMenuBar* const pMenuBar = GetMenuBar();
	if (NULL != pMenuBar)
	{
		if (pMenuBar->GetMenuCount() >= 5)
		{
			pMenuBar->SetMenuLabel(0, loc.GetString(STRING_ID::STR_MENU_FILE));
			pMenuBar->SetMenuLabel(1, loc.GetString(STRING_ID::STR_MENU_EDIT));
			pMenuBar->SetMenuLabel(2, loc.GetString(STRING_ID::STR_MENU_VIEW));
			pMenuBar->SetMenuLabel(3, loc.GetString(STRING_ID::STR_MENU_TRAIN));
			pMenuBar->SetMenuLabel(4, loc.GetString(STRING_ID::STR_MENU_HELP));
		}

		wxMenu* const pMenuFile = pMenuBar->GetMenu(0);
		if (NULL != pMenuFile)
		{
			wxMenuItem* const pItem = pMenuFile->FindItem(GUI_ID_ADD_FILE);
			if (NULL != pItem)
			{
				pItem->SetItemLabel(loc.GetString(STRING_ID::STR_MENU_ADD_FILE));
			}
		}

		wxMenu* const pMenuEdit = pMenuBar->GetMenu(1);
		if (NULL != pMenuEdit)
		{
			wxMenuItem* const pUndo = pMenuEdit->FindItem(wxID_UNDO);
			wxMenuItem* const pRedo = pMenuEdit->FindItem(wxID_REDO);
			if (NULL != pUndo)
			{
				pUndo->SetItemLabel(HistoryManager::instance().GetUndoMenuLabel());
			}
			if (NULL != pRedo)
			{
				pRedo->SetItemLabel(HistoryManager::instance().GetRedoMenuLabel());
			}
		}

		wxMenu* const pMenuView = pMenuBar->GetMenu(2);
		if (NULL != pMenuView)
		{
			wxMenuItem* const pCatalog = pMenuView->FindItem(GUI_ID_VIEW_CATALOG);
			wxMenuItem* const pLibrary = pMenuView->FindItem(GUI_ID_VIEW_LIBRARY);
			wxMenuItem* const pSettings = pMenuView->FindItem(GUI_ID_VIEW_SETTINGS);
			wxMenuItem* const pDarkMode = pMenuView->FindItem(GUI_ID_VIEW_DARK_MODE);
			if (NULL != pCatalog)
			{
				pCatalog->SetItemLabel(loc.GetString(STRING_ID::STR_MENU_CATALOG));
			}
			if (NULL != pLibrary)
			{
				pLibrary->SetItemLabel(loc.GetString(STRING_ID::STR_MENU_LIBRARY));
			}
			if (NULL != pSettings)
			{
				pSettings->SetItemLabel(loc.GetString(STRING_ID::STR_MENU_SETTINGS));
			}
			if (NULL != pDarkMode)
			{
				pDarkMode->SetItemLabel(loc.GetString(STRING_ID::STR_MENU_DARK_MODE));
			}
		}

		wxMenu* const pMenuTrain = pMenuBar->GetMenu(3);
		if (NULL != pMenuTrain)
		{
			wxMenuItem* const pTrain = pMenuTrain->FindItem(GUI_ID_TRAIN_DEEPDANBOORU);
			if (NULL != pTrain)
			{
				pTrain->SetItemLabel(loc.GetString(STRING_ID::STR_MENU_TRAIN_DEEPDANBOORU));
			}
		}
	}

	if (NULL != GetStatusBar() && GetStatusBar()->GetStatusText().IsEmpty())
	{
		SetStatusText(loc.GetString(STRING_ID::STR_STATUS_DEFAULT));
	}

	if (NULL != m_pSearchToggleBtn)
	{
		m_pSearchToggleBtn->SetToolTip(
			loc.GetString(STRING_ID::STR_SEARCH_TOGGLE_TOOLTIP));
	}

	if (NULL != m_pSearchBarPanel)
	{
		m_pSearchBarPanel->UpdateLabels();
	}
}

TagginFrame::~TagginFrame()
{
	if (0 != m_languageListenerId)
	{
		Localization::instance().RemoveLanguageChangedListener(m_languageListenerId);
		m_languageListenerId = 0;
	}
	if (0 != m_themeListenerId)
	{
		Theme::instance().RemoveThemeChangedListener(m_themeListenerId);
		m_themeListenerId = 0;
	}
	delete m_pLayout;
	m_pLayout = NULL;
	delete m_pModels;
	m_pModels = NULL;
}

void TagginFrame::ShowTagDetails(PTag pTag)
{
	if (NULL == pTag)
	{
		return;
	}

	TagDetailsArgs args;
	args.pTag = pTag;
	ViewManager::instance().RequestView(AppView::TagDetails, &args);
}

void TagginFrame::OnUndo(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (HistoryManager::instance().Undo())
	{
		RefreshAfterHistoryChange();
		SetStatusText(Localization::instance().GetString(STRING_ID::STR_STATUS_UNDO));
	}
}

void TagginFrame::OnRedo(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (HistoryManager::instance().Redo())
	{
		RefreshAfterHistoryChange();
		SetStatusText(Localization::instance().GetString(STRING_ID::STR_STATUS_REDO));
	}
}

void TagginFrame::RefreshAfterHistoryChange()
{
	CatalogView* const pCatalog = Catalog();
	if (NULL != pCatalog)
	{
		pCatalog->RefreshThumbnails();
		pCatalog->RefreshSelectedFileInfo();
	}

	if (NULL != m_pLayout
		&& ViewManager::instance().CurrentView() == AppView::FileDetails)
	{
		FileDetailsView* const pDetails = m_pLayout->GetFileDetailsView();
		if (NULL != pDetails)
		{
			pDetails->Rebuild();
		}
	}
}

void TagginFrame::OnViewCatalog(wxCommandEvent& rEvent)
{
	(void)rEvent;
	ViewManager::instance().RequestView(AppView::Catalog);
}

void TagginFrame::OnViewLibrary(wxCommandEvent& rEvent)
{
	(void)rEvent;
	ViewManager::instance().RequestView(AppView::Library);
}

void TagginFrame::OnViewSettings(wxCommandEvent& rEvent)
{
	(void)rEvent;
	ViewManager::instance().RequestView(AppView::Settings);
}

void TagginFrame::OnToggleDarkMode(wxCommandEvent& rEvent)
{
	(void)rEvent;
	Theme& rTheme = Theme::instance();
	rTheme.SetMode(rTheme.IsDark() ? ThemeMode::Light : ThemeMode::Dark);
	Refresh();
}

void TagginFrame::OnToggleSearchBar(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL == m_pSearchBarPanel)
	{
		return;
	}
	const bool bShow = !m_pSearchBarPanel->IsShown();
	m_pSearchBarPanel->Show(bShow);
	if (bShow && NULL != m_pSearchBarPanel->GetSearchCtrl())
	{
		m_pSearchBarPanel->GetSearchCtrl()->SetFocus();
	}
	Layout();
}

void TagginFrame::OnUpdateUndo(wxUpdateUIEvent& rEvent)
{
	HistoryManager& history = HistoryManager::instance();
	rEvent.Enable(history.CanUndo());
	rEvent.SetText(history.GetUndoMenuLabel());
}

void TagginFrame::OnUpdateRedo(wxUpdateUIEvent& rEvent)
{
	HistoryManager& history = HistoryManager::instance();
	rEvent.Enable(history.CanRedo());
	rEvent.SetText(history.GetRedoMenuLabel());
}

/* ========================================================================= */
/* =============================== TagginApp =============================== */
/* ========================================================================= */
class TagginApp : public wxApp
{
public:
	bool OnInit() wxOVERRIDE;
	void OnClick(wxMouseEvent& rEvent);

	TagginFrame* m_pFrame;
private:
	
	DECLARE_EVENT_TABLE()
};

void TagginApp::OnClick(wxMouseEvent& rEvent)
{
	const wxObject*    pObject    = rEvent.GetEventObject();
	const wxClassInfo* pClassInfo = pObject->GetClassInfo();
	const wxChar*      pClassName = pClassInfo->GetClassName();

	if (pClassName == L"ImageViewer")
	{
		ImageViewer* image = wxDynamicCast(pObject, ImageViewer);
		m_pFrame->HandleThumbnailClick(
			image,
			rEvent.ControlDown(),
			rEvent.ShiftDown());
	}
	else
	{
		//wxLogMessage("Click!");
	}

	rEvent.Skip();
}

BEGIN_EVENT_TABLE(TagginApp, wxApp)
	EVT_LEFT_DOWN(TagginApp::OnClick)
END_EVENT_TABLE()

bool TagginApp::OnInit()
{
	bool bRet = false;

	/* Must run before the main frame (and thus FilesPanel) is built, so
	   wxImage::LoadFile in ImageViewer::SetImage can decode PNG/JPEG/WebP/etc. */
	wxInitAllImageHandlers();

	// TODO: these guys should all have init functions, and we should be calling that instead.
	//       perhaps we can loop through all managers and just call init() on them?
	TagManager::instance().LoadAllFromDatabase();
	CAiManager::instance().LoadPendingFromDisk();
	Localization::instance().Init();
	Theme::instance().Load();

	m_pFrame = new TagginFrame(this->GetTopWindow());

	bRet = m_pFrame->Show();

	return bRet;
}

wxIMPLEMENT_APP(TagginApp);

