#ifndef AI_TAG_EMBEDDING_STORE_H
#define AI_TAG_EMBEDDING_STORE_H

#include "Ai/TagEmbeddingMath.h"

#include <map>
#include <string>
#include <vector>

/* SQLite-backed cache of L2-normalized tag text embeddings, keyed by model. */
class CTagEmbeddingStore
{
public:
	CTagEmbeddingStore();
	explicit CTagEmbeddingStore(const std::string& sDatabasePath);
	~CTagEmbeddingStore();

	CTagEmbeddingStore(const CTagEmbeddingStore&) = delete;
	CTagEmbeddingStore& operator=(const CTagEmbeddingStore&) = delete;

	std::string DatabasePath() const;

	void SetActiveModelKey(const std::string& sModelKey);
	std::string ActiveModelKey() const;

	/* Load all rows for the active model key into memory. */
	bool LoadActiveModelIntoMemory();

	bool HasEmbedding(const std::string& sTagName) const;
	const std::vector<float>* GetEmbedding(const std::string& sTagName) const;

	void PutEmbedding(const std::string& sTagName, const std::vector<float>& rVector);
	void PutEmbeddings(const std::vector<TagEmbeddingMath::EmbeddingEntry>& rEntries);

	std::vector<TagEmbeddingMath::EmbeddingEntry> AllEmbeddings() const;

	void ClearMemoryCache();

private:
	void EnsureSchema();
	bool SaveToDb(const std::string& sTagName, const std::vector<float>& rVector) const;

	std::string m_sDatabasePath;
	std::string m_sModelKey;
	std::map<std::string, std::vector<float> > m_Cache;
};

#endif
