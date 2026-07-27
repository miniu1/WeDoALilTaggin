#include "FileTagsPanel.h"

#include <wx/wx.h>
#include <wx/bmpbuttn.h>
#include <wx/statline.h>

#include <algorithm>
#include <set>

#include "FileTagsPanelController.h"
#include "Localization.h"
#include "UiIds.h"
#include "UiLayout.h"

namespace {

std::set<std::string> TagNamesOnFile(PFile pFile)
{
	std::set<std::string> names;
	if (NULL == pFile)
	{
		return names;
	}
	const std::vector<PTag>& rTags = pFile->getTags();
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL != rTags[i])
		{
			names.insert(rTags[i]->getName());
		}
	}
	return names;
}

std::vector<std::string> IntersectTagNames(const std::vector<PFile>& rFiles)
{
	if (rFiles.empty())
	{
		return std::vector<std::string>();
	}

	std::set<std::string> intersection = TagNamesOnFile(rFiles[0]);
	for (size_t f = 1; f < rFiles.size(); ++f)
	{
		const std::set<std::string> onFile = TagNamesOnFile(rFiles[f]);
		std::set<std::string> next;
		for (std::set<std::string>::const_iterator it = intersection.begin();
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

	return std::vector<std::string>(intersection.begin(), intersection.end());
}

} /* anonymous namespace */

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

FileTagsPanel::FileTagsPanel(wxWindow* pParent)
	: Base(pParent),
	  m_pSizer(NULL),
	  m_pTagsList(NULL),
	  m_pTagInput(NULL),
	  m_pText(NULL),
	  m_pAddTagBtn(NULL),
	  m_pInterrogateBtn(NULL)
{
}

void FileTagsPanel::BuildWidgets()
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
	m_pSizer->Add(m_pText, 0, wxGROW | wxTOP | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);
	m_pSizer->Add(m_pTagsList, 1, wxGROW);
	m_pSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);
	m_pSizer->Add(m_pTagInput, 0, wxGROW | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);

	/* Action row: "+" (open the tag-creation form) sits next to a CLIP
	   interrogate button (auto-suggest tags from the image). */
	wxBoxSizer* const pBtnRow = new wxBoxSizer(wxHORIZONTAL);
	m_pAddTagBtn = MakeIconButton(
		this, GUI_ADD_TAG_BUTTON_ID, wxT("icons/add.png"), wxT("+"));
	m_pInterrogateBtn = MakeIconButton(
		this,
		GUI_ID_INTERROGATE_BTN_PRESS,
		wxT("icons/ai-technology.png"),
		Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_CHIP_LABEL));
	pBtnRow->Add(m_pAddTagBtn, 0, wxRIGHT, UI_FILE_PANEL_INNER_MARGIN_PX);
	pBtnRow->Add(m_pInterrogateBtn, 0);
	m_pSizer->Add(pBtnRow, 0, wxALIGN_LEFT | wxBOTTOM, UI_FILE_PANEL_INNER_MARGIN_PX);
	SetSizer(m_pSizer);

	/* Delete key on the list removes the highlighted tag from the file. */
	m_pTagsList->Bind(wxEVT_KEY_DOWN, &FileTagsPanel::OnTagListKeyDown, this);
}

void FileTagsPanel::UpdateLabels()
{
	if (NULL != m_pText)
	{
		m_pText->SetLabel(GetString(STRING_ID::STR_FILE_TAGS_PANEL_TITLE));
	}
	if (NULL != m_pAddTagBtn)
	{
		m_pAddTagBtn->SetToolTip(GetString(STRING_ID::STR_TAG_ADD_TOOLTIP));
	}
	if (NULL != m_pInterrogateBtn)
	{
		m_pInterrogateBtn->SetToolTip(
			GetString(STRING_ID::STR_TAG_INTERROGATE_TOOLTIP));
		m_pInterrogateBtn->SetLabel(
			GetString(STRING_ID::STR_TAG_INTERROGATE_CHIP_LABEL));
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
	/* Create + initialise the controller, then bind the prefix completer once.
	   The completer queries ITagsModel per keystroke - no full-list refresh. */
	BaseView::FinishInit(pModels);
	BindTagInputAutocomplete();

	Layout();
	Refresh();
	Update();
}

void FileTagsPanel::SetSelectedFiles(const std::vector<PFile>& rFiles)
{
	m_selectedFiles = rFiles;
}

void FileTagsPanel::SetSelectedFile(PFile file)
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

PFile FileTagsPanel::GetSelectedFile() const
{
	const std::vector<PFile> files = GetSelectedFiles();
	if (files.empty())
	{
		return NULL;
	}
	return files.front();
}

void FileTagsPanel::ClearQuickInput()
{
	if (NULL != m_pTagInput)
	{
		m_pTagInput->Clear();
	}
}

void FileTagsPanel::BindTagInputAutocomplete()
{
	FileTagsPanelController* const pController = GetController();
	if (NULL != pController)
	{
		pController->BindTagInputAutocomplete(m_pTagInput);
	}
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
	if (NULL == pFile)
	{
		PopulateTags(std::vector<PFile>());
	}
	else
	{
		PopulateTags(std::vector<PFile>(1, pFile));
	}
}

void FileTagsPanel::PopulateTags(const std::vector<PFile>& rFiles)
{
	m_pTagsList->Clear();
	if (rFiles.empty())
	{
		if (NULL != m_pTagInput)
		{
			m_pTagInput->Clear();
		}
		return;
	}

	std::vector<std::string> names = IntersectTagNames(rFiles);
	std::sort(names.begin(), names.end());
	wxArrayString tagsArray;
	for (size_t i = 0; i < names.size(); ++i)
	{
		tagsArray.Add(names[i]);
	}

	if (!tagsArray.IsEmpty())
	{
		m_pTagsList->InsertItems(tagsArray, 0);
	}
	if (NULL != m_pTagInput)
	{
		m_pTagInput->Clear();
	}
}

wxString FileTagsPanel::GetTagsListString(int nSelection) const
{
	if (NULL == m_pTagsList || wxNOT_FOUND == nSelection)
	{
		return wxEmptyString;
	}
	return m_pTagsList->GetString(static_cast<unsigned int>(nSelection));
}

void FileTagsPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}
