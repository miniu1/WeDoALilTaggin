#include "FileAttributesPanel.h"

#include <wx/wx.h>
#include <wx/statline.h>
#include <wx/bmpbuttn.h>

#include <vector>

#include "Attribute.h"
#include "FileAttributesPanelController.h"
#include "UiIds.h"

BEGIN_EVENT_TABLE(FileAttributesPanel, wxPanel)
	EVT_SIZE(FileAttributesPanel::OnSize)
	EVT_TEXT_ENTER(GUI_ID_FILE_ATTRS_QUICK_INPUT, FileAttributesPanel::OnAttrQuickInputEnter)
	EVT_BUTTON(GUI_ADD_ATTR_BUTTON_ID, FileAttributesPanel::OnAddAttrBtnClick)
END_EVENT_TABLE()

FileAttributesPanel::FileAttributesPanel(wxWindow* pParent) : Base(pParent)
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
	m_pSizer->Add(m_pText, 0, wxGROW | wxTOP | wxBOTTOM, 3);
	m_pSizer->Add(m_pAttrsList, 1, wxGROW);
	m_pSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxALL, 3);
	m_pSizer->Add(m_pAttrInput, 0, wxGROW | wxBOTTOM, 3);
	wxButton* pAddAttrBtn;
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
	m_pSizer->Add(m_pAddAttrBtn, 0, wxALIGN_LEFT | wxBOTTOM, 3);
	SetSizer(m_pSizer);

	/* Delete key on the list removes the highlighted attribute from the file. */
	m_pAttrsList->Bind(wxEVT_KEY_DOWN, &FileAttributesPanel::OnAttrListKeyDown, this);
}

void FileAttributesPanel::UpdateLabels()
{
	FileAttributesPanelController* const pController = GetController();
	if (NULL == pController)
	{
		return;
	}

	if (NULL != m_pText)
	{
		m_pText->SetLabel(pController->Tr(STRING_ID::STR_FILE_ATTRS_PANEL_TITLE));
	}
	if (NULL != m_pAddAttrBtn)
	{
		m_pAddAttrBtn->SetToolTip(pController->Tr(STRING_ID::STR_ATTR_ADD_TOOLTIP));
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

void FileAttributesPanel::SetSelectedFile(PFile file)
{
	m_pSelectedFile = file;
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
	m_pAttrsList->Clear();
	if (NULL == pFile)
	{
		if (NULL != m_pAttrInput)
		{
			m_pAttrInput->Clear();
		}
		RefreshAttrInputAutocomplete();
		return;
	}

	wxArrayString attrsArray;
	const std::vector<PAttr> attrs = pFile->getAttributes();
	for (int i = 0; i < (int)attrs.size(); i++)
	{
		const wxString attrStr =
			FileAttributesPanelController::FormatAttrDisplay(attrs.at(i));
		if (!attrStr.IsEmpty())
		{
			attrsArray.Add(attrStr);
		}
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

void FileAttributesPanel::OnSize(wxSizeEvent& rEvent)
{
	Refresh();
	rEvent.Skip();
}
