#include "Ai/SuggestionVocabularyCache.h"

#include "Models/TagNamePrefixIndex.h"

void CSuggestionVocabularyCache::Clear()
{
	m_modelRecords.clear();
	m_sortedTags.clear();
}

const CSuggestionVocabularyCache::CModelRecord*
CSuggestionVocabularyCache::FindRecord(const std::string& sModelId) const
{
	const CModelRecord* pFound = NULL;
	for (size_t i = 0; i < m_modelRecords.size(); ++i)
	{
		if (m_modelRecords[i].sModelId == sModelId)
		{
			pFound = &m_modelRecords[i];
			break;
		}
	}
	return pFound;
}

bool CSuggestionVocabularyCache::NeedsRebuild(
	const std::vector<IAiModelBackend*>& rBackends) const
{
	size_t unLiveVocabCount = 0;
	bool   bNeedsRebuild    = false;

	for (size_t i = 0; i < rBackends.size(); ++i)
	{
		IAiModelBackend* const pBackend = rBackends[i];
		if (NULL == pBackend)
		{
			continue;
		}

		const IAiModelVocabularyBackend* const pVocab = pBackend->Vocabulary();
		if (NULL == pVocab)
		{
			continue;
		}
		++unLiveVocabCount;

		if (!bNeedsRebuild)
		{
			const std::string sKey = pVocab->VocabularyCacheKey();
			const CModelRecord* const pCached = FindRecord(pBackend->Id());
			if (NULL == pCached || pCached->sCacheKey != sKey)
			{
				bNeedsRebuild = true;
			}
		}
	}

	if (unLiveVocabCount != m_modelRecords.size())
	{
		bNeedsRebuild = true;
	}

	return bNeedsRebuild;
}

void CSuggestionVocabularyCache::Rebuild(
	const std::vector<IAiModelBackend*>& rBackends)
{
	Clear();

	size_t unLiveVocabCount = 0;
	for (size_t i = 0; i < rBackends.size(); ++i)
	{
		if (NULL != rBackends[i] && NULL != rBackends[i]->Vocabulary())
		{
			++unLiveVocabCount;
		}
	}
	m_modelRecords.reserve(unLiveVocabCount);

	for (size_t i = 0; i < rBackends.size(); ++i)
	{
		IAiModelBackend* const pBackend = rBackends[i];
		if (NULL == pBackend)
		{
			continue;
		}

		IAiModelVocabularyBackend* const pVocab = pBackend->Vocabulary();
		if (NULL == pVocab)
		{
			continue;
		}

		CModelRecord entry;
		entry.sModelId  = pBackend->Id();
		entry.sCacheKey = pVocab->VocabularyCacheKey();
		entry.Tags      = pVocab->VocabularyTags();

		m_sortedTags.insert(
			m_sortedTags.end(),
			entry.Tags.begin(),
			entry.Tags.end());
		m_modelRecords.push_back(entry);
	}

	TagNamePrefixIndex::SortUnique(m_sortedTags);
}

const std::vector<std::string>& CSuggestionVocabularyCache::EnsureFresh(
	const std::vector<IAiModelBackend*>& rBackends)
{
	if (NeedsRebuild(rBackends))
	{
		Rebuild(rBackends);
	}
	return m_sortedTags;
}

const std::vector<std::string>& CSuggestionVocabularyCache::Tags() const
{
	return m_sortedTags;
}

const std::vector<CSuggestionVocabularyCache::CModelRecord>&
CSuggestionVocabularyCache::ModelRecords() const
{
	return m_modelRecords;
}
