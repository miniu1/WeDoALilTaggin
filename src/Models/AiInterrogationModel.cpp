#include "AiInterrogationModel.h"

#include "Ai/IAiConfigStore.h"
#include "Ai/IAiFeedbackStore.h"
#include "Ai/IAiInterrogationEngine.h"
#include "Ai/IAiTrainingEngine.h"
#include "Ai/InterrogationTypes.h"
#include "ITagsModel.h"

#include <set>

AiInterrogationModel::AiInterrogationModel(
	IAiInterrogationEngine& rEngine,
	IAiFeedbackStore&       rFeedback,
	IAiConfigStore&         rConfig,
	IAiTrainingEngine&      rTraining,
	ITagsModel&             rTags)
	: m_rEngine(rEngine),
	  m_rFeedback(rFeedback),
	  m_rConfig(rConfig),
	  m_rTraining(rTraining),
	  m_rTags(rTags)
{
	(void)m_rTraining;
}

bool AiInterrogationModel::CanInterrogate(PFile pFile) const
{
	return m_rEngine.CanInterrogate(pFile);
}

void AiInterrogationModel::InterrogateImageAsync(
	PFile                  pFile,
	CAiInterrogateCallback fnCallback)
{
	if (!CanInterrogate(pFile))
	{
		if (fnCallback)
		{
			fnCallback(CInterrogateImageResult());
		}
	}
	else
	{
		m_rEngine.InterrogateAsync(pFile, std::move(fnCallback));
	}
}

void AiInterrogationModel::LocalizeTagsAsync(
	PFile                           pFile,
	const std::vector<std::string>& rTagNames,
	CAiLocalizeTagsCallback         fnCallback)
{
	m_rEngine.LocalizeTagsAsync(pFile, rTagNames, std::move(fnCallback));
}

void AiInterrogationModel::LogInterrogationFeedback(
	PFile                              pFile,
	const std::vector<CTagSuggestion>& rAll,
	const std::vector<CTagSuggestion>& rSelectedNew)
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
		if (m_rTags.FileHasTag(pFile, rAll[i].sTag))
		{
			onFileBeforeApply.insert(rAll[i].sTag);
		}
	}

	const int nSession = m_rFeedback.BeginFeedbackSession();
	const std::string sFingerprint = m_rConfig.ModelFingerprint();
	const std::string sPath = pFile->GetFilePath();

	for (size_t i = 0; i < rAll.size(); ++i)
	{
		const CTagSuggestion& item = rAll[i];
		const std::string sSource = InterrogationSourceToString(item.eSource);
		const bool bAccepted =
			(onFileBeforeApply.find(item.sTag) != onFileBeforeApply.end())
			|| (selectedNewTags.find(item.sTag) != selectedNewTags.end());
		m_rFeedback.Log(
			sPath,
			item.sTag,
			item.fScore,
			sSource,
			bAccepted,
			nSession,
			sFingerprint);
	}
}

void AiInterrogationModel::PersistSelectedHeatmaps(
	PFile                              pFile,
	const std::vector<CTagSuggestion>& rSelectedNew)
{
	if (NULL == pFile)
	{
		return;
	}
	const std::string sPath = pFile->GetFilePath();
	for (size_t i = 0; i < rSelectedNew.size(); ++i)
	{
		const CTagSuggestion& item = rSelectedNew[i];
		if (item.Heatmap.HasData())
		{
			m_rEngine.StoreHeatmap(sPath, item.sTag, item.Heatmap);
		}
	}
}

bool AiInterrogationModel::ApplyInterrogationResults(
	PFile                              pFile,
	const std::vector<CTagSuggestion>& rAll,
	const std::vector<CTagSuggestion>& rSelectedNew)
{
	bool bChanged = false;

	if (NULL == pFile)
	{
	}
	else
	{
		LogInterrogationFeedback(pFile, rAll, rSelectedNew);

		for (size_t i = 0; i < rSelectedNew.size(); ++i)
		{
			if (m_rTags.AddTagByNameToFile(pFile, rSelectedNew[i].sTag, true))
			{
				bChanged = true;
			}
		}

		PersistSelectedHeatmaps(pFile, rSelectedNew);
		m_rEngine.PromoteAcceptedSecondaryTags(rSelectedNew);
	}

	return bChanged;
}

void AiInterrogationModel::OnManualTagAddedToFile(PFile pFile, PTag pTag)
{
	m_rEngine.OnManualTagAddedToFile(pFile, pTag);
}

void AiInterrogationModel::StoreHeatmap(
	const std::string&     sFilepath,
	const std::string&     sTagName,
	const CSpatialHeatmap& rHeatmap)
{
	m_rEngine.StoreHeatmap(sFilepath, sTagName, rHeatmap);
}

bool AiInterrogationModel::RemoveHeatmap(
	const std::string& sFilepath,
	const std::string& sTagName)
{
	return m_rEngine.RemoveHeatmap(sFilepath, sTagName);
}

const CSpatialHeatmap* AiInterrogationModel::GetHeatmap(
	const std::string& sFilepath,
	const std::string& sTagName) const
{
	return m_rEngine.GetHeatmap(sFilepath, sTagName);
}
