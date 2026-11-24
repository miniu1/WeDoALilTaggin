#include "FileInterrogationHelper.h"

#include "Ai/InterrogationTypes.h"
#include "Localization.h"
#include "Models/IModelProvider.h"
#include "TagSuggestionDialog.h"

#include <wx/busyinfo.h>
#include <wx/wx.h>

#include <memory>
#include <vector>
#include "logging/Logging.h"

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

	if (!pModels->AiInterrogation().CanInterrogate(pFile))
	{
		wxMessageBox(
			Localization::instance().GetString(STRING_ID::STR_INTERROGATE_UNSUPPORTED_MEDIA),
			Localization::instance().GetString(STRING_ID::STR_CONTEXT_INTERROGATE),
			wxOK | wxICON_INFORMATION,
			pParent);
		return;
	}

	std::shared_ptr<wxBusyInfo> pBusy = std::make_shared<wxBusyInfo>(
		Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_BUSY),
		pParent);

	pModels->AiInterrogation().InterrogateImageAsync(
		pFile,
		[pParent, pModels, pFile, fnRefresh, pBusy](const CInterrogateImageResult& result) mutable
		{
			pBusy.reset();

			const bool bHasSuggestions = !result.suggestions.empty();
			const bool bHasDebug = !result.belowThresholdDebug.empty();
			if (!bHasSuggestions && !bHasDebug)
			{
				LOGINFO(
					"%s",
					Localization::instance().GetString(STRING_ID::STR_TAG_INTERROGATE_NONE).ToStdString().c_str());
				return;
			}

			auto fnApply = [pModels, pFile, fnRefresh](
				const std::vector<CTagSuggestion>& rAll,
				const std::vector<CTagSuggestion>& rSelectedNew)
			{
				const bool bChanged =
					pModels->AiInterrogation().ApplyInterrogationResults(
						pFile, rAll, rSelectedNew);
				if (bChanged && fnRefresh)
				{
					fnRefresh();
				}
			};

			if (pModels->AiConfig().AutoAddInterrogationEnabled())
			{
				std::vector<CTagSuggestion> selectedNew;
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

			TagSuggestionDialog dialog(
				pParent,
				pFile,
				result.suggestions,
				result.belowThresholdDebug,
				result.fDebugThreshold);
			if (wxID_OK == dialog.ShowModal())
			{
				fnApply(result.suggestions, dialog.SelectedSuggestions());
			}
		});
}
