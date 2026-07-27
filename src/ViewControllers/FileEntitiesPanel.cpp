#include "FileEntitiesPanel.h"

#include <wx/wx.h>
#include <wx/bmpbuttn.h>
#include <wx/statline.h>

#include <algorithm>
#include <set>
#include <vector>

#include "Attribute.h"
#include "Entity.h"
#include "FileEntitiesPanelController.h"
#include "UiIds.h"
#include "UiLayout.h"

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

std::set<wxString> EntityNamesOnFile(PFile pFile)
{
	std::set<wxString> names;
	if (NULL == pFile)
	{
		return names;
	}
	const std::vector<PEntity>& rEntities = pFile->getEntities();
	for (size_t i = 0; i < rEntities.size(); ++i)
	{
		const wxString sName = EntityDisplayName(rEntities[i]);
		if (!sName.IsEmpty())
		{
			names.insert(sName);
		}
	}
	return names;
}

std::vector<wxString> IntersectEntityNames(const std::vector<PFile>& rFiles)
{
	if (rFiles.empty())
	{
		return std::vector<wxString>();
	}

	std::set<wxString> intersection = EntityNamesOnFile(rFiles[0]);
	for (size_t f = 1; f < rFiles.size(); ++f)
	{
		const std::set<wxString> onFile = EntityNamesOnFile(rFiles[f]);
		std::set<wxString> next;
		for (std::set<wxString>::const_iterator it = intersection.begin();
			it != intersection.end();
			++it)
		{
			if (onFile.find(*it) != onFile.end())
			{
				next.insert(*it);
			}
		}
		intersection.swap(next);
	}

	return std::vector<wxString>(intersection.begin(), intersection.end());
}

PEntity FindEntityOnFileByName(PFile pFile, const wxString& sName)
{
	if (NULL == pFile)
	{
		return NULL;
	}
	const std::vector<PEntity>& rEntities = pFile->getEntities();
	for (size_t i = 0; i < rEntities.size(); ++i)
	{
		if (EntityDisplayName(rEntities[i]) == sName)
		{
			return rEntities[i];
		}
	}
	return NULL;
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

FileEntitiesPanel::FileEntitiesPanel(wxWindow* pParent)
	: Base(pParent),
	  m_pSizer(NULL),
	  m_pEntitiesList(NULL),
	  m_pEntityInput(NULL),
	  m_pText(NULL),
	  m_pAddEntityBtn(NULL)
{
}

void FileEntitiesPanel::BuildWidgets()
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
	m_pSizer->Add(m_pText, 0, wxGROW | wxTOP | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);
	m_pSizer->Add(m_pEntitiesList, 1, wxGROW);
	m_pSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);
	m_pSizer->Add(m_pEntityInput, 0, wxGROW | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);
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
	m_pSizer->Add(m_pAddEntityBtn, 0, wxALIGN_LEFT | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);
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
	RefreshEntityInputAutocomplete();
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
	const std::vector<PFile> files = GetSelectedFiles();
	if (files.empty())
	{
		return NULL;
	}
	return files.front();
}

void FileEntitiesPanel::SetSelectedFiles(const std::vector<PFile>& rFiles)
{
	m_selectedFiles = rFiles;
}

void FileEntitiesPanel::SetSelectedFile(PFile file)
{
	if (NULL == file)
	{
		SetSelectedFiles(std::vector<PFile>());
	}
	else
	{
		SetSelectedFiles(std::vector<PFile>(1, file));
	}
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
	if (NULL == file)
	{
		PopulateEntities(std::vector<PFile>());
	}
	else
	{
		PopulateEntities(std::vector<PFile>(1, file));
	}
}

void FileEntitiesPanel::PopulateEntities(const std::vector<PFile>& rFiles)
{
	m_pEntitiesList->Clear();
	if (rFiles.empty())
	{
		if (NULL != m_pEntityInput)
		{
			m_pEntityInput->Clear();
		}
		RefreshEntityInputAutocomplete();
		return;
	}

	std::vector<wxString> names = IntersectEntityNames(rFiles);
	std::sort(names.begin(), names.end());
	wxArrayString entityNamesArray;
	for (size_t i = 0; i < names.size(); ++i)
	{
		entityNamesArray.Add(names[i]);
	}

	if (!entityNamesArray.IsEmpty())
	{
		m_pEntitiesList->InsertItems(entityNamesArray, 0);
	}
	if (NULL != m_pEntityInput)
	{
		m_pEntityInput->Clear();
	}
	RefreshEntityInputAutocomplete();
}

wxString FileEntitiesPanel::GetEntitiesListString(int nSelection) const
{
	if (NULL == m_pEntitiesList || wxNOT_FOUND == nSelection)
	{
		return wxEmptyString;
	}
	return m_pEntitiesList->GetString(static_cast<unsigned int>(nSelection));
}

void FileEntitiesPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}
