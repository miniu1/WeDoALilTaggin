#ifndef DEEP_DANBOORU_SUGGESTION_MODEL_H
#define DEEP_DANBOORU_SUGGESTION_MODEL_H

#include "Ai/ITagSuggestionAiModel.h"

class CDeepDanbooruSuggestionModel : public ITagSuggestionAiModel
{
public:
	EInterrogationSource Source() const override;
	std::string          Id() const override;
	CInterrogateImageResult Interrogate(File* pFile) override;
	bool OwnsTag(const std::string& sTag) const override;
};

#endif
