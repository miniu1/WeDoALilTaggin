#include "FileDetailsViewController.h"

#include <wx/wx.h>
#include <wx/textdlg.h>

#include <algorithm>
#include <cstdlib>
#include <vector>

#include "Attribute.h"
#include "AttributeQuickInput.h"
#include "Detail/DetailWidgets.h"
#include "Detail/TemporalTimelineView.h"
#include "DomainObjectBuilders.h"
#include "FileInterrogationHelper.h"
#include "FileDetailsView.h"
#include "File.h"
#include "ImageHeatmapLayout.h"
#include "ImagePreviewDialog.h"
#include "ImagePreviewViewer.h"
#include "Localization.h"
#include "MediaPreviewDialog.h"
#include "Media/MediaFileType.h"
#include "Media/OpenWithDefaultApp.h"
#include "Models/IModelProvider.h"
#include "QuickInputHelper.h"
#include "Tag.h"
#include "TagAutocompleteCompleter.h"
#include "TemporalAnnotation.h"
#include "TemporalTimeFormat.h"
#include "logging/Logging.h"

namespace {

const float kFileDetailsHeatmapHoverThreshold = 0.35f;
const int   kTimelineAddSpanMenuId            = wxID_HIGHEST + 40;
const int   kTimelineEditSpanMenuId           = wxID_HIGHEST + 41;
const int   kTimelineDeleteSpanMenuId         = wxID_HIGHEST + 42;
const int64_t kDefaultNewSpanLengthMs         = 5000;

struct CHotTagHit
{
	float                  fValue;
	const std::string*     psTag;
	const CSpatialHeatmap* pHeatmap;
};

bool HotTagStronger(const CHotTagHit& a, const CHotTagHit& b)
{
	return a.fValue > b.fValue;
}

} /* anonymous namespace */

FileDetailsViewController::FileDetailsViewController(
	FileDetailsView* pView, IModelProvider* pModels)
	: Base(pView, pModels),
	  m_unLocalizeGeneration(0),
	  m_nDurationMs(0),
	  m_bDurationKnown(false)
{
}

void FileDetailsViewController::Init()
{
	Base::Init();
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}
	pView->SetFile(pView->GetFile());
}

void FileDetailsViewController::HandleNavigate(ENTITY_TYPE_T kind, PGenEntity pObj)
{
	DetailWidgets::DetailNav fnNav = DetailWidgets::StandardDetailNavigation();
	if (fnNav)
	{
		fnNav(kind, pObj);
	}
}

bool FileDetailsViewController::CanOpenWithDefaultApp() const
{
	return CanEmbedMediaPlayer();
}

bool FileDetailsViewController::CanEmbedMediaPlayer() const
{
	bool bCan = false;
	FileDetailsView* const pView = GetView();
	if (NULL != pView)
	{
		PFile const pFile = pView->GetFile();
		if (NULL != pFile)
		{
			const EMediaKind eKind = pFile->GetMediaKind();
			bCan = (EMediaKind::Video == eKind) || (EMediaKind::Audio == eKind);
		}
	}
	return bCan;
}

void FileDetailsViewController::HandleOpenWithDefaultApp()
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile const pFile = pView->GetFile();
	if ((NULL == pFile) || !CanOpenWithDefaultApp())
	{
		return;
	}

	if (!OpenWithDefaultApp::Open(pFile->GetFilePath()))
	{
		wxMessageBox(
			Localization::instance().GetString(STRING_ID::STR_OPEN_MEDIA_FAILED),
			Localization::instance().GetString(STRING_ID::STR_OPEN_MEDIA_BUTTON),
			wxOK | wxICON_WARNING,
			pView);
	}
}

void FileDetailsViewController::HandleShowImagePreview()
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile const pFile = pView->GetFile();
	if (NULL == pFile)
	{
		return;
	}

	if (CanEmbedMediaPlayer())
	{
		pView->PauseEmbeddedMedia();
		{
			MediaPreviewDialog dlg(pView, pFile, LoadThumbnail(pFile));
			dlg.ShowModal();
		}
		pView->UpdateEmbeddedMediaPreview();
	}
	else
	{
		ImagePreviewDialog dlg(pView, pFile, LoadThumbnail(pFile));
		dlg.ShowModal();
	}
}

bool FileDetailsViewController::CanInterrogate() const
{
	bool bCan = false;
	FileDetailsView* const pView = GetView();
	if ((NULL != pView) && (NULL != Models()))
	{
		bCan = Models()->AiInterrogation().CanInterrogate(pView->GetFile());
	}
	return bCan;
}

CThumbnail FileDetailsViewController::LoadThumbnail(PFile pFile) const
{
	CThumbnail thumb;
	if (NULL != Models())
	{
		thumb = Models()->Catalog().LoadThumbnail(pFile);
	}
	return thumb;
}

void FileDetailsViewController::FetchHeatmapData(PFile pFile)
{
	m_HeatmapSession.clear();
	m_sActiveHoverTag.clear();
	++m_unLocalizeGeneration;
	const unsigned int unGeneration = m_unLocalizeGeneration;

	FileDetailsView* const pView = GetView();
	if (NULL != pView)
	{
		pView->ClearImageHeatmaps();
	}
	ClearChipHighlights();

	if (NULL == pFile || NULL == Models()
		|| !Models()->AiInterrogation().CanInterrogate(pFile))
	{
		return;
	}

	const std::vector<PTag>& rTags = pFile->getTags();
	std::vector<std::string> Missing;
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL == rTags[i])
		{
			continue;
		}
		const std::string sName = rTags[i]->getName();
		const CSpatialHeatmap* pStored =
			Models()->AiInterrogation().GetHeatmap(pFile->GetFilePath(), sName);
		if (NULL != pStored && pStored->HasData())
		{
			m_HeatmapSession[sName] = *pStored;
		}
		else
		{
			Missing.push_back(sName);
		}
	}

	ApplyHeatmapSessionToView();

	if (Missing.empty())
	{
		return;
	}

	Models()->AiInterrogation().LocalizeTagsAsync(
		pFile,
		Missing,
		[this, unGeneration, pFile](const CLocalizeTagsResult& result) {
			if (unGeneration != m_unLocalizeGeneration)
			{
				return;
			}
			for (size_t i = 0; i < result.Localizations.size(); ++i)
			{
				const CTagLocalization& loc = result.Localizations[i];
				if (loc.Heatmap.HasData())
				{
					m_HeatmapSession[loc.sTag] = loc.Heatmap;
				}
			}
			ApplyHeatmapSessionToView();
			(void)pFile;
		});
}

void FileDetailsViewController::ApplyHeatmapSessionToView()
{
	/* Session maps are consumed on hover; nothing to paint until hover. */
}

void FileDetailsViewController::ClearChipHighlights()
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}
	pView->SetTagChipHighlights(std::vector<std::string>());
}

void FileDetailsViewController::HandleTagHover(PTag pTag, bool bEnter)
{
	FileDetailsView* const pView = GetView();
	std::vector<CTagHeatmapOverlay> Overlays;

	if (bEnter && NULL != pTag)
	{
		m_sActiveHoverTag = pTag->getName();
		std::map<std::string, CSpatialHeatmap>::const_iterator it =
			m_HeatmapSession.find(m_sActiveHoverTag);
		if (m_HeatmapSession.end() != it && it->second.HasData())
		{
			CTagHeatmapOverlay overlay;
			overlay.sTag = it->first;
			overlay.Heatmap = it->second;
			Overlays.push_back(overlay);
		}
		ShowTagSpanPopupForTag(pTag);
	}
	else
	{
		m_sActiveHoverTag.clear();
		if (NULL != pView)
		{
			pView->DismissTagSpanHoverPopup();
			pView->SetTimelineHighlightSpanId(TemporalAnnotation::kInvalidSpanId);
		}
	}

	if (NULL != pView)
	{
		pView->ShowImageTagHeatmaps(Overlays);
	}
}

void FileDetailsViewController::HandleImageHover(
	float fImageU,
	float fImageV,
	bool  bInsideImage)
{
	FileDetailsView* const pView = GetView();
	std::vector<CHotTagHit> Hits;

	if (bInsideImage)
	{
		for (std::map<std::string, CSpatialHeatmap>::const_iterator it =
				 m_HeatmapSession.begin();
			it != m_HeatmapSession.end();
			++it)
		{
			float fValue = 0.0f;
			if (ImageHeatmapLayout::SampleHeatmapAtImageUV(
					it->second,
					fImageU,
					fImageV,
					&fValue)
				&& fValue >= kFileDetailsHeatmapHoverThreshold)
			{
				CHotTagHit hit;
				hit.fValue = fValue;
				hit.psTag = &it->first;
				hit.pHeatmap = &it->second;
				Hits.push_back(hit);
			}
		}
		std::sort(Hits.begin(), Hits.end(), HotTagStronger);
	}

	std::vector<CTagHeatmapOverlay> Overlays;
	std::vector<std::string> HotTags;
	for (size_t i = 0; i < Hits.size(); ++i)
	{
		CTagHeatmapOverlay overlay;
		overlay.sTag = *Hits[i].psTag;
		overlay.Heatmap = *Hits[i].pHeatmap;
		Overlays.push_back(overlay);
		HotTags.push_back(overlay.sTag);
	}

	if (NULL != pView)
	{
		pView->ShowImageTagHeatmaps(Overlays);
		pView->SetTagChipHighlights(HotTags);
	}
}

void FileDetailsViewController::HandleQuickAddTag(const wxString& sTagValue)
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile pFile = pView->GetFile();
	if (NULL == pFile)
	{
		LOGERR("%s", Tr(STRING_ID::STR_TAG_NO_SELECTED_FILE_ADD).ToStdString().c_str());
		return;
	}

	wxString sTrimmed = sTagValue;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}

	const std::string sName = sTrimmed.ToStdString();
	if (Models()->Tags().FileHasTag(pFile, sName))
	{
		LOGWARN("%s", Tr(STRING_ID::STR_TAG_ALREADY_ON_FILE).ToStdString().c_str());
	}
	else if (Models()->Tags().AddTagByNameToFile(pFile, sName))
	{
		pView->Rebuild();
		FetchHeatmapData(pFile);
	}
}

void FileDetailsViewController::HandleRemoveTag(PTag pTag)
{
	FileDetailsView* const pView = GetView();
	PFile const pFile = (NULL != pView) ? pView->GetFile() : NULL;

	if (NULL == pView || NULL == pFile || NULL == pTag || NULL == Models())
	{
		LOGERR("%s", Tr(STRING_ID::STR_TAG_NO_SELECTED_FILE_REMOVE).ToStdString().c_str());
	}
	else
	{
		const std::string sTagName = pTag->getName();
		if (!Models()->Tags().RemoveTagFromFile(pFile, pTag))
		{
			LOGERR("%s", Tr(STRING_ID::STR_TAG_REMOVE_DB_FAILED).ToStdString().c_str());
		}
		else
		{
			Models()->AiInterrogation().RemoveHeatmap(pFile->GetFilePath(), sTagName);
			LOGINFO("Removed tag [%s] from file [%s]", sTagName.c_str(), pFile->GetFilePath().c_str());
		}

		/* The removed chip's leave event never fires once it is destroyed, so
		   clear any hover overlay it started. */
		m_HeatmapSession.erase(sTagName);
		m_sActiveHoverTag.clear();
		pView->ShowImageTagHeatmaps(std::vector<CTagHeatmapOverlay>());
		ClearChipHighlights();
		pView->Rebuild();
	}
}

void FileDetailsViewController::HandleInterrogate()
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile pFile = pView->GetFile();
	if (NULL == pFile)
	{
		LOGERR("%s", Tr(STRING_ID::STR_TAG_NO_SELECTED_FILE_INTERROGATE).ToStdString().c_str());
		return;
	}

	InterrogateFileAsync(
		pView,
		Models(),
		pFile,
		[this, pView, pFile]() {
			if (NULL != pView)
			{
				pView->Rebuild();
			}
			FetchHeatmapData(pFile);
		});
}

void FileDetailsViewController::HandleQuickAddAttribute(const wxString& sAttrInput)
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile pFile = pView->GetFile();
	if (NULL == pFile)
	{
		return;
	}

	wxString sTrimmed = sAttrInput;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}

	AttributeQuickInput parsed;
	const bool bParsed = AttributeQuickInputParse::Parse(
		sTrimmed.ToStdString(),
		parsed);

	PAttr pAttr = NULL;
	if (bParsed)
	{
		pAttr = QuickInputHelper::ResolveAttributeByQuickInput(Models(), parsed);
		if (NULL == pAttr && AttributeQuickInputParse::IsComplete(parsed))
		{
			pAttr = MakeAttribute(parsed.sName, parsed.values);
		}
	}

	if (NULL != pAttr)
	{
		if (Models()->Tags().AddAttributeToFile(pFile, pAttr))
		{
			pView->Rebuild();
		}
	}
	else
	{
		LOGWARN(
			"Attribute quick add needs name:value (got '%s')",
			sTrimmed.ToStdString().c_str());
	}
}

void FileDetailsViewController::HandleQuickAddEntity(const wxString& sEntityName)
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	PFile pFile = pView->GetFile();
	if (NULL == pFile)
	{
		return;
	}

	wxString sTrimmed = sEntityName;
	sTrimmed.Trim(true);
	sTrimmed.Trim(false);
	if (sTrimmed.IsEmpty())
	{
		return;
	}

	PEntity pExisting = NULL;
	const std::vector<PEntity>& rEntities = Models()->Tags().AllEntities();
	for (size_t i = 0; i < rEntities.size(); ++i)
	{
		if (NULL == rEntities[i])
		{
			continue;
		}
		const PTag pDisp = rEntities[i]->GetDisplayName();
		if (NULL != pDisp
			&& wxString::FromUTF8(pDisp->getName().c_str()) == sTrimmed)
		{
			pExisting = rEntities[i];
			break;
		}
	}

	bool bAdded = false;
	if (NULL != pExisting)
	{
		bAdded = Models()->Tags().AddEntityToFile(pFile, pExisting);
	}
	else
	{
		PEntity pCreated = CreateEntity(
			sTrimmed,
			std::vector<wxString>(),
			std::vector<PAttr>());
		if (NULL != pCreated)
		{
			bAdded = Models()->Tags().AddEntityToFile(pFile, pCreated);
			if (!bAdded)
			{
				DestroyEntityTree(pCreated);
			}
		}
	}

	if (bAdded)
	{
		pView->Rebuild();
	}
}

void FileDetailsViewController::BindTagAutocomplete(wxTextCtrl* pInput)
{
	if (NULL != pInput && NULL != Models())
	{
		::BindTagAutocomplete(pInput, &Models()->Tags());
	}
}


void FileDetailsViewController::ShowTagSpanPopupForTag(PTag pTag)
{
	FileDetailsView* const pView = GetView();
	if ((NULL == pView) || (NULL == pTag))
	{
		return;
	}

	PFile const pFile = pView->GetFile();
	if ((NULL == pFile) || (EMediaKind::Video != pFile->GetMediaKind()))
	{
		pView->DismissTagSpanHoverPopup();
		return;
	}

	std::vector<CTimelineSpanVisual> visuals;
	std::vector<wxString> rangeLabels;
	int64_t nFirstSpanId = TemporalAnnotation::kInvalidSpanId;

	for (size_t i = 0; i < m_TagSpans.size(); ++i)
	{
		if (m_TagSpans[i].pTag != pTag)
		{
			continue;
		}
		CTimelineSpanVisual vis;
		vis.nSpanId = m_TagSpans[i].Span.nId;
		vis.nStartMs = m_TagSpans[i].Span.nStartMs;
		vis.nEndMs = m_TagSpans[i].Span.nEndMs;
		vis.bEntity = false;
		vis.sLabel = pTag->getName();
		unsigned char unR = 0;
		unsigned char unG = 0;
		unsigned char unB = 0;
		HeatmapOverlayPalette::ColorAt(visuals.size(), &unR, &unG, &unB);
		vis.cFill = wxColour(unR, unG, unB);
		visuals.push_back(vis);
		rangeLabels.push_back(wxString::FromUTF8(
			TemporalTimeFormat::FormatRange(vis.nStartMs, vis.nEndMs).c_str()));
		if (TemporalAnnotation::kInvalidSpanId == nFirstSpanId)
		{
			nFirstSpanId = vis.nSpanId;
		}
	}

	if (visuals.empty())
	{
		pView->DismissTagSpanHoverPopup();
		pView->SetTimelineHighlightSpanId(TemporalAnnotation::kInvalidSpanId);
		return;
	}

	wxWindow* const pChip = pView->FindTagChipWindow(pTag);
	wxRect rcScreen;
	if (NULL != pChip)
	{
		rcScreen = pChip->GetScreenRect();
	}
	else
	{
		const wxPoint pt = wxGetMousePosition();
		rcScreen = wxRect(pt, wxSize(1, 1));
	}

	pView->SetTimelineHighlightSpanId(nFirstSpanId);
	pView->ShowTagSpanHoverPopup(
		pTag,
		rcScreen,
		m_nDurationMs,
		m_bDurationKnown,
		visuals,
		rangeLabels);
}

void FileDetailsViewController::RefreshTemporalTimeline()
{
	FileDetailsView* const pView = GetView();
	if ((NULL == pView) || (NULL == Models()))
	{
		return;
	}

	PFile const pFile = pView->GetFile();
	m_TagSpans.clear();
	m_EntitySpans.clear();
	m_nDurationMs = 0;
	m_bDurationKnown = false;

	if ((NULL == pFile) || (EMediaKind::Video != pFile->GetMediaKind()))
	{
		pView->SetTimelineVisible(false);
		pView->SetTimelineSpans(std::vector<CTimelineSpanVisual>());
		pView->DismissTagSpanHoverPopup();
		return;
	}

	int64_t nDurationMs = 0;
	m_bDurationKnown = Models()->Catalog().EnsureDurationMs(pFile, &nDurationMs);
	m_nDurationMs = nDurationMs;

	Models()->Tags().ListTagSpans(pFile, m_TagSpans);
	Models()->Tags().ListEntitySpans(pFile, m_EntitySpans);

	std::vector<CTimelineSpanVisual> visuals;
	size_t nColorIndex = 0;
	for (size_t i = 0; i < m_TagSpans.size(); ++i)
	{
		CTimelineSpanVisual vis;
		vis.nSpanId = m_TagSpans[i].Span.nId;
		vis.nStartMs = m_TagSpans[i].Span.nStartMs;
		vis.nEndMs = m_TagSpans[i].Span.nEndMs;
		vis.bEntity = false;
		vis.sLabel = (NULL != m_TagSpans[i].pTag)
			? m_TagSpans[i].pTag->getName()
			: std::string();
		unsigned char unR = 0;
		unsigned char unG = 0;
		unsigned char unB = 0;
		HeatmapOverlayPalette::ColorAt(nColorIndex++, &unR, &unG, &unB);
		vis.cFill = wxColour(unR, unG, unB);
		visuals.push_back(vis);
	}
	for (size_t i = 0; i < m_EntitySpans.size(); ++i)
	{
		CTimelineSpanVisual vis;
		vis.nSpanId = m_EntitySpans[i].Span.nId;
		vis.nStartMs = m_EntitySpans[i].Span.nStartMs;
		vis.nEndMs = m_EntitySpans[i].Span.nEndMs;
		vis.bEntity = true;
		if (NULL != m_EntitySpans[i].pEntity)
		{
			PTag const pNameTag = m_EntitySpans[i].pEntity->GetDisplayName();
			if (NULL != pNameTag)
			{
				vis.sLabel = pNameTag->getName();
			}
			else
			{
				vis.sLabel = m_EntitySpans[i].pEntity->GetName();
			}
		}
		unsigned char unR = 0;
		unsigned char unG = 0;
		unsigned char unB = 0;
		HeatmapOverlayPalette::ColorAt(nColorIndex++, &unR, &unG, &unB);
		vis.cFill = wxColour(unR, unG, unB);
		visuals.push_back(vis);
	}

	pView->SetTimelineVisible(true);
	pView->SetTimelineDuration(m_nDurationMs, m_bDurationKnown);
	pView->SetTimelineSpans(visuals);
	pView->ApplyTagSpanChipBadges(m_TagSpans);

	/* Agent/demo capture: TAG_SPAN_POPUP_DEMO=1 auto-shows the hover popup
	   for the first tag that has spans (no mouse required). */
	const char* const pszDemo = std::getenv("TAG_SPAN_POPUP_DEMO");
	if ((NULL != pszDemo) && (pszDemo[0] != '\0') && (pszDemo[0] != '0')
		&& !m_TagSpans.empty() && (NULL != m_TagSpans[0].pTag))
	{
		PTag const pDemoTag = m_TagSpans[0].pTag;
		pView->CallAfter([this, pDemoTag]() {
			ShowTagSpanPopupForTag(pDemoTag);
		});
	}
}

void FileDetailsViewController::HandleTimelineSpanHover(int64_t nSpanId, bool bEnter)
{
	FileDetailsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	if (!bEnter)
	{
		pView->SetTimelineHighlightSpanId(TemporalAnnotation::kInvalidSpanId);
		return;
	}

	pView->SetTimelineHighlightSpanId(nSpanId);
	std::vector<std::string> HotTags;
	for (size_t i = 0; i < m_TagSpans.size(); ++i)
	{
		if ((m_TagSpans[i].Span.nId == nSpanId) && (NULL != m_TagSpans[i].pTag))
		{
			HotTags.push_back(m_TagSpans[i].pTag->getName());
			break;
		}
	}
	pView->SetTagChipHighlights(HotTags);
}

void FileDetailsViewController::HandleTimelineSpanClick(int64_t nSpanId)
{
	HandleTimelineSpanHover(nSpanId, true);
}

bool FileDetailsViewController::PromptSpanRange(
	int64_t  nDefaultStartMs,
	int64_t  nDefaultEndMs,
	int64_t* pnOutStartMs,
	int64_t* pnOutEndMs)
{
	bool bOk = false;
	FileDetailsView* const pView = GetView();
	if ((NULL == pView) || (NULL == pnOutStartMs) || (NULL == pnOutEndMs))
	{
	}
	else
	{
		const wxString sStart = wxGetTextFromUser(
			Tr(STRING_ID::STR_TIMELINE_START_LABEL),
			Tr(STRING_ID::STR_TIMELINE_EDIT_SPAN),
			wxString::FromUTF8(TemporalTimeFormat::FormatClock(nDefaultStartMs).c_str()),
			pView);
		const wxString sEnd = wxGetTextFromUser(
			Tr(STRING_ID::STR_TIMELINE_END_LABEL),
			Tr(STRING_ID::STR_TIMELINE_EDIT_SPAN),
			wxString::FromUTF8(TemporalTimeFormat::FormatClock(nDefaultEndMs).c_str()),
			pView);
		if (sStart.IsEmpty() || sEnd.IsEmpty())
		{
		}
		else
		{
			int64_t nStartMs = 0;
			int64_t nEndMs = 0;
			const std::string sStartUtf8 = sStart.ToStdString(wxConvUTF8);
			const std::string sEndUtf8 = sEnd.ToStdString(wxConvUTF8);
			if (!TemporalTimeFormat::ParseClockOrMs(sStartUtf8, &nStartMs)
				|| !TemporalTimeFormat::ParseClockOrMs(sEndUtf8, &nEndMs)
				|| !TemporalAnnotation::IsValidRange(nStartMs, nEndMs))
			{
				wxMessageBox(
					Tr(STRING_ID::STR_TIMELINE_INVALID_RANGE),
					Tr(STRING_ID::STR_TIMELINE_EDIT_SPAN),
					wxOK | wxICON_WARNING,
					pView);
			}
			else
			{
				*pnOutStartMs = nStartMs;
				*pnOutEndMs = nEndMs;
				bOk = true;
			}
		}
	}
	return bOk;
}

PTag FileDetailsViewController::PromptPickTagForSpan(PFile pFile)
{
	PTag pPicked = NULL;
	FileDetailsView* const pView = GetView();
	if ((NULL == pView) || (NULL == pFile))
	{
		return pPicked;
	}

	wxArrayString choices;
	std::vector<PTag> tags = pFile->getTags();
	for (size_t i = 0; i < tags.size(); ++i)
	{
		if (NULL != tags[i])
		{
			choices.Add(wxString::FromUTF8(tags[i]->getName().c_str()));
		}
	}
	if (choices.IsEmpty())
	{
		return pPicked;
	}

	const wxString sChoice = wxGetSingleChoice(
		Tr(STRING_ID::STR_TIMELINE_PICK_TAG),
		Tr(STRING_ID::STR_TIMELINE_ADD_SPAN),
		choices,
		pView);
	if (sChoice.IsEmpty())
	{
		return pPicked;
	}

	for (size_t i = 0; i < tags.size(); ++i)
	{
		if ((NULL != tags[i])
			&& (wxString::FromUTF8(tags[i]->getName().c_str()) == sChoice))
		{
			pPicked = tags[i];
			break;
		}
	}
	return pPicked;
}

void FileDetailsViewController::HandleTimelineContextMenu(
	int64_t nSpanId,
	const wxPoint& ptClient)
{
	FileDetailsView* const pView = GetView();
	if ((NULL == pView) || (NULL == Models()))
	{
		return;
	}
	PFile const pFile = pView->GetFile();
	if ((NULL == pFile) || (EMediaKind::Video != pFile->GetMediaKind()))
	{
		return;
	}

	wxMenu menu;
	menu.Append(
		kTimelineAddSpanMenuId,
		Tr(STRING_ID::STR_TIMELINE_ADD_SPAN));
	if (nSpanId > TemporalAnnotation::kInvalidSpanId)
	{
		menu.Append(
			kTimelineEditSpanMenuId,
			Tr(STRING_ID::STR_TIMELINE_EDIT_SPAN));
		menu.Append(
			kTimelineDeleteSpanMenuId,
			Tr(STRING_ID::STR_TIMELINE_DELETE_SPAN));
	}
	const int nCmd = pView->GetPopupMenuSelectionFromUser(menu, ptClient);
	if (kTimelineAddSpanMenuId == nCmd)
	{
		PTag const pTag = PromptPickTagForSpan(pFile);
		int64_t nStartMs = 0;
		int64_t nEndMs = kDefaultNewSpanLengthMs;
		if (m_bDurationKnown && (m_nDurationMs > 0))
		{
			nEndMs = std::min(kDefaultNewSpanLengthMs, m_nDurationMs);
		}
		if ((NULL != pTag)
			&& PromptSpanRange(nStartMs, nEndMs, &nStartMs, &nEndMs))
		{
			Models()->Tags().AddTagSpan(pFile, pTag, nStartMs, nEndMs, NULL);
			RefreshTemporalTimeline();
		}
	}
	else if (kTimelineEditSpanMenuId == nCmd)
	{
		int64_t nStartMs = 0;
		int64_t nEndMs = 0;
		bool bFound = false;
		bool bEntity = false;
		for (size_t i = 0; i < m_TagSpans.size(); ++i)
		{
			if (m_TagSpans[i].Span.nId == nSpanId)
			{
				nStartMs = m_TagSpans[i].Span.nStartMs;
				nEndMs = m_TagSpans[i].Span.nEndMs;
				bFound = true;
				break;
			}
		}
		if (!bFound)
		{
			for (size_t i = 0; i < m_EntitySpans.size(); ++i)
			{
				if (m_EntitySpans[i].Span.nId == nSpanId)
				{
					nStartMs = m_EntitySpans[i].Span.nStartMs;
					nEndMs = m_EntitySpans[i].Span.nEndMs;
					bFound = true;
					bEntity = true;
					break;
				}
			}
		}
		if (bFound && PromptSpanRange(nStartMs, nEndMs, &nStartMs, &nEndMs))
		{
			if (bEntity)
			{
				Models()->Tags().UpdateEntitySpan(nSpanId, nStartMs, nEndMs);
			}
			else
			{
				Models()->Tags().UpdateTagSpan(nSpanId, nStartMs, nEndMs);
			}
			RefreshTemporalTimeline();
		}
	}
	else if (kTimelineDeleteSpanMenuId == nCmd)
	{
		bool bEntity = false;
		for (size_t i = 0; i < m_EntitySpans.size(); ++i)
		{
			if (m_EntitySpans[i].Span.nId == nSpanId)
			{
				bEntity = true;
				break;
			}
		}
		if (bEntity)
		{
			Models()->Tags().RemoveEntitySpan(nSpanId);
		}
		else
		{
			Models()->Tags().RemoveTagSpan(nSpanId);
		}
		RefreshTemporalTimeline();
	}
}

