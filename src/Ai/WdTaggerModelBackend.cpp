#include "Ai/WdTaggerModelBackend.h"

#include "Ai/WdInterrogator.h"
#include "DeepDanbooruConfig.h"

std::string CWdTaggerModelBackend::Id() const
{
	return "wd-v3";
}

EAiBackendRole CWdTaggerModelBackend::Role() const
{
	EAiBackendRole eRole = EAiBackendRole::Inactive;
	if (PrimaryImageBackend::WdV3
		== DeepDanbooruConfig::instance().PrimaryImageBackendMode())
	{
		eRole = EAiBackendRole::Primary;
	}
	return eRole;
}

bool CWdTaggerModelBackend::SupportsMediaKind(EMediaKind eKind) const
{
	return SupportsMediaKindStatic(eKind);
}

bool CWdTaggerModelBackend::SupportsMediaKindStatic(EMediaKind eKind)
{
	return EMediaKind::Image == eKind;
}

IAiModelInterrogationBackend* CWdTaggerModelBackend::Interrogation()
{
	return this;
}

const IAiModelInterrogationBackend* CWdTaggerModelBackend::Interrogation() const
{
	return this;
}

IAiModelTrainingBackend* CWdTaggerModelBackend::Training()
{
	return NULL;
}

const IAiModelTrainingBackend* CWdTaggerModelBackend::Training() const
{
	return NULL;
}

IAiModelVocabularyBackend* CWdTaggerModelBackend::Vocabulary()
{
	IAiModelVocabularyBackend* pVocab = NULL;
	if (EAiBackendRole::Primary == Role())
	{
		pVocab = this;
	}
	return pVocab;
}

const IAiModelVocabularyBackend* CWdTaggerModelBackend::Vocabulary() const
{
	const IAiModelVocabularyBackend* pVocab = NULL;
	if (EAiBackendRole::Primary == Role())
	{
		pVocab = this;
	}
	return pVocab;
}

CInterrogateImageResult CWdTaggerModelBackend::Interrogate(File* pFile)
{
	CInterrogateImageResult result;
	result.suggestions = Wd::InterrogateImage(pFile);
	result.fDebugThreshold = 0.0f;
	return result;
}

CLocalizeTagsResult CWdTaggerModelBackend::LocalizeTags(
	File* /*pFile*/,
	const std::vector<std::string>& /*rTagNames*/)
{
	/* WD-v3 path has no CAM localize yet. */
	return CLocalizeTagsResult();
}

bool CWdTaggerModelBackend::OwnsTag(const std::string& sTag) const
{
	bool bOwns = false;
	if (DeepDanbooruConfig::instance().IsExpandedTag(sTag))
	{
		bOwns = false;
	}
	else if (Wd::VocabularyTags().empty())
	{
		/* Before selected_tags.csv is on disk, mirror DD baseline ownership
		   so Hybrid merge still partitions against CLIP. */
		bOwns = true;
	}
	else
	{
		bOwns = Wd::VocabularyContains(sTag);
	}
	return bOwns;
}

const std::vector<std::string>& CWdTaggerModelBackend::VocabularyTags() const
{
	return Wd::VocabularyTags();
}

std::string CWdTaggerModelBackend::VocabularyCacheKey() const
{
	return Wd::VocabularyCacheKey();
}

void CWdTaggerModelBackend::InvalidateVocabularyCache()
{
	Wd::InvalidateVocabularyCache();
}
