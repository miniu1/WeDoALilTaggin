#ifndef FAKE_TAG_STORE_H
#define FAKE_TAG_STORE_H

#include "ITagStore.h"
#include "TemporalAnnotation.h"

#include <string>
#include <vector>

/* In-memory ITagStore for unit tests. Does not touch SQLite.
   Seeded pointers are not owned; the test (or CTagStoreData after LoadAll)
   owns them. */
class CFakeTagStore : public ITagStore
{
public:
	int m_nSaveTagCalls   = 0;
	int m_nDeleteAllCalls = 0;
	int m_nLoadAllCalls   = 0;

	void SeedTag(PTag pTag)
	{
		m_seedTags.push_back(pTag);
	}

	void LoadAll(CTagStoreData& rData) override
	{
		++m_nLoadAllCalls;
		LoadAllTags(rData.Tags());
		LoadAllAttributes(rData.Attributes(), rData.Tags());
		LoadAllEntities(rData.Entities(), rData.Tags(), rData.Attributes());
		LoadAllFiles(rData.Files(), rData.Tags(), rData.Attributes(), rData.Entities());
	}

	void LoadAllTags(std::vector<PTag>& rTags) override
	{
		for (size_t i = 0; i < m_seedTags.size(); ++i)
		{
			rTags.push_back(m_seedTags[i]);
		}
	}

	void LoadAllAttributes(
		std::vector<PAttr>&      rAttributes,
		const std::vector<PTag>& rTags) override
	{
		(void)rAttributes;
		(void)rTags;
	}

	void LoadAllEntities(
		std::vector<PEntity>&     rEntities,
		const std::vector<PTag>&  rTags,
		const std::vector<PAttr>& rAttributes) override
	{
		(void)rEntities;
		(void)rTags;
		(void)rAttributes;
	}

	void LoadAllFiles(
		std::vector<PFile>&         rFiles,
		const std::vector<PTag>&    rTags,
		const std::vector<PAttr>&   rAttributes,
		const std::vector<PEntity>& rEntities) override
	{
		(void)rFiles;
		(void)rTags;
		(void)rAttributes;
		(void)rEntities;
	}

	void SaveTag(PTag pTag) override
	{
		++m_nSaveTagCalls;
		(void)pTag;
	}

	bool SaveAttribute(PAttr pAttribute) override
	{
		(void)pAttribute;
		return false;
	}

	bool DoesAttributeExist(PAttr pAttribute) override
	{
		(void)pAttribute;
		return false;
	}

	bool SaveEntity(PEntity pEntity) override
	{
		(void)pEntity;
		return false;
	}

	bool DoesEntityExist(PEntity pEntity) override
	{
		(void)pEntity;
		return false;
	}

	bool SaveFile(PFile pFile) override
	{
		(void)pFile;
		return false;
	}

	bool SaveFileTags(PFile pFile) override
	{
		(void)pFile;
		return false;
	}

	bool SaveFileAttributes(PFile pFile) override
	{
		(void)pFile;
		return false;
	}

	bool SaveFileEntities(PFile pFile) override
	{
		(void)pFile;
		return false;
	}

	bool SaveEntityTags(PEntity pEntity) override
	{
		(void)pEntity;
		return false;
	}

	bool SaveEntityAttributes(PEntity pEntity) override
	{
		(void)pEntity;
		return false;
	}

	bool SaveEntitySubEntity(PEntity pParent, PEntity pSubEntity) override
	{
		(void)pParent;
		(void)pSubEntity;
		return false;
	}

	bool RemoveFileTag(PFile pFile, PTag pTag) override
	{
		(void)pFile;
		(void)pTag;
		return false;
	}

	bool RemoveFileAttribute(PFile pFile, PAttr pAttr) override
	{
		(void)pFile;
		(void)pAttr;
		return false;
	}

	bool RemoveFileEntity(PFile pFile, PEntity pEntity) override
	{
		(void)pFile;
		(void)pEntity;
		return false;
	}

	bool LoadFileTagSpans(
		PFile                      pFile,
		std::vector<CFileTagSpan>& rOut) override
	{
		(void)pFile;
		rOut.clear();
		return true;
	}

	bool InsertFileTagSpan(
		PFile    pFile,
		PTag     pTag,
		int64_t  nStartMs,
		int64_t  nEndMs,
		int64_t* pnOutId) override
	{
		(void)pFile;
		(void)pTag;
		(void)nStartMs;
		(void)nEndMs;
		if (NULL != pnOutId)
		{
			*pnOutId = TemporalAnnotation::kInvalidSpanId;
		}
		return false;
	}

	bool UpdateFileTagSpan(
		int64_t nSpanId,
		int64_t nStartMs,
		int64_t nEndMs) override
	{
		(void)nSpanId;
		(void)nStartMs;
		(void)nEndMs;
		return false;
	}

	bool DeleteFileTagSpan(int64_t nSpanId) override
	{
		(void)nSpanId;
		return false;
	}

	bool LoadFileEntitySpans(
		PFile                         pFile,
		std::vector<CFileEntitySpan>& rOut) override
	{
		(void)pFile;
		rOut.clear();
		return true;
	}

	bool InsertFileEntitySpan(
		PFile    pFile,
		PEntity  pEntity,
		int64_t  nStartMs,
		int64_t  nEndMs,
		int64_t* pnOutId) override
	{
		(void)pFile;
		(void)pEntity;
		(void)nStartMs;
		(void)nEndMs;
		if (NULL != pnOutId)
		{
			*pnOutId = TemporalAnnotation::kInvalidSpanId;
		}
		return false;
	}

	bool UpdateFileEntitySpan(
		int64_t nSpanId,
		int64_t nStartMs,
		int64_t nEndMs) override
	{
		(void)nSpanId;
		(void)nStartMs;
		(void)nEndMs;
		return false;
	}

	bool DeleteFileEntitySpan(int64_t nSpanId) override
	{
		(void)nSpanId;
		return false;
	}

	bool LoadFileDurationMs(PFile pFile, int64_t* pnOutMs) override
	{
		(void)pFile;
		if (NULL != pnOutMs)
		{
			*pnOutMs = 0;
		}
		return false;
	}

	bool SaveFileDurationMs(PFile pFile, int64_t nDurationMs) override
	{
		(void)pFile;
		(void)nDurationMs;
		return false;
	}

	bool DeleteFile(PFile pFile) override
	{
		(void)pFile;
		return false;
	}

	bool DeleteAll() override
	{
		++m_nDeleteAllCalls;
		return true;
	}

	const char* DatabasePath() const override
	{
		return m_sDatabasePath.c_str();
	}

	void SetDatabasePath(const char* pszPath) override
	{
		m_sDatabasePath = (NULL != pszPath) ? pszPath : "";
	}

private:
	std::vector<PTag> m_seedTags;
	std::string       m_sDatabasePath;
};

#endif
