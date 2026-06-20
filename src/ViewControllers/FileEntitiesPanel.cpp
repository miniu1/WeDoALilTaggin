#include "FileEntitiesPanel.h"

#include <wx/wx.h>
#include <wx/bmpbuttn.h>
#include <wx/statline.h>

#include <vector>

#include "Attribute.h"
#include "Entity.h"
#include "FileEntitiesPanelController.h"
#include "UiIds.h"

namespace {

/* Safely extract an entity's display name (its "name" attribute's first
   value). Returns an empty string when any link in the chain is missing. */
static wxString EntityDisplayName(PEntity pEntity)
{
	if (NULL == pEntity)
	{
		return wxEmptyString;
	}
	PAttr pNameAttr = pEntity->GetAttribute("name");
	if (NULL == pNameAttr || pNameAttr->getVals().empty())
	{
		return wxEmptyString;
	}
	const PTag pNameTag = pNameAttr->getVals().front();
	if (NULL == pNameTag)
	{
		return wxEmptyString;
	}
	return wxString(pNameTag->getName());
}

} /* anonymous namespace */

IMPLEMENT_DYNAMIC_CLASS(FileEntitiesPanel, wxPanel);

BEGIN_EVENT_TABLE(FileEntitiesPanel, wxPanel)
	EVT_SIZE(FileEntitiesPanel::OnSize)
	EVT_TEXT_ENTER(GUI_ID_FILE_ENTITIES_QUICK_INPUT, FileEntitiesPanel::OnEntityQuickInputEnter)
	EVT_BUTTON(GUI_ADD_ENTITY_BUTTON_ID, FileEntitiesPanel::OnAddEntityBtnClick)
END_EVENT_TABLE()

FileEntitiesPanel::FileEntitiesPanel() : Base(NULL)
{
	/* wxWidgets dynamic-class default only; real instances use
	   FileEntitiesPanel(parent) + FinishInit(pModels). */
}

FileEntitiesPanel::FileEntitiesPanel(wxWindow* pParent) : Base(pParent)
{
	m_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pText = new wxStaticText(this, wxID_ANY, wxEmptyString);
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);
	m_pEntitiesList = new wxListBox(this, wxID_ANY);
	m_pEntityInput = new wxTextCtrl(
		this,
		GUI_ID_FILE_ENTITIES_QUICK_INPUT,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_PROCESS_ENTER);
	m_pSizer->Add(m_pText, 0, wxGROW | wxTOP | wxBOTTOM, 3);
	m_pSizer->Add(m_pEntitiesList, 1, wxGROW);
	m_pSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, 3);
	m_pSizer->Add(m_pEntityInput, 0, wxGROW | wxBOTTOM, 3);
	wxImage addImage(wxT("icons/add.png"), wxBITMAP_TYPE_PNG);
	if (addImage.IsOk())
	{
		const int nIcon = 16;
		addImage.Rescale(nIcon, nIcon, wxIMAGE_QUALITY_HIGH);
		m_pAddEntityBtn = new wxBitmapButton(
			this, GUI_ADD_ENTITY_BUTTON_ID, wxBitmap(addImage),
			wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
	}
	else
	{
		m_pAddEntityBtn = new wxButton(
			this,
			GUI_ADD_ENTITY_BUTTON_ID,
			wxT("+"),
			wxDefaultPosition,
			wxDefaultSize,
			wxBU_EXACTFIT);
	}
	m_pSizer->Add(m_pAddEntityBtn, 0, wxALIGN_LEFT | wxBOTTOM, 3);
	SetSizer(m_pSizer);

	/* Delete key on the list removes the highlighted entity from the file. */
	m_pEntitiesList->Bind(wxEVT_KEY_DOWN, &FileEntitiesPanel::OnEntityListKeyDown, this);
}

void FileEntitiesPanel::UpdateLabels()
{
	if (NULL != m_pText)
	{
		m_pText->SetLabel(GetString(STRING_ID::STR_FILE_ENTITIES_PANEL_TITLE));
	}
	if (NULL != m_pAddEntityBtn)
	{
		m_pAddEntityBtn->SetToolTip(GetString(STRING_ID::STR_ENTITY_ADD_TOOLTIP));
	}
}

ViewController* FileEntitiesPanel::CreateViewController(IModelProvider* pModels)
{
	/* Controller owns this panel's behaviour; BaseView deletes it with the
	   panel. */
	return new FileEntitiesPanelController(this, pModels);
}

void FileEntitiesPanel::FinishInit(IModelProvider* pModels)
{
	/* Create + initialise the controller, then seed the autocomplete (whose
	   options are sourced from the controller). */
	BaseView::FinishInit(pModels);
	RefreshEntityInputAutocomplete();

	Layout();
	Refresh();
	Update();
}

void FileEntitiesPanel::RefreshEntityInputAutocomplete()
{
	if (NULL == m_pEntityInput)
	{
		return;
	}
	FileEntitiesPanelController* const pController = GetController();
	if (NULL == pController)
	{
		return;
	}
	m_pEntityInput->AutoComplete(pController->BuildEntityAutocompleteOptions());
}

void FileEntitiesPanel::ClearQuickInput()
{
	if (NULL != m_pEntityInput)
	{
		m_pEntityInput->Clear();
	}
}

PFile FileEntitiesPanel::GetSelectedFile(void)
{
	return m_pSelectedFile;
}

void FileEntitiesPanel::SetSelectedFile(PFile file)
{
	m_pSelectedFile = file;
}

void FileEntitiesPanel::OnEntityQuickInputEnter(wxCommandEvent& rEvent)
{
	(void)rEvent;
	FileEntitiesPanelController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleQuickInputSubmit(m_pEntityInput->GetValue());
	}
}

void FileEntitiesPanel::OnAddEntityBtnClick(wxCommandEvent& rEvent)
{
	(void)rEvent;
	FileEntitiesPanelController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleAddEntityViaDialog();
	}
}

void FileEntitiesPanel::OnEntityListKeyDown(wxKeyEvent& rEvent)
{
	if (WXK_DELETE == rEvent.GetKeyCode())
	{
		FileEntitiesPanelController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleDeleteEntity(m_pEntitiesList->GetSelection());
		}
		return;
	}
	rEvent.Skip();
}

void FileEntitiesPanel::PopulateEntities(PFile file)
{
	m_pEntitiesList->Clear();
	if (NULL == file)
	{
		if (NULL != m_pEntityInput)
		{
			m_pEntityInput->Clear();
		}
		RefreshEntityInputAutocomplete();
		return;
	}

	wxArrayString EntityNamesArray;
	const std::vector<PEntity> entities = file->getEntities();
	for (int i = 0; i < (int)entities.size(); i++)
	{
		const wxString sName = EntityDisplayName(entities.at(i));
		if (!sName.IsEmpty())
		{
			EntityNamesArray.Add(sName);
		}
	}

	if (EntityNamesArray.size() > 0)
	{
		m_pEntitiesList->InsertItems(EntityNamesArray, 0);
	}
	if (NULL != m_pEntityInput)
	{
		m_pEntityInput->Clear();
	}
	RefreshEntityInputAutocomplete();
}

void FileEntitiesPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}
