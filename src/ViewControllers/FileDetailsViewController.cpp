#include "FileDetailsViewController.h"

#include <wx/wx.h>

#include <algorithm>
#include <vector>

#include "Attribute.h"
#include "AttributeQuickInput.h"
#include "Detail/DetailWidgets.h"
#include "DomainObjectBuilders.h"
#include "FileInterrogationHelper.h"
#include "FileDetailsView.h"
#include "File.h"
#include "ImageHeatmapLayout.h"
#include "ImagePreviewDialog.h"
#include "Localization.h"
#include "Media/MediaFileType.h"
#include "Media/OpenWithDefaultApp.h"
#include "Models/IModelProvider.h"
#include "QuickInputHelper.h"
#include "Tag.h"
#include "TagAutocompleteCompleter.h"
#include "logging/Logging.h"

namespace {

const float kFileDetailsHeatmapHoverThreshold = 0.35f;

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
	  m_unLocalizeGeneration(0)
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

	if (CanOpenWithDefaultApp())
	{
		HandleOpenWithDefaultApp();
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
	}
	else
	{
		m_sActiveHoverTag.clear();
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
