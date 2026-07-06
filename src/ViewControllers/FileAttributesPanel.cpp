#include "FileAttributesPanel.h"

#include <wx/wx.h>
#include <wx/statline.h>
#include <wx/bmpbuttn.h>

#include <algorithm>
#include <set>
#include <vector>

#include "Attribute.h"
#include "FileAttributesPanelController.h"
#include "UiIds.h"
#include "UiLayout.h"

namespace {

std::set<wxString> AttributeDisplaysOnFile(PFile pFile)
{
	std::set<wxString> displays;
	if (NULL == pFile)
	{
		return displays;
	}
	const std::vector<PAttr>& rAttrs = pFile->getAttributes();
	for (size_t i = 0; i < rAttrs.size(); ++i)
	{
		const wxString sDisplay =
			FileAttributesPanelController::FormatAttrDisplay(rAttrs[i]);
		if (!sDisplay.IsEmpty())
		{
			displays.insert(sDisplay);
		}
	}
	return displays;
}

std::vector<wxString> IntersectAttributeDisplays(const std::vector<PFile>& rFiles)
{
	if (rFiles.empty())
	{
		return std::vector<wxString>();
	}

	std::set<wxString> intersection = AttributeDisplaysOnFile(rFiles[0]);
	for (size_t f = 1; f < rFiles.size(); ++f)
	{
		const std::set<wxString> onFile = AttributeDisplaysOnFile(rFiles[f]);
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

} /* anonymous namespace */

BEGIN_EVENT_TABLE(FileAttributesPanel, wxPanel)
	EVT_SIZE(FileAttributesPanel::OnSize)
	EVT_TEXT_ENTER(GUI_ID_FILE_ATTRS_QUICK_INPUT, FileAttributesPanel::OnAttrQuickInputEnter)
	EVT_BUTTON(GUI_ADD_ATTR_BUTTON_ID, FileAttributesPanel::OnAddAttrBtnClick)
END_EVENT_TABLE()

FileAttributesPanel::FileAttributesPanel(wxWindow* pParent)
	: Base(pParent),
	  m_pSizer(NULL),
	  m_pAttrsList(NULL),
	  m_pAttrInput(NULL),
	  m_pText(NULL),
	  m_pAddAttrBtn(NULL)
{
}

void FileAttributesPanel::BuildWidgets()
{
	m_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pText = new wxStaticText(this, wxID_ANY, wxEmptyString);
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);
	m_pAttrsList = new wxListBox(this, wxID_ANY);
	m_pAttrInput = new wxTextCtrl(
		this,
		GUI_ID_FILE_ATTRS_QUICK_INPUT,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_PROCESS_ENTER);
	m_pSizer->Add(m_pText, 0, wxGROW | wxTOP | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);
	m_pSizer->Add(m_pAttrsList, 1, wxGROW);
	m_pSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxALL, UI_FILE_PANEL_INNER_MARGIN_PX);
	m_pSizer->Add(m_pAttrInput, 0, wxGROW | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);
	wxImage addImage(wxT("icons/add.png"), wxBITMAP_TYPE_PNG);
	if (addImage.IsOk())
	{
		const int nIcon = 16;
		addImage.Rescale(nIcon, nIcon, wxIMAGE_QUALITY_HIGH);
		m_pAddAttrBtn = new wxBitmapButton(
			this, GUI_ADD_ATTR_BUTTON_ID, wxBitmap(addImage),
			wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
	}
	else
	{
		m_pAddAttrBtn = new wxButton(
			this,
			GUI_ADD_ATTR_BUTTON_ID,
			wxT("+"),
			wxDefaultPosition,
			wxDefaultSize,
			wxBU_EXACTFIT);
	}
	m_pSizer->Add(m_pAddAttrBtn, 0, wxALIGN_LEFT | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);
	SetSizer(m_pSizer);

	/* Delete key on the list removes the highlighted attribute from the file. */
	m_pAttrsList->Bind(wxEVT_KEY_DOWN, &FileAttributesPanel::OnAttrListKeyDown, this);
}

void FileAttributesPanel::UpdateLabels()
{
	if (NULL != m_pText)
	{
		m_pText->SetLabel(GetString(STRING_ID::STR_FILE_ATTRS_PANEL_TITLE));
	}
	if (NULL != m_pAddAttrBtn)
	{
		m_pAddAttrBtn->SetToolTip(GetString(STRING_ID::STR_ATTR_ADD_TOOLTIP));
	}
}

ViewController* FileAttributesPanel::CreateViewController(IModelProvider* pModels)
{
	/* Controller owns this panel's behaviour; BaseView deletes it with the
	   panel. */
	return new FileAttributesPanelController(this, pModels);
}

void FileAttributesPanel::FinishInit(IModelProvider* pModels)
{
	/* Create + initialise the controller, then seed the autocomplete (whose
	   options are sourced from the controller). */
	BaseView::FinishInit(pModels);
	RefreshAttrInputAutocomplete();

	Layout();
	Refresh();
	Update();
}

void FileAttributesPanel::SetSelectedFiles(const std::vector<PFile>& rFiles)
{
	m_selectedFiles = rFiles;
}
// TODO: curious as to why we're not just using the SetSelectedFiles function here.
void FileAttributesPanel::SetSelectedFile(PFile file)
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

PFile FileAttributesPanel::GetSelectedFile() const
{
	const std::vector<PFile> files = GetSelectedFiles();
	if (files.empty())
	{
		return NULL;
	}
	return files.front();
}

void FileAttributesPanel::ClearQuickInput()
{
	if (NULL != m_pAttrInput)
	{
		m_pAttrInput->Clear();
	}
}

void FileAttributesPanel::RefreshAttrInputAutocomplete()
{
	if (NULL == m_pAttrInput)
	{
		return;
	}
	FileAttributesPanelController* const pController = GetController();
	if (NULL == pController)
	{
		return;
	}
	m_pAttrInput->AutoComplete(pController->BuildAttrAutocompleteOptions());
}

void FileAttributesPanel::OnAttrQuickInputEnter(wxCommandEvent& rEvent)
{
	(void)rEvent;
	FileAttributesPanelController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleQuickInputSubmit(m_pAttrInput->GetValue());
	}
}

void FileAttributesPanel::OnAddAttrBtnClick(wxCommandEvent& rEvent)
{
	(void)rEvent;
	FileAttributesPanelController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleAddAttrViaForm();
	}
}

void FileAttributesPanel::OnAttrListKeyDown(wxKeyEvent& rEvent)
{
	// TODO: should the view be checking the key code? should it just simply pass to controller and let it check?
	if (WXK_DELETE == rEvent.GetKeyCode())
	{
		FileAttributesPanelController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleDeleteAttribute(m_pAttrsList->GetSelection());
		}
		return;
	}
	rEvent.Skip();
}

void FileAttributesPanel::PopulateAttributes(PFile pFile)
{
	if (NULL == pFile)
	{
		PopulateAttributes(std::vector<PFile>());
	}
	else
	{
		PopulateAttributes(std::vector<PFile>(1, pFile));
	}
}

void FileAttributesPanel::PopulateAttributes(const std::vector<PFile>& rFiles)
{
	m_pAttrsList->Clear();
	if (rFiles.empty())
	{
		if (NULL != m_pAttrInput)
		{
			m_pAttrInput->Clear();
		}
		RefreshAttrInputAutocomplete();
		return;
	}

	std::vector<wxString> displays = IntersectAttributeDisplays(rFiles);
	std::sort(displays.begin(), displays.end());
	wxArrayString attrsArray;
	for (size_t i = 0; i < displays.size(); ++i)
	{
		attrsArray.Add(displays[i]);
	}

	if (!attrsArray.IsEmpty())
	{
		m_pAttrsList->InsertItems(attrsArray, 0);
	}
	if (NULL != m_pAttrInput)
	{
		m_pAttrInput->Clear();
	}
	RefreshAttrInputAutocomplete();
}

wxString FileAttributesPanel::GetAttrsListString(int nSelection) const
{
	if (NULL == m_pAttrsList || wxNOT_FOUND == nSelection)
	{
		return wxEmptyString;
	}
	return m_pAttrsList->GetString(static_cast<unsigned int>(nSelection));
}

void FileAttributesPanel::OnSize(wxSizeEvent& rEvent)
{
	Refresh();
	rEvent.Skip();
}
