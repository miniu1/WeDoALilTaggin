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
	wxButton* pAddEntityBtn;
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
	FileEntitiesPanelController* const pController = GetController();
	if (NULL == pController)
	{
		return;
	}

	if (NULL != m_pText)
	{
		m_pText->SetLabel(pController->Tr(STRING_ID::STR_FILE_ENTITIES_PANEL_TITLE));
	}
	if (NULL != m_pAddEntityBtn)
	{
		m_pAddEntityBtn->SetToolTip(pController->Tr(STRING_ID::STR_ENTITY_ADD_TOOLTIP));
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

void FileEntitiesPanel::ShowEntityCreationDialog(const wxString& sPrefillName)
{
	if (NULL == m_pSelectedFile)
	{
		return;
	}

	FileEntitiesPanelController* const pController = GetController();
	if (NULL == pController)
	{
		return;
	}

	wxSizer* pDiagSizer = new wxBoxSizer(wxVERTICAL);
	wxDialog* pEntityFormDiag = new wxDialog(
		this,
		wxID_ANY,
		pController->Tr(STRING_ID::STR_ENTITY_CREATION_TITLE),
		wxDefaultPosition,
		wxDefaultSize,
		wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER
	);

	wxSizer* pAttrNameSizer = new wxBoxSizer(wxHORIZONTAL);
	wxStaticText* pEntityNameText = new wxStaticText(pEntityFormDiag, wxID_ANY,
		pController->Tr(STRING_ID::STR_ENTITY_CREATION_NAME_LABEL));
	wxTextCtrl* pEntityNameInput = new wxTextCtrl(pEntityFormDiag, wxID_ANY);
	wxArrayString options;
	const std::vector<PEntity> pFileEntities = m_pSelectedFile->getEntities();
	for (int i = 0; i < (int)pFileEntities.size(); i++)
	{
		const wxString sName = EntityDisplayName(pFileEntities.at(i));
		if (!sName.IsEmpty())
		{
			options.Add(sName);
		}
	}
	pEntityNameInput->AutoComplete(options);
	if (!sPrefillName.IsEmpty())
	{
		pEntityNameInput->SetValue(sPrefillName);
	}
	pAttrNameSizer->Add(pEntityNameText, 0, wxLEFT | wxTOP | wxBOTTOM, 10);
	pAttrNameSizer->Add(pEntityNameInput, 1, wxGROW | wxALL, 10);

	wxSizer* pTagsInputSizer = new wxBoxSizer(wxVERTICAL);
	wxStaticText* pTagsLabel = new wxStaticText(pEntityFormDiag, wxID_ANY,
		pController->Tr(STRING_ID::STR_ENTITY_CREATION_TAGS_LABEL));
	wxFont font = pTagsLabel->GetFont();
	font.SetPointSize(12);
	pTagsLabel->SetFont(font);
	wxTextCtrl* pEntityTagsInput = new wxTextCtrl(
		pEntityFormDiag,
		wxID_ANY,
		pController->Tr(STRING_ID::STR_ENTITY_CREATION_TAGS_PLACEHOLDER),
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_MULTILINE
	);
	pTagsInputSizer->Add(pTagsLabel, 0, wxBOTTOM, 5);
	pTagsInputSizer->Add(pEntityTagsInput, 1, wxGROW);

	wxSizer* pAttrInputSizer = new wxBoxSizer(wxVERTICAL);
	wxStaticText* pAttrsLabel = new wxStaticText(pEntityFormDiag, wxID_ANY,
		pController->Tr(STRING_ID::STR_ENTITY_CREATION_ATTRS_LABEL));
	font = pAttrsLabel->GetFont();
	font.SetPointSize(12);
	pAttrsLabel->SetFont(font);
	wxTextCtrl* pAttrNames = new wxTextCtrl(
		pEntityFormDiag,
		wxID_ANY,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_MULTILINE
	);
	pAttrNames->SetEditable(false);
	wxButton* pAttrCreateBtn = new wxButton(pEntityFormDiag, GUI_ID_ENTITY_ADD_ATTR,
		pController->Tr(STRING_ID::STR_ENTITY_CREATION_CREATE_ATTR));

	pAttrInputSizer->Add(pAttrsLabel, 0, wxLEFT, 5);
	pAttrInputSizer->Add(pAttrNames, 1, wxGROW);
	pAttrInputSizer->Add(pAttrCreateBtn, 0, wxRIGHT | wxTOP | wxBOTTOM, 10);

	wxSizer* pButtonSizer2 = pEntityFormDiag->CreateButtonSizer(wxOK | wxCANCEL);

	pDiagSizer->Add(pAttrNameSizer, 0, wxGROW);
	pDiagSizer->Add(pTagsInputSizer, 0, wxGROW);
	pDiagSizer->Add(pAttrInputSizer, 0, wxGROW);
	pDiagSizer->Add(pButtonSizer2, 0, wxALIGN_RIGHT);
	pEntityFormDiag->SetSizer(pDiagSizer);
	pEntityFormDiag->Layout();
	pDiagSizer->Fit(pEntityFormDiag);

	bool bExitDialog = false;
	while (!bExitDialog)
	{
		const int nCommand = pEntityFormDiag->ShowModal();
		if (nCommand == wxID_OK)
		{
			/* Gather the raw input and hand model creation + persistence to
			   the controller, keeping TagManager out of the view. */
			std::vector<wxString> tagLines;
			for (int i = 0; i < pEntityTagsInput->GetNumberOfLines(); i++)
			{
				tagLines.push_back(pEntityTagsInput->GetLineText(i));
			}

			FileEntitiesPanelController* const pCtrl = GetController();
			if (NULL != pCtrl)
			{
				pCtrl->CreateEntityForFile(pEntityNameInput->GetValue(), tagLines);
			}
			pEntityFormDiag->Destroy();
			bExitDialog = true;
		}
		else if (nCommand == GUI_ID_ENTITY_ADD_ATTR)
		{
			/* Attribute creation from within the entity dialog is not wired yet. */
		}
		else
		{
			pEntityFormDiag->Destroy();
			bExitDialog = true;
		}
	}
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
