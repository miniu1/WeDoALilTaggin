#ifndef I_AI_INTERROGATION_MODEL_H
#define I_AI_INTERROGATION_MODEL_H

#include "Ai/InterrogationTypes.h"
#include "File.h"
#include "Tag.h"

#include <vector>

/* UI mediator: interrogation run + apply. No threshold getters (see IAiConfigModel). */
class IAiInterrogationModel
{
public:
	virtual ~IAiInterrogationModel() {}

	virtual void InterrogateImageAsync(
		PFile                  pFile,
		CAiInterrogateCallback fnCallback) = 0;

	virtual bool ApplyInterrogationResults(
		PFile                               pFile,
		const std::vector<CTagSuggestion>&  rAll,
		const std::vector<CTagSuggestion>&  rSelectedNew) = 0;

	virtual void OnManualTagAddedToFile(PFile pFile, PTag pTag) = 0;
};

#endif
