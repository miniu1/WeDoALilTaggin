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

	virtual CInterrogateImageResult Interrogate(PFile pFile) = 0;

	virtual void InterrogateAsync(PFile pFile, CAiInterrogateCallback fnCallback) = 0;

	virtual void PromoteAcceptedSecondaryTags(
		const std::vector<CTagSuggestion>& rAccepted) = 0;

	virtual void OnManualTagAddedToFile(PFile pFile, PTag pTag) = 0;
};

#endif
