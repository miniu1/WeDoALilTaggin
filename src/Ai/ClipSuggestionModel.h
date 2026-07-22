#ifndef CLIP_SUGGESTION_MODEL_H
#define CLIP_SUGGESTION_MODEL_H

#include "Ai/ITagSuggestionAiModel.h"

class CClipSuggestionModel : public ITagSuggestionAiModel
{
public:
	EInterrogationSource Source() const override;
	std::string          Id() const override;
	CInterrogateImageResult Interrogate(File* pFile) override;
	bool OwnsTag(const std::string& sTag) const override;
};

#endif
