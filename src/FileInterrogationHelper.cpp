#include "FileInterrogationHelper.h"

#include "DeepDanbooruConfig.h"
#include "Localization.h"
#include "Models/IModelProvider.h"
#include "TagSuggestionDialog.h"

#include <wx/busyinfo.h>
#include <wx/wx.h>

#include <memory>
#include <vector>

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

			auto fnApply = [pModels, pFile, fnRefresh](
				const std::vector<DeepDanbooruTagSuggestion>& rAll,
				const std::vector<DeepDanbooruTagSuggestion>& rSelectedNew)
			{
				const bool bChanged =
					pModels->Tags().ApplyInterrogationResults(pFile, rAll, rSelectedNew);
				if (bChanged && fnRefresh)
				{
					fnRefresh();
				}
			};

			if (DeepDanbooruConfig::instance().AutoAddInterrogation())
			{
				std::vector<DeepDanbooruTagSuggestion> selectedNew;
				for (size_t i = 0; i < result.suggestions.size(); ++i)
				{
					if (!pModels->Tags().FileHasTag(pFile, result.suggestions[i].sTag))
					{
						selectedNew.push_back(result.suggestions[i]);
					}
				}
				fnApply(result.suggestions, selectedNew);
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
				fnApply(result.suggestions, dialog.SelectedSuggestions());
			}
		});
}
