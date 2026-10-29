#ifndef I_AI_INTERROGATION_MODEL_H
#define I_AI_INTERROGATION_MODEL_H

#include "Ai/InterrogationTypes.h"
#include "File.h"
#include "Tag.h"

#include <string>
#include <vector>

/* UI mediator: interrogation run + apply. No threshold getters (see IAiConfigModel). */
class IAiInterrogationModel
{
public:
	virtual ~IAiInterrogationModel() {}

	/* True when at least one AI model supports the file's media kind. */
	virtual bool CanInterrogate(PFile pFile) const = 0;

	virtual void InterrogateImageAsync(
		PFile                  pFile,
		CAiInterrogateCallback fnCallback) = 0;

	virtual void LocalizeTagsAsync(
		PFile                           pFile,
		const std::vector<std::string>& rTagNames,
		CAiLocalizeTagsCallback         fnCallback) = 0;

	virtual bool ApplyInterrogationResults(
		PFile                               pFile,
		const std::vector<CTagSuggestion>&  rAll,
		const std::vector<CTagSuggestion>&  rSelectedNew) = 0;

	virtual void OnManualTagAddedToFile(PFile pFile, PTag pTag) = 0;

	virtual void StoreHeatmap(
		const std::string&     sFilepath,
		const std::string&     sTagName,
		const CSpatialHeatmap& rHeatmap) = 0;

	virtual bool RemoveHeatmap(
		const std::string& sFilepath,
		const std::string& sTagName) = 0;

	virtual const CSpatialHeatmap* GetHeatmap(
		const std::string& sFilepath,
		const std::string& sTagName) const = 0;
};

#endif
