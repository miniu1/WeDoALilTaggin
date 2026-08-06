#ifndef TAG_MANAGER_H
#define TAG_MANAGER_H

#include "File.h" /* entity, attribute, tag */
#include "TagNamePrefixIndex.h"

#include <string>
#include <unordered_map>
#include <vector>

/* Owns and indexes Tag / Attr / Entity / File instances in memory (tables + id lookups).
   Public APIs serialize via AiThreadSafety::ManagersMutex (see docs/threading.md). */
class TagManager {
public:
	static TagManager& instance();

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
	/* Database persistence (sqlite). Each function manages its own connection. */
	/* ----------------------------------------------------------------------- */

	/* Loads every tag / attribute / entity / file row (and their junctions)
	   from the database, populating this manager in dependency order. */
	void LoadAllFromDatabase();

	/* Reserved stubs from the original Ui.cpp implementation. */
	void LoadAllTagsFromDatabase();
	void LoadAllAttributesFromDatabase();
	void LoadAllEntitiesFromDatabase();

	/* Persists a Tag row (SELECT then INSERT). Sets pTag->SetId() on success. */
	void SaveTagToDatabase(PTag pTag);

	/* Persists an Attribute (and its name/value tags) plus attribute_values links. */
	bool SaveAttributeToDatabase(PAttr pAttribute);

	/* Returns true when an attributes row exists with the same name tag and the
	   same attribute_values set. On match, sets pAttr->SetId() to that row id.
	   Name and value tags must already have valid persisted ids. */
	bool DoesAttributeExistInDatabase(PAttr pAttribute);

	/* Ensures an entity row exists, registers it in the in-memory catalog when
	   missing, then persists tags / attributes / sub-entities (recursive). */
	bool SaveEntityToDatabase(PEntity pEntity);

	/* Returns true when a row in `entities` matches pEntity->GetId(). */
	bool DoesEntityExistInDatabase(PEntity pEntity);

	/* Persists a File row plus its tags / attributes / entities links. */
	bool SaveFileToDatabase(PFile pFile);

	/* Persists only the file_tags / file_attributes / file_entities junction rows. */
	bool SaveFileTagsToDatabase(PFile pFile);
	bool SaveFileAttributesToDatabase(PFile pFile);
	bool SaveFileEntitiesToDatabase(PFile pFile);

	/* Persists entity_tags / entity_attributes junction rows for one entity. */
	bool SaveEntityTagsToDatabase(PEntity pEntity);
	bool SaveEntityAttributesToDatabase(PEntity pEntity);

	/* Persists one (entity_id, sub_entity_id) row in entity_sub_entities. */
	bool SaveEntitySubEntityToDatabase(PEntity pParent, PEntity pSubEntity);

	/* Removes one (file_id, tag_id) row from `file_tags` only. */
	bool RemoveFileTagFromDatabase(PFile pFile, PTag pTag);

	/* Removes one (file_id, attribute_id) row from `file_attributes` only. */
	bool RemoveFileAttributeFromDatabase(PFile pFile, PAttr pAttr);

	/* Removes one (file_id, entity_id) row from `file_entities` only. */
	bool RemoveFileEntityFromDatabase(PFile pFile, PEntity pEntity);

	/* Deletes the `files` row plus all junctions for that file (transactional). */
	bool DeleteFileFromDatabase(PFile pFile);

	/* ----------------------------------------------------------------------- */
	/* User-intent mutations (persist + notify HistoryManager).               */
	/* Undo/redo use the raw primitives above and do not re-enter these.      */
	/* ----------------------------------------------------------------------- */

	bool AddTagToFile(PFile pFile, PTag pTag);
	bool RemoveTagFromFile(PFile pFile, PTag pTag);
	bool AddAttributeToFile(PFile pFile, PAttr pAttr);
	bool RemoveAttributeFromFile(PFile pFile, PAttr pAttr);
	bool AddEntityToFile(PFile pFile, PEntity pEntity);
	bool RemoveEntityFromFile(PFile pFile, PEntity pEntity);

	/* Persists pSubEntity (and graph), links it under pParent in memory and DB. */
	bool AddSubEntity(PEntity pParent, PEntity pSubEntity);

	/* Takes ownership of pFile on success; deletes it on failure. */
	bool CommitNewFile(PFile pFile);

	/* Captures history, deletes from DB and memory. */
	bool DeleteFile(PFile pFile);

	/* Wipes every row from Tags.db (transactional), clears in-memory state,
	   then resets history / AI pending queue / feedback (until TAG-43 bus). */
	bool DeleteAllFromDatabase();

	/* Loads tag rows from Tags.db that are missing from the in-memory catalog
	   (e.g. after addTag() left a stale INVALID_ID map slot). */
	void ReconcileTagsFromDatabase();

private:
	TagManager() = default;
	void releaseAll();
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
};

#endif
