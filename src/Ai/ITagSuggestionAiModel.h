#ifndef I_TAG_SUGGESTION_AI_MODEL_H
#define I_TAG_SUGGESTION_AI_MODEL_H

#include "Ai/InterrogationTypes.h"

#include <string>

class File;

/* One concrete interrogator (DD ResNet, CLIP, …). Distinct from UI
   IAiInterrogationModel. */
class ITagSuggestionAiModel
{
public:
	virtual ~ITagSuggestionAiModel() {}

	virtual EInterrogationSource Source() const = 0;
	virtual std::string          Id() const     = 0;

	virtual CInterrogateImageResult Interrogate(File* pFile) = 0;

	virtual bool OwnsTag(const std::string& sTag) const = 0;
};

#endif
