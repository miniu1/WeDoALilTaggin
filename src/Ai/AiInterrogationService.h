#ifndef AI_INTERROGATION_SERVICE_H
#define AI_INTERROGATION_SERVICE_H

#include "Ai/IAiModelBackend.h"
#include "Ai/InterrogationTypes.h"
#include "File.h"

#include <string>
#include <vector>

class IAiConfigStore;

/* TAG-31: run enabled model backends and merge results. Manager-internal. */
class CAiInterrogationService
{
public:
	explicit CAiInterrogationService(IAiConfigStore& rConfig);

	CInterrogateImageResult Interrogate(
		const std::vector<IAiModelBackend*>& rBackends,
		File*                                pFile) const;

	CLocalizeTagsResult LocalizeTags(
		const std::vector<IAiModelBackend*>& rBackends,
		File*                                pFile,
		const std::vector<std::string>&      rTagNames) const;

private:
	IAiConfigStore& m_rConfig;
};

#endif
