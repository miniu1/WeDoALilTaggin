#include "FileInfoPanel.h"

#include <wx/wx.h>

#include <vector>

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

void FileInfoPanel::SetSelectedFiles(const std::vector<PFile>& rFiles)
{
	m_selectedFiles = rFiles;
	m_pTagsPanel->SetSelectedFiles(rFiles);
	m_pAttrsPanel->SetSelectedFiles(rFiles);
	m_pEntitiesPanel->SetSelectedFiles(rFiles);
}

void FileInfoPanel::SetSelectedFile(PFile pFile)
{
	if (NULL == pFile)
	{
		SetSelectedFiles(std::vector<PFile>());
	}
	else
	{
		SetSelectedFiles(std::vector<PFile>(1, pFile));
	}
}

PFile FileInfoPanel::GetSelectedFile() const
{
	const std::vector<PFile> files = GetSelectedFiles();
	if (files.empty())
	{
		return NULL;
	}
	return files.front();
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
		DisplayTagsInfoBasedOnFiles(std::vector<PFile>());
	}
	else
	{
		DisplayTagsInfoBasedOnFiles(std::vector<PFile>(1, pFile));
	}
}

void FileInfoPanel::DisplayTagsInfoBasedOnFiles(const std::vector<PFile>& rFiles)
{
	SetSelectedFiles(rFiles);
	if (rFiles.empty())
	{
		m_pTagsPanel->PopulateTags(std::vector<PFile>());
		m_pAttrsPanel->PopulateAttributes(std::vector<PFile>());
		m_pEntitiesPanel->PopulateEntities(std::vector<PFile>());
		return;
	}

	m_pTagsPanel->PopulateTags(rFiles);
	m_pAttrsPanel->PopulateAttributes(rFiles);
	m_pEntitiesPanel->PopulateEntities(rFiles);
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
	  m_pEntitiesPanel(NULL)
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

void FileInfoPanel::UpdateLabels()
{
	if (NULL != m_pTagsPanel)
	{
		m_pTagsPanel->UpdateLabels();
	}
	if (NULL != m_pAttrsPanel)
	{
		m_pAttrsPanel->UpdateLabels();
	}
	if (NULL != m_pEntitiesPanel)
	{
		m_pEntitiesPanel->UpdateLabels();
	}
}

FileInfoPanel::~FileInfoPanel()
{
}
