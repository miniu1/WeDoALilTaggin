#include "FileInterrogationHelper.h"

#include "DeepDanbooruConfig.h"
#include "Localization.h"
#include "Models/IModelProvider.h"
#include "SuggestionRouter.h"
#include "Tag.h"
#include "TagFeedbackStore.h"
#include "TagSuggestionDialog.h"
#include "UiHelpers.h"

#include <wx/busyinfo.h>
#include <wx/wx.h>

#include <memory>
#include <set>
#include <string>
#include <vector>

namespace {

bool IsTagOnFile(PFile pFile, const std::string& sTag)
{
	if (NULL == pFile)
	{
		return false;
	}
	const std::vector<PTag>& rTags = pFile->getTags();
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL != rTags[i] && rTags[i]->getName() == sTag)
		{
			return true;
		}
	}
	return false;
}

Tag* AddTagValueToFile(PFile pFile, const wxString& sTagValue)
{
	if (NULL == pFile)
	{
		return NULL;
	}

	Tag* pTag = CreateTag(sTagValue.ToStdString());
	if (NULL == pTag)
	{
		wxLogError(
			Localization::instance().GetString(STRING_ID::STR_TAG_CREATE_FAILED_FMT),
			sTagValue);
		return NULL;
	}

	if (NULL == GetTag(pTag))
	{
		RecordNewTag(pTag);
	}
	if (!CDeepDanbooruManager::instance().DoesTagExist(pTag))
	{
		CDeepDanbooruManager::instance().AddNewTag(pTag);
	}

	return pTag;
}

void LogInterrogationFeedback(
	PFile pFile,
	const std::vector<DeepDanbooruTagSuggestion>& rAll,
	const std::vector<DeepDanbooruTagSuggestion>& rSelectedNew)
{
	if (NULL == pFile)
	{
		return;
	}

	std::set<std::string> selectedNewTags;
	for (size_t i = 0; i < rSelectedNew.size(); ++i)
	{
		selectedNewTags.insert(rSelectedNew[i].sTag);
	}

	std::set<std::string> onFileBeforeApply;
	for (size_t i = 0; i < rAll.size(); ++i)
	{
		if (IsTagOnFile(pFile, rAll[i].sTag))
		{
			onFileBeforeApply.insert(rAll[i].sTag);
		}
	}

	TagFeedbackStore& store = TagFeedbackStore::instance();
	const int nSession = store.BeginFeedbackSession();
	const std::string sFingerprint = DeepDanbooruConfig::instance().ModelFingerprint();
	const std::string sPath = pFile->GetFilePath();

	for (size_t i = 0; i < rAll.size(); ++i)
	{
		const DeepDanbooruTagSuggestion& item = rAll[i];
		const std::string sSource = item.sSource.empty() ? "danbooru" : item.sSource;
		const bool bAccepted = (onFileBeforeApply.find(item.sTag) != onFileBeforeApply.end())
			|| (selectedNewTags.find(item.sTag) != selectedNewTags.end());
		store.Log(sPath, item.sTag, item.fScore, sSource, bAccepted, nSession, sFingerprint);
	}
}

void ApplyInterrogationSession(
	IModelProvider*            pModels,
	PFile                      pFile,
	const std::vector<DeepDanbooruTagSuggestion>& rAll,
	const std::vector<DeepDanbooruTagSuggestion>& rSelectedNew,
	FileInterrogationRefreshCb fnRefresh)
{
	if (NULL == pModels || NULL == pFile)
	{
		return;
	}

	LogInterrogationFeedback(pFile, rAll, rSelectedNew);

	bool bChanged = false;
	for (size_t i = 0; i < rSelectedNew.size(); ++i)
	{
		const wxString sTagValue(rSelectedNew[i].sTag.c_str(), wxConvUTF8);
		if (IsTagOnFile(pFile, rSelectedNew[i].sTag))
		{
			continue;
		}

		const Tag* const pAdded = AddTagValueToFile(pFile, sTagValue);
		if (NULL != pAdded && pModels->Files().AddTagToFile(pFile, const_cast<Tag*>(pAdded)))
		{
			bChanged = true;
		}
	}

	if (bChanged && fnRefresh)
	{
		fnRefresh();
	}

	MaybePromoteClipTags(rSelectedNew);
	CDeepDanbooruManager::instance().MarkFileDirty(pFile);
}

} /* anonymous namespace */

void InterrogateFileAsync(
	wxWindow*                  pParent,
	IModelProvider*            pModels,
	PFile                      pFile,
	FileInterrogationRefreshCb fnRefresh)
{
	if (NULL == pParent || NULL == pModels || NULL == pFile)
	{
		return;
	}

	std::shared_ptr<wxBusyInfo> pBusy = std::make_shared<wxBusyInfo>(
		Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_BUSY),
		pParent);

	DeepDanbooruInterrogateImageAsync(
		pFile,
		[pParent, pModels, pFile, fnRefresh, pBusy](const InterrogateImageResult& result) mutable
		{
			pBusy.reset();

			const bool bHasSuggestions = !result.suggestions.empty();
			const bool bHasDebug = !result.clipBelowThreshold.empty();
			if (!bHasSuggestions && !bHasDebug)
			{
				wxLogMessage(
					"%s",
					Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_NONE));
				return;
			}

			if (DeepDanbooruConfig::instance().AutoAddInterrogation())
			{
				std::vector<DeepDanbooruTagSuggestion> selectedNew;
				for (size_t i = 0; i < result.suggestions.size(); ++i)
				{
					if (!IsTagOnFile(pFile, result.suggestions[i].sTag))
					{
						selectedNew.push_back(result.suggestions[i]);
					}
				}
				ApplyInterrogationSession(pModels, pFile, result.suggestions, selectedNew, fnRefresh);
				return;
			}

			const float fClipThreshold = DeepDanbooruConfig::instance().ClipThreshold();
			TagSuggestionDialog dialog(
				pParent,
				pFile,
				result.suggestions,
				result.clipBelowThreshold,
				bHasDebug ? fClipThreshold : 0.0f);
			if (wxID_OK == dialog.ShowModal())
			{
				const std::vector<DeepDanbooruTagSuggestion> selected =
					dialog.SelectedSuggestions();
				ApplyInterrogationSession(pModels, pFile, result.suggestions, selected, fnRefresh);
			}
		});
}
