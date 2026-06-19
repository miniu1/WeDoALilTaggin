#include "FileTagsPanel.h"

#include <wx/wx.h>
#include <wx/bmpbuttn.h>
#include <wx/statline.h>

#include "FileTagsPanelController.h"
#include "UiIds.h"

namespace
{
/* Build a small, square icon button from a PNG in the icons/ folder. Falls
   back to a compact text button (sFallbackLabel) when the image cannot be
   loaded so the control is always usable. */
wxButton* MakeIconButton(
	wxWindow*       pParent,
	wxWindowID      nId,
	const wxString& sIconPath,
	const wxString& sFallbackLabel)
{
	wxImage iconImage(sIconPath, wxBITMAP_TYPE_PNG);
	if (iconImage.IsOk())
	{
		const int nIcon = 16;
		iconImage.Rescale(nIcon, nIcon, wxIMAGE_QUALITY_HIGH);
		return new wxBitmapButton(
			pParent, nId, wxBitmap(iconImage),
			wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
	}
	return new wxButton(
		pParent, nId, sFallbackLabel,
		wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
}
} // namespace

IMPLEMENT_DYNAMIC_CLASS(FileTagsPanel, wxPanel);

BEGIN_EVENT_TABLE(FileTagsPanel, wxPanel)
	EVT_SIZE(FileTagsPanel::OnSize)
	EVT_TEXT_ENTER(GUI_ID_FILE_TAGS_QUICK_INPUT, FileTagsPanel::OnTagQuickInputEnter)
	EVT_BUTTON(GUI_ADD_TAG_BUTTON_ID, FileTagsPanel::OnAddTagBtnClick)
	EVT_BUTTON(GUI_ID_INTERROGATE_BTN_PRESS, FileTagsPanel::OnInterrogateBtnClick)
END_EVENT_TABLE()

FileTagsPanel::FileTagsPanel() : Base(NULL)
{
	/* wxWidgets dynamic-class default only; real instances use
	   FileTagsPanel(parent) + FinishInit(pModels). */
}

FileTagsPanel::FileTagsPanel(wxWindow* pParent) : Base(pParent)
{
	m_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pText = new wxStaticText(this, wxID_ANY, wxEmptyString);
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);
	m_pTagsList = new wxListBox(this, wxID_ANY);
	m_pTagInput = new wxTextCtrl(
		this,
		GUI_ID_FILE_TAGS_QUICK_INPUT,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_PROCESS_ENTER);
	m_pSizer->Add(m_pText, 0, wxGROW | wxTOP | wxBOTTOM, 3);
	m_pSizer->Add(m_pTagsList, 1, wxGROW);
	m_pSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, 3);
	m_pSizer->Add(m_pTagInput, 0, wxGROW | wxBOTTOM, 3);

	/* Action row: "+" (open the tag-creation form) sits next to a CLIP
	   interrogate button (auto-suggest tags from the image). */
	wxBoxSizer* const pBtnRow = new wxBoxSizer(wxHORIZONTAL);
	m_pAddTagBtn = MakeIconButton(
		this, GUI_ADD_TAG_BUTTON_ID, wxT("icons/add.png"), wxT("+"));
	m_pInterrogateBtn = MakeIconButton(
		this, GUI_ID_INTERROGATE_BTN_PRESS, wxT("icons/ai-technology.png"), wxT("AI"));
	pBtnRow->Add(m_pAddTagBtn, 0, wxRIGHT, 3);
	pBtnRow->Add(m_pInterrogateBtn, 0);
	m_pSizer->Add(pBtnRow, 0, wxALIGN_LEFT | wxBOTTOM, 3);
	SetSizer(m_pSizer);

	/* Delete key on the list removes the highlighted tag from the file. */
	m_pTagsList->Bind(wxEVT_KEY_DOWN, &FileTagsPanel::OnTagListKeyDown, this);
}

void FileTagsPanel::UpdateLabels()
{
	FileTagsPanelController* const pController = GetController();
	if (NULL == pController)
	{
		return;
	}

	if (NULL != m_pText)
	{
		m_pText->SetLabel(pController->Tr(STRING_ID::STR_FILE_TAGS_PANEL_TITLE));
	}
	if (NULL != m_pAddTagBtn)
	{
		m_pAddTagBtn->SetToolTip(pController->Tr(STRING_ID::STR_TAG_ADD_TOOLTIP));
	}
	if (NULL != m_pInterrogateBtn)
	{
		m_pInterrogateBtn->SetToolTip(
			pController->Tr(STRING_ID::STR_TAG_INTERROGATE_TOOLTIP));
	}
}

ViewController* FileTagsPanel::CreateViewController(IModelProvider* pModels)
{
	/* Controller owns this panel's behaviour; BaseView deletes it with the
	   panel. */
	return new FileTagsPanelController(this, pModels);
}

void FileTagsPanel::FinishInit(IModelProvider* pModels)
{
	/* Create + initialise the controller, then seed the autocomplete (whose
	   options are sourced from the controller). */
	BaseView::FinishInit(pModels);
	RefreshTagInputAutocomplete();

	Layout();
	Refresh();
	Update();
}

void FileTagsPanel::SetSelectedFile(PFile file)
{
	m_pSelectedFile = file;
}

void FileTagsPanel::ClearQuickInput()
{
	if (NULL != m_pTagInput)
	{
		m_pTagInput->Clear();
	}
}

void FileTagsPanel::RefreshTagInputAutocomplete()
{
	if (NULL == m_pTagInput)
	{
		return;
	}
	FileTagsPanelController* const pController = GetController();
	if (NULL == pController)
	{
		return;
	}
	m_pTagInput->AutoComplete(pController->BuildTagAutocompleteOptions());
}

void FileTagsPanel::OnTagQuickInputEnter(wxCommandEvent& rEvent)
{
	(void)rEvent;
	FileTagsPanelController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleQuickInputSubmit(m_pTagInput->GetValue());
	}
}

void FileTagsPanel::OnAddTagBtnClick(wxCommandEvent& rEvent)
{
	(void)rEvent;
	FileTagsPanelController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleAddTagViaForm();
	}
}

void FileTagsPanel::OnInterrogateBtnClick(wxCommandEvent& rEvent)
{
	(void)rEvent;
	FileTagsPanelController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleInterrogate();
	}
}

void FileTagsPanel::OnTagListKeyDown(wxKeyEvent& rEvent)
{
	if (WXK_DELETE == rEvent.GetKeyCode())
	{
		FileTagsPanelController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleRemoveTag(m_pTagsList->GetSelection());
		}
		return;
	}
	rEvent.Skip();
}

void FileTagsPanel::PopulateTags(PFile pFile)
{
	m_pTagsList->Clear();
	if (NULL == pFile)
	{
		if (NULL != m_pTagInput)
		{
			m_pTagInput->Clear();
		}
		RefreshTagInputAutocomplete();
		return;
	}

	wxArrayString tagsArray;
	const std::vector<PTag> tags = pFile->getTags();
	for (int i = 0; i < (int)tags.size(); i++)
	{
		tagsArray.Add(tags.at(i)->getName());
	}

	if (tagsArray.size() > 0)
	{
		m_pTagsList->InsertItems(tagsArray, 0);
	}
	if (NULL != m_pTagInput)
	{
		m_pTagInput->Clear();
	}
	RefreshTagInputAutocomplete();
}

void FileTagsPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}
