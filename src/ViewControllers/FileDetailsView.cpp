#include "FileDetailsView.h"

#include "FileDetailsViewController.h"
#include "Detail/DetailWidgets.h"
#include "Detail/TagSpanHoverPopup.h"
#include "EntityJson.h"
#include "ImagePreviewPanel.h"
#include "ImagePreviewViewer.h"
#include "AudioPlaybackDockBar.h"
#include "BackgroundMiniPlayer.h"
#include "MediaPlaybackSession.h"
#include "Models/Thumbnail.h"
#include "TemporalTimeFormat.h"
#include "UiIds.h"
#include "UiLayout.h"
#include "ViewLayout.h"
#include "ViewManager.h"
#include "logging/Logging.h"

#include <functional>
#include <map>

#include <wx/button.h>
#include <wx/checkbox.h>
#include <wx/font.h>
#include <wx/panel.h>
#include <wx/scrolwin.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/wx.h>

FileDetailsView::FileDetailsView(wxWindow* pParent, PFile pFile)
	: Base(pParent, AppView::FileDetails),
	  m_pFile(pFile),
	  m_pImagePanel(new ImagePreviewPanel(this)),
	  m_pImage(NULL),
	  m_pMediaHost(new wxPanel(this)),
	  m_pOpenMediaBtn(NULL),
	  m_pTimeline(NULL),
	  m_pTagSpanPopup(NULL),
	  m_pScroll(NULL),
	  m_pTitleLabel(NULL),
	  m_pPathLabel(NULL),
	  m_pIdLabel(NULL),
	  m_pTagsSection(NULL),
	  m_pAttrsSection(NULL),
	  m_pEntitiesSection(NULL),
	  m_pJsonText(NULL),
	  m_pRawCheck(NULL),
	  m_pOkBtn(NULL),
	  m_bImageLeftDown(false),
	  m_bImageMaximizeLeftDown(false)
{
}

void FileDetailsView::FinishInit(IModelProvider* pModels)
{
	if (NULL != m_pImagePanel)
	{
		m_pImagePanel->FinishInit(pModels);
	}
	/* MediaPlayerPanel is owned by MediaPlaybackSession (frame), not this view. */
	Base::FinishInit(pModels);
}

void FileDetailsView::BuildWidgets()
{
	wxBoxSizer* const pRootSizer = new wxBoxSizer(wxVERTICAL);

	wxBoxSizer* const pContentSizer = new wxBoxSizer(wxHORIZONTAL);

	m_pImage = m_pImagePanel->GetPreviewViewer();
	/* Maximize clicks are handled inside ImagePreviewViewer (SetOnMaximize).
	   LEFT_DOWN/UP on m_pImage open the full preview on image clicks only;
	   OnImageLeftDown/OnImageClicked pass maximize events through so the
	   ImagePreviewViewer event table can maintain hover/capture state. */
	m_pImagePanel->SetOnMaximize([this]() {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleShowImagePreview();
		}
	});
	m_pImage->Bind(wxEVT_LEFT_DOWN, &FileDetailsView::OnImageLeftDown, this);
	m_pImage->Bind(wxEVT_LEAVE_WINDOW, &FileDetailsView::OnImageLeave, this);
	m_pImage->Bind(wxEVT_LEFT_UP, &FileDetailsView::OnImageClicked, this);
	m_pImage->Bind(wxEVT_CONTEXT_MENU, &FileDetailsView::OnImageContextMenu, this);
	m_pImage->Bind(wxEVT_RIGHT_UP, [this](wxMouseEvent& rEvent) {
		if (NULL != m_pImage)
		{
			ShowImageContextMenu(rEvent.GetPosition());
		}
	});
	// TODO: I wonder against using callbacks, is it not possible for the image to call this view? maybe not
	m_pImage->SetOnHeatmapMotion([this](int nX, int nY, bool bInside) {
		OnImageHeatmapMotion(nX, nY, bInside);
	});

	wxBoxSizer* const pPreviewCol = new wxBoxSizer(wxVERTICAL);
	pPreviewCol->Add(m_pImagePanel, 1, wxEXPAND);
	if (NULL != m_pMediaHost)
	{
		/* Empty placeholder — session surface is Move/Sized over this rect. */
		m_pMediaHost->SetSizer(new wxBoxSizer(wxVERTICAL));
		m_pMediaHost->Hide();
		pPreviewCol->Add(m_pMediaHost, 1, wxEXPAND);
	}
	m_pOpenMediaBtn = new wxButton(
		this,
		GUI_ID_FILE_DETAILS_OPEN_MEDIA,
		wxEmptyString);
	m_pOpenMediaBtn->Bind(wxEVT_BUTTON, &FileDetailsView::OnOpenMediaClicked, this);
	m_pOpenMediaBtn->Hide();
	pPreviewCol->Add(
		m_pOpenMediaBtn,
		0,
		wxALIGN_CENTER_HORIZONTAL | wxTOP,
		UI_DETAIL_VIEW_MARGIN_PX);

	m_pTimeline = new TemporalTimelineView(this);
	m_pTimeline->Hide();
	m_pTimeline->SetOnSpanHover([this](int64_t nSpanId, bool bEnter) {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleTimelineSpanHover(nSpanId, bEnter);
		}
	});
	m_pTimeline->SetOnSpanClick([this](int64_t nSpanId) {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleTimelineSpanClick(nSpanId);
		}
	});
	m_pTimeline->SetOnContextMenu([this](int64_t nSpanId, const wxPoint& ptClient) {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleTimelineContextMenu(nSpanId, ptClient);
		}
	});
	pPreviewCol->Add(m_pTimeline, 0, wxEXPAND | wxTOP, UI_SECTION_SPACING_PX);

	pContentSizer->Add(pPreviewCol, 1, wxEXPAND | wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	wxBoxSizer* const pRightCol = new wxBoxSizer(wxVERTICAL);

	m_pRawCheck = new wxCheckBox(
		this, wxID_ANY, wxEmptyString);
	pRightCol->Add(m_pRawCheck, 0, wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	m_pScroll = new wxScrolledWindow(this, wxID_ANY);
	m_pScroll->SetScrollRate(0, UI_DETAIL_VIEW_SCROLL_RATE_PX);

	wxBoxSizer* const pScrollSizer = new wxBoxSizer(wxVERTICAL);

	wxFont titleFont = m_pScroll->GetFont();
	titleFont.MakeBold();
	titleFont.SetPointSize(titleFont.GetPointSize() + 2);
	m_pTitleLabel = new wxStaticText(m_pScroll, wxID_ANY, wxString());
	m_pTitleLabel->SetFont(titleFont);
	pScrollSizer->Add(m_pTitleLabel, 0, wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	m_pPathLabel = new wxStaticText(m_pScroll, wxID_ANY, wxString());
	pScrollSizer->Add(m_pPathLabel, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_DETAIL_VIEW_MARGIN_PX);

	m_pIdLabel = new wxStaticText(m_pScroll, wxID_ANY, wxString());
	pScrollSizer->Add(m_pIdLabel, 0, wxLEFT | wxRIGHT | wxBOTTOM, UI_DETAIL_VIEW_MARGIN_PX);

	m_pTagsSection = new DetailWidgets::DetailSection(m_pScroll, wxEmptyString);
	pScrollSizer->Add(m_pTagsSection, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_DETAIL_VIEW_MARGIN_PX);

	m_pAttrsSection = new DetailWidgets::DetailSection(m_pScroll, wxEmptyString);
	pScrollSizer->Add(m_pAttrsSection, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_DETAIL_VIEW_MARGIN_PX);

	m_pEntitiesSection = new DetailWidgets::DetailSection(m_pScroll, wxEmptyString);
	pScrollSizer->Add(m_pEntitiesSection, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_DETAIL_VIEW_MARGIN_PX);

	m_pScroll->SetSizer(pScrollSizer);
	pRightCol->Add(m_pScroll, 1, wxEXPAND);

	m_pJsonText = new wxTextCtrl(
		this, wxID_ANY, wxString(),
		wxDefaultPosition, wxDefaultSize,
		wxTE_MULTILINE | wxTE_READONLY | wxTE_DONTWRAP);
	m_pJsonText->SetFont(wxFont(wxFontInfo().Family(wxFONTFAMILY_TELETYPE)));
	m_pJsonText->Hide();
	pRightCol->Add(m_pJsonText, 1, wxEXPAND | wxLEFT | wxRIGHT, UI_DETAIL_VIEW_MARGIN_PX);

	pContentSizer->Add(pRightCol, 1, wxEXPAND);
	pRootSizer->Add(pContentSizer, 1, wxEXPAND);

	wxStdDialogButtonSizer* const pOkSizer = new wxStdDialogButtonSizer();
	m_pOkBtn = new wxButton(this, wxID_OK);
	pOkSizer->AddButton(m_pOkBtn);
	pOkSizer->Realize();
	pRootSizer->Add(pOkSizer, 0, wxALIGN_RIGHT | wxALL, UI_DETAIL_VIEW_MARGIN_PX);

	SetSizer(pRootSizer);
	Layout();

	m_pRawCheck->Bind(wxEVT_CHECKBOX, &FileDetailsView::OnRawToggled, this);
	m_pOkBtn->Bind(wxEVT_BUTTON, &FileDetailsView::OnOkClicked, this);
}

ViewController* FileDetailsView::CreateViewController(IModelProvider* pModels)
{
	return new FileDetailsViewController(this, pModels);
}

void FileDetailsView::Activate(const ViewArgs* pArgs)
{
	const FileDetailsArgs* const pFileArgs =
		dynamic_cast<const FileDetailsArgs*>(pArgs);
	PFile pIncoming = m_pFile;
	if (NULL != pFileArgs)
	{
		pIncoming = pFileArgs->pFile;
	}

	ReclaimOrReleaseMiniPlayerForFile(pIncoming);

	if (NULL != pFileArgs)
	{
		SetFile(pFileArgs->pFile);
	}
	BaseView::Activate(pArgs);
	m_bImageLeftDown = false;
	m_bImageMaximizeLeftDown = false;

	FileDetailsViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->FetchHeatmapData(m_pFile);
	}
}

void FileDetailsView::Deactivate()
{
	DismissTagSpanHoverPopup();
	PromotePlayingMediaToMiniPlayer();
	BaseView::Deactivate();
}

void FileDetailsView::SetTagChipHighlights(const std::vector<std::string>& rHotTagNames)
{
	if (NULL == m_pTagsSection)
	{
		return;
	}

	std::function<void(wxWindow*)> fnWalk = [&](wxWindow* pRoot) {
		if (NULL == pRoot)
		{
			return;
		}
		DetailWidgets::TagChip* const pChip =
			dynamic_cast<DetailWidgets::TagChip*>(pRoot);
		if (NULL != pChip && NULL != pChip->GetTag())
		{
			bool bHot = false;
			const std::string sName = pChip->GetTag()->getName();
			for (size_t i = 0; i < rHotTagNames.size(); ++i)
			{
				if (rHotTagNames[i] == sName)
				{
					bHot = true;
					break;
				}
			}
			pChip->SetSpatialHighlight(bHot);
		}
		wxWindowList& kids = pRoot->GetChildren();
		for (wxWindowList::compatibility_iterator kit = kids.GetFirst();
			kit;
			kit = kit->GetNext())
		{
			fnWalk(kit->GetData());
		}
	};
	fnWalk(m_pTagsSection);
}

void FileDetailsView::ShowImageTagHeatmaps(const std::vector<CTagHeatmapOverlay>& rOverlays)
{
	if (NULL != m_pImage)
	{
		m_pImage->ShowTagHeatmaps(rOverlays);
	}
}

void FileDetailsView::ClearImageHeatmaps()
{
	ShowImageTagHeatmaps(std::vector<CTagHeatmapOverlay>());
}

void FileDetailsView::OnImageHeatmapMotion(int nClientX, int nClientY, bool bInsideImage)
{
	FileDetailsViewController* const pController = GetController();
	if (NULL != pController && NULL != m_pImage)
	{
		float fImageU = 0.0f;
		float fImageV = 0.0f;
		const bool bInside = bInsideImage
			&& ImageHeatmapLayout::DrawPointToImageUV(
				m_pImage->GetImageDrawLayout(),
				nClientX,
				nClientY,
				&fImageU,
				&fImageV);
		pController->HandleImageHover(fImageU, fImageV, bInside);
	}
}

void FileDetailsView::SetFile(PFile pFile)
{
	m_pFile = pFile;
	Rebuild();
}

DetailWidgets::DetailNav FileDetailsView::MakeNavigateCb()
{
	return [this](ENTITY_TYPE_T kind, PGenEntity pObj) {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleNavigate(kind, pObj);
		}
	};
}

DetailWidgets::DetailTextSubmit FileDetailsView::MakeAddTagCb()
{
	return [this](const wxString& sValue) {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleQuickAddTag(sValue);
		}
	};
}

DetailWidgets::DetailAction FileDetailsView::MakeInterrogateCb()
{
	return [this]() {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleInterrogate();
		}
	};
}

DetailWidgets::DetailTextSubmit FileDetailsView::MakeAddAttributeCb()
{
	return [this](const wxString& sValue) {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleQuickAddAttribute(sValue);
		}
	};
}

DetailWidgets::DetailTextSubmit FileDetailsView::MakeAddEntityCb()
{
	return [this](const wxString& sValue) {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleQuickAddEntity(sValue);
		}
	};
}

DetailWidgets::DetailAutocompleteBind FileDetailsView::MakeTagAutocompleteBindCb()
{
	return [this](wxTextCtrl* pInput) {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->BindTagAutocomplete(pInput);
		}
	};
}

void FileDetailsView::Rebuild()
{
	if (NULL != m_pTitleLabel)
	{
		m_pTitleLabel->SetLabel(
			NULL != m_pFile
				? wxString::FromUTF8(m_pFile->GetBaseName().c_str())
				: wxString());
	}

	if (NULL != m_pPathLabel)
	{
		m_pPathLabel->SetLabel(
			NULL != m_pFile
				? GetString(STRING_ID::STR_DETAIL_PATH_LABEL)
					+ wxString::FromUTF8(m_pFile->GetFilePath().c_str())
				: wxString());
	}

	if (NULL != m_pIdLabel)
	{
		m_pIdLabel->SetLabel(
			NULL != m_pFile
				? GetString(STRING_ID::STR_DETAIL_ID_LABEL)
					+ wxString::Format(wxT("%lu"), m_pFile->GetId())
				: wxString());
	}

	if (NULL != m_pTagsSection)
	{
		DetailWidgets::PopulateTagChips(
			m_pTagsSection,
			m_pTagsSection->GetContentSizer(),
			(NULL != m_pFile) ? m_pFile->getTags() : std::vector<PTag>(),
			MakeNavigateCb(),
			GetString(STRING_ID::STR_DETAIL_NO_TAGS),
			MakeAddTagCb(),
			MakeInterrogateCb(),
			[this](PTag pTag, bool bEnter) {
				FileDetailsViewController* const pController = GetController();
				if (NULL != pController)
				{
					pController->HandleTagHover(pTag, bEnter);
				}
			},
			[this](PTag pTag) {
				FileDetailsViewController* const pController = GetController();
				if (NULL != pController)
				{
					pController->HandleRemoveTag(pTag);
				}
			},
			MakeTagAutocompleteBindCb());
	}

	if (NULL != m_pAttrsSection)
	{
		DetailWidgets::PopulateAttributeRows(
			m_pAttrsSection,
			m_pAttrsSection->GetContentSizer(),
			(NULL != m_pFile) ? m_pFile->getAttributes() : std::vector<PAttr>(),
			MakeNavigateCb(),
			GetString(STRING_ID::STR_DETAIL_NO_ATTRIBUTES),
			MakeAddAttributeCb());
	}

	if (NULL != m_pEntitiesSection)
	{
		DetailWidgets::PopulateEntitySection(
			m_pEntitiesSection,
			m_pEntitiesSection->GetContentSizer(),
			(NULL != m_pFile) ? m_pFile->getEntities() : std::vector<PEntity>(),
			MakeNavigateCb(),
			GetString(STRING_ID::STR_DETAIL_NO_ENTITIES),
			MakeAddEntityCb());
	}

	FileDetailsViewController* const pController = GetController();
	if ((NULL != m_pImagePanel) && (NULL != pController))
	{
		m_pImagePanel->SetThumbnail(m_pFile, pController->LoadThumbnail(m_pFile));
	}
	UpdateEmbeddedMediaPreview();
	UpdateOpenMediaButton();
	UpdateJson();
	DismissTagSpanHoverPopup();
	if (NULL != pController)
	{
		pController->RefreshTemporalTimeline();
	}
	if (NULL != m_pScroll)
	{
		m_pScroll->FitInside();
	}
	Layout();
	ApplyTheme();
}

void FileDetailsView::SetTimelineVisible(bool bVisible)
{
	if (NULL != m_pTimeline)
	{
		m_pTimeline->Show(bVisible);
		Layout();
	}
}

void FileDetailsView::SetTimelineDuration(int64_t nDurationMs, bool bKnown)
{
	if (NULL != m_pTimeline)
	{
		m_pTimeline->SetDurationKnown(bKnown);
		m_pTimeline->SetDurationMs(nDurationMs);
	}
}

void FileDetailsView::SetTimelineSpans(const std::vector<CTimelineSpanVisual>& rSpans)
{
	if (NULL != m_pTimeline)
	{
		m_pTimeline->SetSpans(rSpans);
	}
}

void FileDetailsView::SetTimelineHighlightSpanId(int64_t nSpanId)
{
	if (NULL != m_pTimeline)
	{
		m_pTimeline->SetHighlightedSpanId(nSpanId);
	}
}

void FileDetailsView::ApplyTagSpanChipBadges(
	const std::vector<CFileTagSpan>& rTagSpans)
{
	if (NULL == m_pTagsSection)
	{
		return;
	}

	std::map<PTag, wxString> badges;
	for (size_t i = 0; i < rTagSpans.size(); ++i)
	{
		if (NULL == rTagSpans[i].pTag)
		{
			continue;
		}
		const wxString sRange = wxString::FromUTF8(
			TemporalTimeFormat::FormatRange(
				rTagSpans[i].Span.nStartMs, rTagSpans[i].Span.nEndMs).c_str());
		wxString& rBadge = badges[rTagSpans[i].pTag];
		if (!rBadge.empty())
		{
			rBadge += wxT(", ");
		}
		rBadge += sRange;
	}

	std::function<void(wxWindow*)> fnWalk = [&](wxWindow* pRoot) {
		if (NULL == pRoot)
		{
			return;
		}
		DetailWidgets::TagChip* const pChip =
			dynamic_cast<DetailWidgets::TagChip*>(pRoot);
		if (NULL != pChip)
		{
			std::map<PTag, wxString>::const_iterator itBadge =
				badges.find(pChip->GetTag());
			if (badges.end() != itBadge)
			{
				/* Tooltip remains as a fallback; hover popup is the primary UX. */
				pChip->SetToolTip(itBadge->second);
			}
		}
		wxWindowList& kids = pRoot->GetChildren();
		for (wxWindowList::compatibility_iterator kit = kids.GetFirst();
			kit;
			kit = kit->GetNext())
		{
			fnWalk(kit->GetData());
		}
	};
	fnWalk(m_pTagsSection);
}

wxWindow* FileDetailsView::FindTagChipWindow(PTag pTag) const
{
	wxWindow* pFound = NULL;
	if ((NULL == m_pTagsSection) || (NULL == pTag))
	{
		return pFound;
	}

	std::function<void(wxWindow*)> fnWalk = [&](wxWindow* pRoot) {
		if ((NULL == pRoot) || (NULL != pFound))
		{
			return;
		}
		DetailWidgets::TagChip* const pChip =
			dynamic_cast<DetailWidgets::TagChip*>(pRoot);
		if ((NULL != pChip) && (pChip->GetTag() == pTag))
		{
			pFound = pChip;
			return;
		}
		wxWindowList& kids = pRoot->GetChildren();
		for (wxWindowList::compatibility_iterator kit = kids.GetFirst();
			kit;
			kit = kit->GetNext())
		{
			fnWalk(kit->GetData());
		}
	};
	fnWalk(m_pTagsSection);
	return pFound;
}

void FileDetailsView::ShowTagSpanHoverPopup(
	PTag pTag,
	const wxRect& rcChipScreen,
	int64_t nDurationMs,
	bool bDurationKnown,
	const std::vector<CTimelineSpanVisual>& rSpans,
	const std::vector<wxString>& rRangeLabels)
{
	if (rSpans.empty() && rRangeLabels.empty())
	{
		DismissTagSpanHoverPopup();
		return;
	}

	if (NULL == m_pTagSpanPopup)
	{
		m_pTagSpanPopup = new TagSpanHoverPopup(this);
	}

	const wxString sTitle = (NULL != pTag)
		? wxString::FromUTF8(pTag->getName().c_str())
		: wxString();
	m_pTagSpanPopup->SetContent(
		sTitle,
		nDurationMs,
		bDurationKnown,
		rSpans,
		rRangeLabels);
	m_pTagSpanPopup->ShowNear(rcChipScreen);
}

void FileDetailsView::DismissTagSpanHoverPopup()
{
	if (NULL != m_pTagSpanPopup)
	{
		m_pTagSpanPopup->Dismiss();
	}
}

void FileDetailsView::UpdateLabels()
{
	if (NULL != m_pRawCheck)
	{
		m_pRawCheck->SetLabel(GetString(STRING_ID::STR_DETAIL_SHOW_RAW));
	}
	if (NULL != m_pTagsSection)
	{
		m_pTagsSection->SetTitle(GetString(STRING_ID::STR_DETAIL_SECTION_TAGS));
	}
	if (NULL != m_pAttrsSection)
	{
		m_pAttrsSection->SetTitle(GetString(STRING_ID::STR_DETAIL_SECTION_ATTRIBUTES));
	}
	if (NULL != m_pEntitiesSection)
	{
		m_pEntitiesSection->SetTitle(GetString(STRING_ID::STR_DETAIL_SECTION_ENTITIES));
	}
	Rebuild();
}

void FileDetailsView::UpdateJson()
{
	if (NULL == m_pJsonText)
	{
		return;
	}
	const std::string sJson = EntityJson::ToJson(m_pFile);
	m_pJsonText->SetValue(wxString::FromUTF8(sJson.c_str()));
}

void FileDetailsView::OnRawToggled(wxCommandEvent& /*rEvent*/)
{
	const bool bShowRaw = m_pRawCheck->GetValue();
	m_pScroll->Show(!bShowRaw);
	m_pJsonText->Show(bShowRaw);
	Layout();
}

void FileDetailsView::OnOkClicked(wxCommandEvent& /*rEvent*/)
{
	Dismiss();
}

void FileDetailsView::OnImageLeftDown(wxMouseEvent& rEvent)
{
	if (NULL != m_pImage && m_pImage->HitTestMaximize(rEvent.GetPosition()))
	{
		m_bImageLeftDown = false;
		m_bImageMaximizeLeftDown = true;
		rEvent.Skip();
		return;
	}
	m_bImageMaximizeLeftDown = false;
	m_bImageLeftDown = true;
}

void FileDetailsView::OnImageLeave(wxMouseEvent& rEvent)
{
	m_bImageLeftDown = false;
	m_bImageMaximizeLeftDown = false;
	rEvent.Skip();
}

void FileDetailsView::OnImageClicked(wxMouseEvent& rEvent)
{
	if (m_bImageMaximizeLeftDown)
	{
		m_bImageMaximizeLeftDown = false;
		m_bImageLeftDown = false;
		rEvent.Skip();
		return;
	}
	if (NULL != m_pImage && m_pImage->HitTestMaximize(rEvent.GetPosition()))
	{
		m_bImageLeftDown = false;
		rEvent.Skip();
		return;
	}
	/* Ignore mouse-up that was not preceded by a down on this image (e.g. the
	   tail end of a catalog thumbnail double-click that lands here after the
	   detail view appears under the cursor). */
	if (!m_bImageLeftDown || rEvent.GetClickCount() >= 2)
	{
		return;
	}
	m_bImageLeftDown = false;

	FileDetailsViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleShowImagePreview();
	}
}

void FileDetailsView::OnImageContextMenu(wxContextMenuEvent& rEvent)
{
	if (NULL != m_pImage)
	{
		ShowImageContextMenu(m_pImage->ScreenToClient(rEvent.GetPosition()));
	}
}

void FileDetailsView::ShowImageContextMenu(const wxPoint& ptImageClient)
{
	FileDetailsViewController* const pController = GetController();
	if (NULL == m_pFile || NULL == pController || NULL == m_pImage)
	{
		return;
	}

	wxMenu menu;
	if (pController->CanOpenWithDefaultApp())
	{
		menu.Append(
			GUI_ID_CONTEXT_OPEN_DEFAULT_APP,
			GetString(STRING_ID::STR_CONTEXT_OPEN_DEFAULT_APP));
	}
	menu.Append(GUI_ID_CONTEXT_INTERROGATE, GetString(STRING_ID::STR_CONTEXT_INTERROGATE));
	menu.Enable(GUI_ID_CONTEXT_INTERROGATE, pController->CanInterrogate());

	const int nChoice = m_pImage->GetPopupMenuSelectionFromUser(menu, ptImageClient);
	if (GUI_ID_CONTEXT_OPEN_DEFAULT_APP == nChoice)
	{
		pController->HandleOpenWithDefaultApp();
	}
	else if (GUI_ID_CONTEXT_INTERROGATE == nChoice)
	{
		pController->HandleInterrogate();
	}
}

void FileDetailsView::OnOpenMediaClicked(wxCommandEvent& /*rEvent*/)
{
	FileDetailsViewController* const pController = GetController();
	if (NULL != pController)
	{
		pController->HandleOpenWithDefaultApp();
	}
}

void FileDetailsView::UpdateOpenMediaButton()
{
	if (NULL == m_pOpenMediaBtn)
	{
		return;
	}

	FileDetailsViewController* const pController = GetController();
	const bool bShow =
		(NULL != pController) && pController->CanOpenWithDefaultApp();
	m_pOpenMediaBtn->SetLabel(GetString(STRING_ID::STR_OPEN_MEDIA_BUTTON));
	m_pOpenMediaBtn->Show(bShow);
}

void FileDetailsView::PauseEmbeddedMedia()
{
	MediaPlaybackSession* const pSession = GetMediaSession();
	if (NULL != pSession)
	{
		pSession->ClearIfPresentingInDetails();
	}
}

void FileDetailsView::OnMiniPlayerClosed()
{
	UpdateEmbeddedMediaPreview();
	Layout();
}

MediaPlaybackSession* FileDetailsView::GetMediaSession() const
{
	MediaPlaybackSession* pSession = NULL;
	ViewLayout* const pLayout = ViewManager::instance().GetLayout();
	if (NULL != pLayout)
	{
		pSession = pLayout->GetMediaPlaybackSession();
	}
	return pSession;
}

bool FileDetailsView::IsSessionPresentingHere() const
{
	MediaPlaybackSession* const pSession = GetMediaSession();
	return (NULL != pSession)
		&& (MediaPlaybackSession::EPresentMode::Details == pSession->GetPresentMode());
}

MediaPlaybackSession::ActionCallback FileDetailsView::MakeDetailsMaximizeCallback()
{
	return [this]() {
		FileDetailsViewController* const pController = GetController();
		if (NULL != pController)
		{
			pController->HandleShowImagePreview();
		}
	};
}

void FileDetailsView::PromotePlayingMediaToMiniPlayer()
{
	MediaPlaybackSession* const pSession = GetMediaSession();
	const bool bHere = IsSessionPresentingHere();
	const bool bPersist =
		(NULL != pSession) && pSession->ShouldPersistInBackground();
	LOGDBG(
		"PromotePlayingMediaToMiniPlayer here=%d persist=%d loaded=%d",
		bHere ? 1 : 0,
		bPersist ? 1 : 0,
		(NULL != pSession && pSession->HasLoadedMedia()) ? 1 : 0);

	if (!bHere || (NULL == pSession) || !bPersist)
	{
		if (bHere)
		{
			PauseEmbeddedMedia();
		}
		return;
	}

	ViewLayout* const pLayout = ViewManager::instance().GetLayout();
	BackgroundMiniPlayer* const pMini =
		(NULL != pLayout) ? pLayout->GetBackgroundMiniPlayer() : NULL;
	AudioPlaybackDockBar* const pDock =
		(NULL != pLayout) ? pLayout->GetAudioPlaybackDockBar() : NULL;
	if ((NULL == pMini) && (NULL == pDock))
	{
		LOGERR("PromotePlayingMediaToMiniPlayer: background chrome missing");
		PauseEmbeddedMedia();
		return;
	}

	/* Continuous: park session surface over mini/dock host — no pause/reparent. */
	pSession->ParkInMini(pMini, pDock);
	if (NULL != m_pMediaHost)
	{
		m_pMediaHost->Hide();
	}
}

void FileDetailsView::ReclaimOrReleaseMiniPlayerForFile(PFile pIncoming)
{
	MediaPlaybackSession* const pSession = GetMediaSession();
	ViewLayout* const pLayout = ViewManager::instance().GetLayout();
	BackgroundMiniPlayer* const pMini =
		(NULL != pLayout) ? pLayout->GetBackgroundMiniPlayer() : NULL;
	AudioPlaybackDockBar* const pDock =
		(NULL != pLayout) ? pLayout->GetAudioPlaybackDockBar() : NULL;
	const bool bMiniActive = (NULL != pMini) && pMini->IsActive();
	const bool bDockActive = (NULL != pDock) && pDock->IsActive();
	if ((NULL == pSession) || (!bMiniActive && !bDockActive))
	{
		return;
	}

	PFile pBackgroundFile = NULL;
	if (bDockActive)
	{
		pBackgroundFile = pDock->GetFile();
	}
	else if (bMiniActive)
	{
		pBackgroundFile = pMini->GetFile();
	}

	if (pBackgroundFile == pIncoming)
	{
		if (NULL != m_pMediaHost)
		{
			m_pMediaHost->Show(true);
		}
		if (NULL != m_pImagePanel)
		{
			m_pImagePanel->Hide();
		}
		pSession->ReclaimToDetails(m_pMediaHost, MakeDetailsMaximizeCallback());
		Layout();
		return;
	}

	const bool bIncomingMedia =
		(NULL != pIncoming)
		&& ((EMediaKind::Video == pIncoming->GetMediaKind())
			|| (EMediaKind::Audio == pIncoming->GetMediaKind()));
	if (bIncomingMedia)
	{
		/* Opening another playable file replaces the background session. */
		pSession->Stop();
	}
}

void FileDetailsView::UpdateEmbeddedMediaPreview()
{
	FileDetailsViewController* const pController = GetController();
	const bool bEmbed =
		(NULL != pController) && pController->CanEmbedMediaPlayer();
	MediaPlaybackSession* const pSession = GetMediaSession();

	if ((NULL != pSession)
		&& (MediaPlaybackSession::EPresentMode::Mini == pSession->GetPresentMode())
		&& (pSession->GetFile() != m_pFile))
	{
		/* Mini is playing another file — leave it alone; show image column. */
		if (NULL != m_pImagePanel)
		{
			m_pImagePanel->Show(true);
		}
		if (NULL != m_pMediaHost)
		{
			m_pMediaHost->Hide();
		}
		Layout();
		return;
	}

	if (NULL != m_pImagePanel)
	{
		m_pImagePanel->Show(!bEmbed);
	}

	if (NULL == pSession)
	{
		return;
	}

	if (!bEmbed)
	{
		if (IsSessionPresentingHere())
		{
			pSession->ClearIfPresentingInDetails();
		}
		if (NULL != m_pMediaHost)
		{
			m_pMediaHost->Hide();
		}
		Layout();
		return;
	}

	CThumbnail Thumb;
	if (NULL != pController)
	{
		Thumb = pController->LoadThumbnail(m_pFile);
	}
	if (NULL != m_pMediaHost)
	{
		m_pMediaHost->Show(true);
	}
	pSession->PresentInDetails(
		m_pMediaHost,
		m_pFile,
		Thumb,
		MakeDetailsMaximizeCallback());
	Layout();
	pSession->SyncSurfaceToCurrentAnchor();
}
