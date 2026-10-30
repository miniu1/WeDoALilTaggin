#include "FileDetailsViewController.h"

#include <wx/wx.h>

#include <algorithm>
#include <vector>

#include "Attribute.h"
#include "AttributeCreationForm.h"
#include "Detail/DetailWidgets.h"
#include "FileInterrogationHelper.h"
#include "FileDetailsView.h"
#include "FileEntitiesPanelController.h"
#include "File.h"
#include "ImageHeatmapLayout.h"
#include "ImagePreviewDialog.h"
#include "Models/IModelProvider.h"
#include "Tag.h"
#include "TagCreationForm.h"
#include "DomainObjectBuilders.h"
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

	ImagePreviewDialog dlg(pView, pFile, LoadThumbnail(pFile));
	dlg.ShowModal();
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

void FileDetailsViewController::HandleAddTag()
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

	TagCreationForm* pTagCreateDiag = new TagCreationForm(pView, pFile, Models());
	if (wxID_OK == pTagCreateDiag->ShowModal())
	{
		bool bAnyAdded = false;
		for (int i = 0; i < pTagCreateDiag->GetNumInputTagValues(); i++)
		{
			const wxString sTagValue = pTagCreateDiag->GetInputTagValueAtIndex(i);
			if (sTagValue == wxEmptyString)
			{
				continue;
			}

			if (Models()->Tags().AddTagByNameToFile(pFile, sTagValue.ToStdString()))
			{
				bAnyAdded = true;
			}
		}
		if (bAnyAdded)
		{
			pView->Rebuild();
			FetchHeatmapData(pFile);
		}
	}

	pTagCreateDiag->Destroy();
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

void FileDetailsViewController::HandleAddAttribute()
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

	AttributeCreationForm* pAttrForm = new AttributeCreationForm(pView, Models());
	if (pAttrForm->ShowModal() == wxID_OK)
	{
		PTag pAttrName = MakeTag(pAttrForm->GetInputAttrName().ToStdString());
		std::vector<PTag> attrValues;
		for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); i++)
		{
			PTag const pVal = MakeTag(
				pAttrForm->GetInputAttrValueAtIndex(i).ToStdString());
			if (NULL != pVal)
			{
				attrValues.push_back(pVal);
			}
		}

		PAttr pNewAttribute = MakeAttribute(pAttrName, attrValues);
		Models()->Tags().AddAttributeToFile(pFile, pNewAttribute);
		pView->Rebuild();
	}

	pAttrForm->Destroy();
}

void FileDetailsViewController::HandleAddEntity()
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

	if (FileEntitiesPanelController::ShowEntityCreationFormAndPersist(
		pView, Models(), pFile, wxEmptyString))
	{
		pView->Rebuild();
	}
}
