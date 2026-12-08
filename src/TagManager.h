#ifndef TAG_MANAGER_H
#define TAG_MANAGER_H

#include "File.h" /* entity, attribute, tag */
#include "TemporalAnnotation.h"
#include "TagNamePrefixIndex.h"

#include <string>
#include <unordered_map>
#include <vector>

class ITagStore;

/* Owns and indexes Tag / Attr / Entity / File instances in memory (tables + id lookups).
   Public APIs serialize via AiThreadSafety::ManagersMutex (see docs/threading.md). */
class TagManager {
public:
	static TagManager& instance();

	/* Injected store is not owned. Used by instance() and by tests. */
	explicit TagManager(ITagStore* pStore);

	~TagManager();

	TagManager(const TagManager&) = delete;
	TagManager& operator=(const TagManager&) = delete;
	TagManager(TagManager&&) = delete;
	TagManager& operator=(TagManager&&) = delete;

	void clear();

	/* Add takes ownership. Fails on null or duplicate id for that type. */
	bool addTag(PTag pTag);
	bool addAttribute(PAttr pAttribute);
	bool addEntity(PEntity pEntity);
	bool addFile(PFile pFile);

	/* Drops ownership of the file pointer (deletes). Returns false if unknown. */
	bool removeFile(PFile pFile);

	Tag*    getTagById(ENTITY_ID_T id) const;
	Attr*   getAttributeById(ENTITY_ID_T id) const;
	Entity* getEntityById(ENTITY_ID_T id) const;
	File*   getFileById(ENTITY_ID_T id) const;
	/* Catalog file whose path matches sFilePath exactly, or NULL. */
	File*   FindFileByPath(const std::string& sFilePath) const;

	/* ASCII case-insensitive catalog lookup. Does not create or persist. */
	PTag GetTagByName(const std::string& sName) const;

	/* Idempotent create: existing name returns that tag (no queue).
	   Otherwise addTag + PersistTag; CAiManager::AddNewTag only after
	   persist assigns a real id. Load/reconcile addTag paths do not queue. */
	PTag CreateTagByName(const std::string& sName);

	const std::vector<PTag>&    tags() const;
	const std::vector<PAttr>&   attributes() const;
	const std::vector<PEntity>& entities() const;
	const std::vector<PFile>&   files() const;

	/* O(1) catalog size. Entries in tags() are non-null. */
	size_t TagCount() const;

	/* ASCII case-insensitive prefix match over the in-memory catalog only.
	   Returns at most unMaxResults names; does not copy the full list. */
	std::vector<std::string> TagNamesMatchingPrefix(
		const std::string& sPrefix,
		size_t unMaxResults = TagNamePrefixIndex::kTagAutocompleteMaxResults) const;

	/* ----------------------------------------------------------------------- */
	/* Persist / load (no HistoryManager records).                             */
	/* Models and undo/redo use these; they must not re-enter user-intent APIs.*/
	/* ----------------------------------------------------------------------- */

	void LoadAll();
	void ReconcileTags();
	bool DeleteAll();

	const char* DatabasePath() const;
	void SetDatabasePath(const char* pszPath);

	void PersistTag(PTag pTag);
	bool PersistAttribute(PAttr pAttribute);
	bool PersistEntity(PEntity pEntity);
	bool PersistFile(PFile pFile);

	bool PersistFileTags(PFile pFile);
	bool PersistFileAttributes(PFile pFile);
	bool PersistFileEntities(PFile pFile);
	bool PersistEntityTags(PEntity pEntity);
	bool PersistEntityAttributes(PEntity pEntity);

	bool UnlinkTagFromFile(PFile pFile, PTag pTag);
	bool UnlinkAttributeFromFile(PFile pFile, PAttr pAttr);
	bool UnlinkEntityFromFile(PFile pFile, PEntity pEntity);

	/* Deletes the files row and drops the in-memory pointer. No history.
	   Unlike DeleteFile, does not record HistoryManager. */
	bool ForgetFile(PFile pFile);

	/* ----------------------------------------------------------------------- */
	/* User-intent mutations (persist + HistoryManager + AI pending side      */
	/* effects via CAiManager). Later: event bus (TAG-43) can replace the     */
	/* direct AI calls.                                                       */
	/* ----------------------------------------------------------------------- */

	/* bNotifyManualClip: false for interrogation apply so CLIP feedback is
	   not double-logged as both interrogate accept and manual (TAG-49). */
	bool AddTagToFile(
		PFile pFile,
		PTag  pTag,
		bool  bNotifyManualClip = true);
	bool RemoveTagFromFile(PFile pFile, PTag pTag);

	/* Catalog the child in memory, persist the child, attach to the parent,
	   then persist the parent-child link. */
	bool AddAttributeToFile(PFile pFile, PAttr pAttr);
	bool RemoveAttributeFromFile(PFile pFile, PAttr pAttr);
	bool AddAttributeToEntity(PEntity pEntity, PAttr pAttr);
	bool AddEntityToFile(PFile pFile, PEntity pEntity);
	bool RemoveEntityFromFile(PFile pFile, PEntity pEntity);

	/* Catalog pSubEntity, persist it (and graph), link under pParent in memory and DB. */
	bool AddSubEntity(PEntity pParent, PEntity pSubEntity);

	/* Takes ownership of pFile on success; deletes it on failure. */
	bool CommitNewFile(PFile pFile);

	/* Captures history, deletes from DB and memory. */
	bool DeleteFile(PFile pFile);

	/* Temporal span sidecar + cached media duration (file_media_meta). */
	bool ListTagSpans(PFile pFile, std::vector<CFileTagSpan>& rOut);
	bool InsertTagSpan(
		PFile    pFile,
		PTag     pTag,
		int64_t  nStartMs,
		int64_t  nEndMs,
		int64_t* pnOutId);
	bool UpdateTagSpan(int64_t nSpanId, int64_t nStartMs, int64_t nEndMs);
	bool DeleteTagSpan(int64_t nSpanId);
	bool ListEntitySpans(PFile pFile, std::vector<CFileEntitySpan>& rOut);
	bool InsertEntitySpan(
		PFile    pFile,
		PEntity  pEntity,
		int64_t  nStartMs,
		int64_t  nEndMs,
		int64_t* pnOutId);
	bool UpdateEntitySpan(int64_t nSpanId, int64_t nStartMs, int64_t nEndMs);
	bool DeleteEntitySpan(int64_t nSpanId);
	bool LoadFileDurationMs(PFile pFile, int64_t* pnOutMs);
	bool SaveFileDurationMs(PFile pFile, int64_t nDurationMs);

private:
	void releaseAll();

	void LoadAllFromDatabase();
	void LoadAllTagsFromDatabase();
	void LoadAllAttributesFromDatabase();
	void LoadAllEntitiesFromDatabase();
	void ReconcileTagsFromDatabase();

	void SaveTagToDatabase(PTag pTag);
	bool SaveAttributeToDatabase(PAttr pAttribute);
	bool DoesAttributeExistInDatabase(PAttr pAttribute);
	bool SaveEntityToDatabase(PEntity pEntity);
	bool DoesEntityExistInDatabase(PEntity pEntity);
	bool SaveFileToDatabase(PFile pFile);
	bool SaveFileTagsToDatabase(PFile pFile);
	bool SaveFileAttributesToDatabase(PFile pFile);
	bool SaveFileEntitiesToDatabase(PFile pFile);
	bool SaveEntityTagsToDatabase(PEntity pEntity);
	bool SaveEntityAttributesToDatabase(PEntity pEntity);
	bool SaveEntitySubEntityToDatabase(PEntity pParent, PEntity pSubEntity);
	bool RemoveFileTagFromDatabase(PFile pFile, PTag pTag);
	bool RemoveFileAttributeFromDatabase(PFile pFile, PAttr pAttr);
	bool RemoveFileEntityFromDatabase(PFile pFile, PEntity pEntity);
	bool DeleteFileFromDatabase(PFile pFile);
	bool DeleteAllFromDatabase();

	void PersistNestedAttributes(const std::vector<PAttr>& rAttrs);
	void ReindexAttributeAndTags(PAttr pAttr);
	/* UI-added files are first indexed under INVALID_ID in addFile(), then
	   receive a real id from SaveFileToDatabase. Re-key the id map and
	   drop any stale INVALID_ID entry for this pointer. */
	void ReindexFile(PFile pFile);
	/* Same as ReindexFile for tags created via CreateTag() -> SaveTagToDatabase(). */
	void ReindexTag(PTag pTag);
	/* Same as ReindexFile after SaveAttributeToDatabase assigns a real id. */
	void ReindexAttribute(PAttr pAttr);
	/* Same as ReindexFile after SaveEntityToDatabase assigns a real id. */
	void ReindexEntity(PEntity pEntity);

	/* Put the child in catalog memory (vector; id map only when id is valid).
	   Safe for new objects still keyed as INVALID_ID. */
	bool EnsureTag(PTag pTag);
	bool EnsureAttribute(PAttr pAttr);
	bool EnsureEntity(PEntity pEntity);

	/* Remove from catalog indexes without deleting. Used when persist reuses
	   an existing row whose canonical pointer is already in the catalog. */
	void DropAttributeFromCatalog(PAttr pAttr);
	void DropEntityFromCatalog(PEntity pEntity);

	void InvalidateTagNameIndex() const;
	void EnsureTagNameIndex() const;

	std::vector<PTag>    m_tags;
	std::vector<PAttr>   m_attributes;
	std::vector<PEntity> m_entities;
	std::vector<PFile>   m_files;

	std::unordered_map<ENTITY_ID_T, PTag>    m_tagById;
	std::unordered_map<ENTITY_ID_T, PAttr>   m_attributeById;
	std::unordered_map<ENTITY_ID_T, PEntity> m_entityById;
	std::unordered_map<ENTITY_ID_T, PFile>   m_fileById;

	/* Pointers into m_tags, sorted by ASCII case-insensitive name. */
	mutable bool              m_bTagNameIndexDirty = true;
	mutable std::vector<PTag> m_tagsSortedByName;

	/* Not owned. Default instance is the process-lifetime CSqliteTagStore. */
	ITagStore* m_pTagStore = NULL;
};

#endif
