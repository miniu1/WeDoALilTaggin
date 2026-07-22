#ifndef AI_INTERROGATION_SERVICE_H
#define AI_INTERROGATION_SERVICE_H

#include "Ai/ITagSuggestionAiModel.h"
#include "Ai/InterrogationTypes.h"
#include "File.h"

#include <vector>

class IAiConfigStore;

/* TAG-31: run enabled suggestion models and merge results. */
class CAiInterrogationService
{
public:
	explicit CAiInterrogationService(IAiConfigStore& rConfig);

	CInterrogateImageResult Interrogate(
		const std::vector<ITagSuggestionAiModel*>& rModels,
		File*                                      pFile) const;

private:
	IAiConfigStore& m_rConfig;
};

#endif
