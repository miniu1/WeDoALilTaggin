#include "FileInfoPanel.h"

#include <wx/wx.h>

#include "ImageViewer.h"
#include "FileTagsPanel.h"
#include "FileAttributesPanel.h"
#include "FileEntitiesPanel.h"
#include "FileInfoPanelController.h"
#include "Tag.h"

/* ========================================================================= */
/* ============================= FileInfoPanel ============================= */
/* ========================================================================= */
/* Declaration in FileInfoPanel.h; method bodies follow. */

BEGIN_EVENT_TABLE(FileInfoPanel, wxPanel)

	EVT_PAINT(FileInfoPanel::PaintEvent)
	EVT_SIZE(FileInfoPanel::OnSize)
	//EVT_BUTTON(GUI_ADD_TAG_BUTTON_ID, FileInfoPanel::OnAddTagBtnClick)

END_EVENT_TABLE()

void FileInfoPanel::SetSelectedFile(PFile pFile)
{
	m_pSelectedFile = pFile;
	m_pTagsPanel->SetSelectedFile(pFile);
	m_pAttrsPanel->SetSelectedFile(pFile);
	m_pEntitiesPanel->SetSelectedFile(pFile);
}

void FileInfoPanel::OnAddTagBtnClick(wxCommandEvent& rEvent)
{
	/* Passive view: forward the user's intent to the controller, which owns
	   the prompt-and-mutate logic. */
	FileInfoPanelController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleAddTagRequest();
	}
	rEvent.Skip();
}

void FileInfoPanel::DisplayTagsInfoBasedOnFile(PFile pFile)
{
	if (NULL == pFile)
	{
		SetSelectedFile(NULL);
		m_pTagsPanel->PopulateTags(NULL);
		m_pAttrsPanel->PopulateAttributes(NULL);
		m_pEntitiesPanel->PopulateEntities(NULL);
	}
	else
	{
		SetSelectedFile(pFile);
		m_pTagsPanel->PopulateTags(pFile);
		m_pAttrsPanel->PopulateAttributes(pFile);
		m_pEntitiesPanel->PopulateEntities(pFile);
	}
}

void FileInfoPanel::Render(wxDC& dc)
{
}

void FileInfoPanel::PaintEvent(wxPaintEvent& event)
{
	wxPaintDC dc(this);
	Render(dc);
}

void FileInfoPanel::PaintNow()
{
	wxClientDC dc(this);
	Render(dc);
}

void FileInfoPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}

void FileInfoPanel::AddTag(PTag tag)
{

}

void FileInfoPanel::AddAttr(PAttr attr)
{

}

void FileInfoPanel::AddEntity(PEntity entity)
{

}

FileInfoPanel::FileInfoPanel(wxWindow* pParent)
	: Base(pParent),
	  m_pText(NULL),
	  m_pSizer(NULL),
	  m_pTagsList(NULL),
	  m_pAttrsList(NULL),
	  m_pEntitiesList(NULL),
	  m_pTagsPanel(NULL),
	  m_pAttrsPanel(NULL),
	  m_pEntitiesPanel(NULL),
	  m_pSelectedFile(NULL)
{
	/* The model-backed child panels are built in FinishInit, once the
	   provider is available. */
}

void FileInfoPanel::FinishInit(IModelProvider* pModels)
{
	/* Build the child panels now that the provider is in hand, before the
	   base wires up this panel's controller. */
	m_pSizer = new wxBoxSizer(wxVERTICAL);

	m_pTagsPanel = new FileTagsPanel(this);
	m_pAttrsPanel = new FileAttributesPanel(this);
	m_pEntitiesPanel = new FileEntitiesPanel(this);

	/* Proportion 1:1:1 splits only the space left after each child's minimum height.
	   FileTagsPanel has more fixed chrome (input, buttons, divider), so without this
	   its minimum is taller and the three stripes look uneven. */
	const wxSize equalPanelMinSize(-1, 0);
	m_pTagsPanel->SetMinSize(equalPanelMinSize);
	m_pAttrsPanel->SetMinSize(equalPanelMinSize);
	m_pEntitiesPanel->SetMinSize(equalPanelMinSize);

	m_pSizer->Add(m_pTagsPanel, 1, wxEXPAND);
	m_pSizer->Add(m_pAttrsPanel, 1, wxEXPAND);
	m_pSizer->Add(m_pEntitiesPanel, 1, wxEXPAND);

	SetSizer(m_pSizer);

	/* Thread the provider into each child panel via FinishInit (the same hook
	   the factory uses for top-level views), so each builds and initialises its
	   own controller without keeping the provider itself. */
	m_pTagsPanel->FinishInit(pModels);
	m_pAttrsPanel->FinishInit(pModels);
	m_pEntitiesPanel->FinishInit(pModels);

	/* Selection updates arrive via CatalogViewController, which calls
	   DisplayTagsInfoBasedOnFile - this panel no longer subscribes to the
	   FilesPanel itself. */

	/* Create + initialise this panel's controller (owns the add-tag flow). */
	BaseView::FinishInit(pModels);

	Layout();
	Refresh();
	Update();
}

ViewController* FileInfoPanel::CreateViewController(IModelProvider* pModels)
{
	/* Controller owns this panel's input behaviour (e.g. the add-tag flow).
	   BaseView takes ownership and deletes it with the panel. */
	return new FileInfoPanelController(this, pModels);
}

FileInfoPanel::~FileInfoPanel()
{
}
