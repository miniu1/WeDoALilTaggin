#ifndef I_AI_INTERROGATION_ENGINE_H
#define I_AI_INTERROGATION_ENGINE_H

#include "Ai/InterrogationTypes.h"
#include "File.h"
#include "Tag.h"

#include <vector>

class IAiInterrogationEngine
{
public:
	virtual ~IAiInterrogationEngine() {}

	/* True when at least one registered interrogation model supports the
	   file's media kind. */
	virtual bool CanInterrogate(PFile pFile) = 0;

	virtual CInterrogateImageResult Interrogate(PFile pFile) = 0;

	virtual void InterrogateAsync(PFile pFile, CAiInterrogateCallback fnCallback) = 0;

	virtual CLocalizeTagsResult LocalizeTags(
		PFile                           pFile,
		const std::vector<std::string>& rTagNames) = 0;

	virtual void LocalizeTagsAsync(
		PFile                           pFile,
		const std::vector<std::string>& rTagNames,
		CAiLocalizeTagsCallback         fnCallback) = 0;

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

	virtual void PromoteAcceptedSecondaryTags(
		const std::vector<CTagSuggestion>& rAccepted) = 0;

	virtual void OnManualTagAddedToFile(PFile pFile, PTag pTag) = 0;
};

#endif
