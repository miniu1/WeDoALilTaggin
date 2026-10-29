#ifndef AI_INTERROGATION_MODEL_H
#define AI_INTERROGATION_MODEL_H

#include "IAiInterrogationModel.h"

class IAiConfigStore;
class IAiFeedbackStore;
class IAiInterrogationEngine;
class IAiTrainingEngine;
class ITagsModel;

class AiInterrogationModel : public IAiInterrogationModel
{
public:
	AiInterrogationModel(
		IAiInterrogationEngine& rEngine,
		IAiFeedbackStore&       rFeedback,
		IAiConfigStore&         rConfig,
		IAiTrainingEngine&      rTraining,
		ITagsModel&             rTags);

	bool CanInterrogate(PFile pFile) const override;

	void InterrogateImageAsync(
		PFile                  pFile,
		CAiInterrogateCallback fnCallback) override;

	void LocalizeTagsAsync(
		PFile                           pFile,
		const std::vector<std::string>& rTagNames,
		CAiLocalizeTagsCallback         fnCallback) override;

	bool ApplyInterrogationResults(
		PFile                              pFile,
		const std::vector<CTagSuggestion>& rAll,
		const std::vector<CTagSuggestion>& rSelectedNew) override;

	void OnManualTagAddedToFile(PFile pFile, PTag pTag) override;

	void StoreHeatmap(
		const std::string&     sFilepath,
		const std::string&     sTagName,
		const CSpatialHeatmap& rHeatmap) override;

	bool RemoveHeatmap(
		const std::string& sFilepath,
		const std::string& sTagName) override;

	const CSpatialHeatmap* GetHeatmap(
		const std::string& sFilepath,
		const std::string& sTagName) const override;

private:
	void LogInterrogationFeedback(
		PFile                              pFile,
		const std::vector<CTagSuggestion>& rAll,
		const std::vector<CTagSuggestion>& rSelectedNew);

	void PersistSelectedHeatmaps(
		PFile                              pFile,
		const std::vector<CTagSuggestion>& rSelectedNew);

	IAiInterrogationEngine& m_rEngine;
	IAiFeedbackStore&       m_rFeedback;
	IAiConfigStore&         m_rConfig;
	IAiTrainingEngine&      m_rTraining;
	ITagsModel&             m_rTags;
};

#endif
