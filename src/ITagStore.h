#ifndef I_TAG_STORE_H
#define I_TAG_STORE_H

#include "File.h" /* PTag, PAttr, PEntity, PFile */
#include "TemporalAnnotation.h"

#include <cstdint>
#include <vector>

/*
  Bag of catalog objects loaded from persistence.

  The store allocates Tag / Attr / Entity / File instances into these vectors.
  TagManager takes ownership via addTag/addAttribute/addEntity/addFile, then
  calls ReleaseOwnership() so this destructor does not delete them.
*/
class CTagStoreData
{
public:
	CTagStoreData()
		: m_bOwnsPointers(true)
	{
	}

	~CTagStoreData()
	{
		if (m_bOwnsPointers)
		{
			for (size_t i = 0; i < m_tags.size(); ++i)
			{
				delete m_tags[i];
			}
			for (size_t i = 0; i < m_attributes.size(); ++i)
			{
				delete m_attributes[i];
			}
			for (size_t i = 0; i < m_entities.size(); ++i)
			{
				delete m_entities[i];
			}
			for (size_t i = 0; i < m_files.size(); ++i)
			{
				delete m_files[i];
			}
		}
	}

	CTagStoreData(const CTagStoreData&)            = delete;
	CTagStoreData& operator=(const CTagStoreData&) = delete;

	std::vector<PTag>&          Tags() { return m_tags; }
	const std::vector<PTag>&    Tags() const { return m_tags; }
	std::vector<PAttr>&         Attributes() { return m_attributes; }
	const std::vector<PAttr>&   Attributes() const { return m_attributes; }
	std::vector<PEntity>&       Entities() { return m_entities; }
	const std::vector<PEntity>& Entities() const { return m_entities; }
	std::vector<PFile>&         Files() { return m_files; }
	const std::vector<PFile>&   Files() const { return m_files; }

	/* Caller now owns the pointers; vectors are cleared without delete. */
	void ReleaseOwnership()
	{
		m_bOwnsPointers = false;
		m_tags.clear();
		m_attributes.clear();
		m_entities.clear();
		m_files.clear();
	}

private:
	std::vector<PTag>    m_tags;
	std::vector<PAttr>   m_attributes;
	std::vector<PEntity> m_entities;
	std::vector<PFile>   m_files;
	bool                 m_bOwnsPointers;
};

/*
  Persistence/retrieval surface for the tag catalog (Tags.db today).

  Ownership:
    TagManager does not own the ITagStore pointer it is constructed with.
    The default CSqliteTagStore is a process-lifetime static created in
    TagManager::instance(). Callers that inject a store own that instance.

  Id assignment:
    SaveTag / SaveAttribute / SaveEntity / SaveFile set the object's id on
    successful insert (or to the existing row id on lookup-hit). Nested tag
    saves performed inside SaveAttribute / SaveEntityTags also assign ids.

  Load:
    Granular LoadAll* methods append newly allocated objects to the output
    vectors. Callers own those pointers. LoadAll fills a CTagStoreData bag
    in dependency order (tags, attributes, entities, files).

  Transactions:
    DeleteFile and DeleteAll run in a SQLite transaction (BEGIN/COMMIT,
    ROLLBACK on failure). Other methods open their own connection per call.
*/
class ITagStore
{
public:
	virtual ~ITagStore() {}

	virtual void LoadAll(CTagStoreData& rData) = 0;

	virtual void LoadAllTags(std::vector<PTag>& rTags) = 0;
	virtual void LoadAllAttributes(
		std::vector<PAttr>&      rAttributes,
		const std::vector<PTag>& rTags) = 0;
	virtual void LoadAllEntities(
		std::vector<PEntity>&     rEntities,
		const std::vector<PTag>&  rTags,
		const std::vector<PAttr>& rAttributes) = 0;
	virtual void LoadAllFiles(
		std::vector<PFile>&         rFiles,
		const std::vector<PTag>&    rTags,
		const std::vector<PAttr>&   rAttributes,
		const std::vector<PEntity>& rEntities) = 0;

	/* Persists a tags row (lookup by name, else INSERT). Sets pTag->SetId(). */
	virtual void SaveTag(PTag pTag) = 0;

	/* Persists nested tags, then the attributes row + attribute_values.
	   Does not register the attribute in the in-memory catalog. */
	virtual bool SaveAttribute(PAttr pAttribute) = 0;

	/* True when an attributes row matches name tag + value-tag set.
	   On match, sets pAttr->SetId() to that row id. */
	virtual bool DoesAttributeExist(PAttr pAttribute) = 0;

	/* INSERT INTO entities DEFAULT VALUES. Sets pEntity->SetId() on success.
	   Caller should skip this when DoesEntityExist is already true. */
	virtual bool SaveEntity(PEntity pEntity) = 0;

	/* True when a row in `entities` matches pEntity->GetId(). */
	virtual bool DoesEntityExist(PEntity pEntity) = 0;

	/* Persists a files row (lookup by filepath, else INSERT) plus junctions. */
	virtual bool SaveFile(PFile pFile) = 0;

	virtual bool SaveFileTags(PFile pFile) = 0;
	virtual bool SaveFileAttributes(PFile pFile) = 0;
	virtual bool SaveFileEntities(PFile pFile) = 0;

	virtual bool SaveEntityTags(PEntity pEntity) = 0;
	virtual bool SaveEntityAttributes(PEntity pEntity) = 0;
	virtual bool SaveEntitySubEntity(PEntity pParent, PEntity pSubEntity) = 0;

	virtual bool RemoveFileTag(PFile pFile, PTag pTag) = 0;
	virtual bool RemoveFileAttribute(PFile pFile, PAttr pAttr) = 0;
	virtual bool RemoveFileEntity(PFile pFile, PEntity pEntity) = 0;

	/* Temporal span sidecar (multi-span per file+tag / file+entity). */
	virtual bool LoadFileTagSpans(
		PFile                      pFile,
		std::vector<CFileTagSpan>& rOut) = 0;
	virtual bool InsertFileTagSpan(
		PFile    pFile,
		PTag     pTag,
		int64_t  nStartMs,
		int64_t  nEndMs,
		int64_t* pnOutId) = 0;
	virtual bool UpdateFileTagSpan(
		int64_t nSpanId,
		int64_t nStartMs,
		int64_t nEndMs) = 0;
	virtual bool DeleteFileTagSpan(int64_t nSpanId) = 0;

	virtual bool LoadFileEntitySpans(
		PFile                         pFile,
		std::vector<CFileEntitySpan>& rOut) = 0;
	virtual bool InsertFileEntitySpan(
		PFile    pFile,
		PEntity  pEntity,
		int64_t  nStartMs,
		int64_t  nEndMs,
		int64_t* pnOutId) = 0;
	virtual bool UpdateFileEntitySpan(
		int64_t nSpanId,
		int64_t nStartMs,
		int64_t nEndMs) = 0;
	virtual bool DeleteFileEntitySpan(int64_t nSpanId) = 0;

	/* Cached media duration (ms). Load returns false when no row / NULL duration. */
	virtual bool LoadFileDurationMs(PFile pFile, int64_t* pnOutMs) = 0;
	virtual bool SaveFileDurationMs(PFile pFile, int64_t nDurationMs) = 0;

	/* Deletes the files row plus all junctions for that file (transactional). */
	virtual bool DeleteFile(PFile pFile) = 0;

	/* Wipes every catalog table (transactional). Does not clear in-memory state. */
	virtual bool DeleteAll() = 0;

	/* SQLite stores return the catalog file path. Mocks may return empty. */
	virtual const char* DatabasePath() const { return ""; }
	virtual void SetDatabasePath(const char* pszPath) { (void)pszPath; }
};

#endif
