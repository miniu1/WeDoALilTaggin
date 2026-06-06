#include "FileEntitiesPanel.h"

#include <wx/wx.h>

#include <vector>

#include "Attribute.h"
#include "Entity.h"
#include "Tag.h"
#include "UiIds.h"

IMPLEMENT_DYNAMIC_CLASS(FileEntitiesPanel, wxPanel);

BEGIN_EVENT_TABLE(FileEntitiesPanel, wxPanel)
	EVT_SIZE(FileEntitiesPanel::OnSize)
	EVT_BUTTON(GUI_ADD_ENTITY_BUTTON_ID, FileEntitiesPanel::OnAddEntityBtnClick)
END_EVENT_TABLE()

FileEntitiesPanel::FileEntitiesPanel() : FileEntitiesPanel(NULL)
{
}

FileEntitiesPanel::FileEntitiesPanel(wxWindow* pParent) : BaseView(pParent)
{
	m_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pText = new wxStaticText(this, wxID_ANY, "Entities");
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);
	m_pEntitiesList = new wxListBox(this, wxID_ANY);
	m_pAddEntityBtn = new wxButton(this, GUI_ADD_ENTITY_BUTTON_ID, "Add Entity");
	m_pSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pSizer->Add(m_pEntitiesList, 1, wxGROW);
	m_pSizer->Add(m_pAddEntityBtn);
	SetSizer(m_pSizer);

	Layout();
	Refresh();
	Update();
}

PFile FileEntitiesPanel::GetSelectedFile(void)
{
	return m_pSelectedFile;
}

void FileEntitiesPanel::SetSelectedFile(PFile file)
{
	m_pSelectedFile = file;
}

void FileEntitiesPanel::OnAddEntityBtnClick(wxCommandEvent& rEvent)
{
	if (NULL != m_pSelectedFile)
	{
		wxSizer* pDiagSizer = new wxBoxSizer(wxVERTICAL);
		wxDialog* pEntityFormDiag = new wxDialog(
			this,
			wxID_ANY,
			"Create Entity",
			wxDefaultPosition,
			wxDefaultSize,
			wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER
		);

		wxSizer* pAttrNameSizer = new wxBoxSizer(wxHORIZONTAL);
		wxStaticText* pEntityNameText = new wxStaticText(pEntityFormDiag, wxID_ANY, "Enter Entity Name:");
		wxTextCtrl* pEntityNameInput = new wxTextCtrl(pEntityFormDiag, wxID_ANY);
		wxArrayString options;
		const std::vector<PEntity> pFileEntities = m_pSelectedFile->getEntities();
		PEntity pCurrentEntity = NULL;
		options.Add("test1");
		options.Add("test2");
		options.Add("test3");
		for (int i = 0; i < (int)pFileEntities.size(); i++)
		{
			pCurrentEntity = pFileEntities.at(i);
			options.Add(pCurrentEntity->getAttribute("name")->getVals().front()->getName());
		}
		pEntityNameInput->AutoComplete(options);
		pAttrNameSizer->Add(pEntityNameText, 0, wxLEFT | wxTOP | wxBOTTOM, 10);
		pAttrNameSizer->Add(pEntityNameInput, 1, wxGROW | wxALL, 10);

		wxSizer* pTagsInputSizer = new wxBoxSizer(wxVERTICAL);
		wxStaticText* pTagsLabel = new wxStaticText(pEntityFormDiag, wxID_ANY, "Tags");
		wxFont font = pTagsLabel->GetFont();
		font.SetPointSize(12);
		pTagsLabel->SetFont(font);
		wxTextCtrl* pEntityTagsInput = new wxTextCtrl(
			pEntityFormDiag,
			wxID_ANY,
			"Enter Tags here",
			wxDefaultPosition,
			wxDefaultSize,
			wxTE_MULTILINE
		);
		pTagsInputSizer->Add(pTagsLabel, 0, wxBOTTOM, 5);
		pTagsInputSizer->Add(pEntityTagsInput, 1, wxGROW);

		wxSizer* pAttrInputSizer = new wxBoxSizer(wxVERTICAL);
		wxStaticText* pAttrsLabel = new wxStaticText(pEntityFormDiag, wxID_ANY, "Attributes");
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
		wxButton* pAttrCreateBtn = new wxButton(pEntityFormDiag, GUI_ID_ENTITY_ADD_ATTR, "Create Attribute");

		pAttrInputSizer->Add(pAttrsLabel, 0, wxLEFT, 5);
		pAttrInputSizer->Add(pAttrNames, 1, wxGROW);
		pAttrInputSizer->Add(pAttrCreateBtn, 0, wxRIGHT | wxTOP | wxBOTTOM, 10);

		wxSizer* pButtonSizer2 = pEntityFormDiag->CreateButtonSizer(wxOK | wxCANCEL);

		pDiagSizer->Add(pAttrNameSizer, 0, wxGROW);
		pDiagSizer->Add(pTagsInputSizer, 0, wxGROW);
		pDiagSizer->Add(pAttrInputSizer, 0, wxGROW);
		pDiagSizer->Add(pButtonSizer2, 0, wxALIGN_RIGHT);
		pEntityFormDiag->SetSizer(pDiagSizer);
		Layout();
		pDiagSizer->Fit(pEntityFormDiag);

		bool bExitDialog = false;
		while (!bExitDialog)
		{
			const int nCommand = pEntityFormDiag->ShowModal();
			if (nCommand == wxID_OK)
			{
				PEntity pNewEntity = new Entity();

				for (int i = 0; i < pEntityTagsInput->GetNumberOfLines(); i++)
				{
					pNewEntity->addTag(new Tag(pEntityTagsInput->GetLineText(i).ToStdString()));
				}

				pNewEntity->addAttribute(
					new Attribute("name", pEntityNameInput->GetValue().ToStdString())
				);

				m_pSelectedFile->addEntity(pNewEntity);
				PopulateEntities(m_pSelectedFile);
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
	rEvent.Skip();
}

void FileEntitiesPanel::PopulateEntities(PFile file)
{
	m_pEntitiesList->Clear();
	if (NULL == file)
	{
		return;
	}

	wxArrayString EntityNamesArray;
	const std::vector<PEntity> entities = file->getEntities();
	for (int i = 0; i < (int)entities.size(); i++)
	{
		EntityNamesArray.Add(entities.at(i)->getAttribute("name")->getVals().front()->getName());
	}

	if (EntityNamesArray.size() > 0)
	{
		m_pEntitiesList->InsertItems(EntityNamesArray, 0);
	}
}

void FileEntitiesPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}
