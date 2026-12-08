#ifndef WD_TAGGER_MODEL_BACKEND_H
#define WD_TAGGER_MODEL_BACKEND_H

#include "Ai/IAiModelBackend.h"

/* Primary-capable WD-v3 ONNX adapter (interrogation + vocabulary only). */
class CWdTaggerModelBackend
	: public IAiModelBackend
	, public IAiModelInterrogationBackend
	, public IAiModelVocabularyBackend
{
public:
	std::string    Id() const override;
	EAiBackendRole Role() const override;
	bool           SupportsMediaKind(EMediaKind eKind) const override;

	static bool SupportsMediaKindStatic(EMediaKind eKind);

	IAiModelInterrogationBackend*       Interrogation() override;
	const IAiModelInterrogationBackend* Interrogation() const override;
	IAiModelTrainingBackend*            Training() override;
	const IAiModelTrainingBackend*      Training() const override;
	IAiModelVocabularyBackend*          Vocabulary() override;
	const IAiModelVocabularyBackend*    Vocabulary() const override;

	/* IAiModelInterrogationBackend */
	CInterrogateImageResult Interrogate(File* pFile) override;
	CLocalizeTagsResult LocalizeTags(
		File*                           pFile,
		const std::vector<std::string>& rTagNames) override;
	bool OwnsTag(const std::string& sTag) const override;

	/* IAiModelVocabularyBackend */
	const std::vector<std::string>& VocabularyTags() const override;
	std::string VocabularyCacheKey() const override;
	void InvalidateVocabularyCache() override;
};

#endif
