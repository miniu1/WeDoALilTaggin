#ifndef I_AI_MODEL_INTERROGATION_BACKEND_H
#define I_AI_MODEL_INTERROGATION_BACKEND_H

#include "Ai/InterrogationTypes.h"

#include <string>
#include <vector>

class File;

/* Interrogation capability of one concrete AI model.
   Consumed only inside CAiManager / its private services. */
class IAiModelInterrogationBackend
{
public:
	virtual ~IAiModelInterrogationBackend() {}

	virtual CInterrogateImageResult Interrogate(File* pFile) = 0;

	/* Spatial heatmaps for existing tag names (CAM / equivalent).
	   Backends without spatial support return an empty result. */
	virtual CLocalizeTagsResult LocalizeTags(
		File*                           pFile,
		const std::vector<std::string>& rTagNames) = 0;

	/* Used by hybrid merge to decide which tags this model may contribute. */
	virtual bool OwnsTag(const std::string& sTag) const = 0;
};

#endif
