#ifndef I_TAGS_MODEL_H
#define I_TAGS_MODEL_H

#include "File.h"
#include "TagNamePrefixIndex.h"
#include "TemporalAnnotation.h"

#include <cstdint>
#include <string>
#include <vector>

/* ========================================================================= */
/* ================================ ITagsModel ============================= */
/* ========================================================================= */
/* Abstract mediator contract for tag/attribute/entity catalog access and
   persistence. View controllers depend on this interface rather than
   TagManager or legacy UiHelpers tag APIs. */
/* ========================================================================= */
class ITagsModel
{
public:
	virtual ~ITagsModel() {}

	virtual const std::vector<PTag>&    AllTags() const       = 0;
	virtual const std::vector<PAttr>&   AllAttributes() const = 0;
	virtual const std::vector<PEntity>& AllEntities() const   = 0;

	virtual void ReconcileTags() = 0;

	/* ASCII case-insensitive prefix match: catalog (TagManager) unioned with
	   suggestion-model vocabularies. Returns at most unMaxResults names; does
	   not copy either full list to the UI. */
	virtual std::vector<std::string> TagNamesMatchingPrefix(
		const std::string& sPrefix,
		size_t unMaxResults = TagNamePrefixIndex::kTagAutocompleteMaxResults) const = 0;

	virtual PTag ResolveOrCreateTag(const std::string& sName) = 0;

	virtual bool FileHasTag(PFile pFile, const std::string& sName) const = 0;
	virtual bool AddTagToFile(PFile pFile, PTag pTag)                    = 0;
	virtual bool AddTagByNameToFile(
		PFile              pFile,
		const std::string& sName,
		bool               bFromInterrogation = false) = 0;
	virtual bool RemoveTagFromFile(PFile pFile, PTag pTag)               = 0;
	virtual bool RemoveTagByNameFromFile(PFile pFile, const std::string& sName) = 0;

	virtual bool AddAttributeToFile(PFile pFile, PAttr pAttr)       = 0;
	virtual bool RemoveAttributeFromFile(PFile pFile, PAttr pAttr)  = 0;
	virtual bool AddEntityToFile(PFile pFile, PEntity pEntity)      = 0;
	virtual bool RemoveEntityFromFile(PFile pFile, PEntity pEntity) = 0;

	/* Persist entity row + tags/attrs/sub-entities and register in catalog. */
	virtual bool PersistEntity(PEntity pEntity) = 0;

	/* Persist child if needed, link under parent in memory and DB. */
	virtual bool AddSubEntity(PEntity pParent, PEntity pSubEntity) = 0;

	virtual bool AddTagToEntity(PEntity pEntity, const std::string& sName)   = 0;
	virtual bool AddValueToAttribute(PAttr pAttr, const std::string& sName)   = 0;
	virtual bool AddAttributeToEntity(PEntity pEntity, PAttr pAttr)           = 0;

	/* Temporal span sidecar. Adding a span ensures tag/entity presence on the
	   file; removing the last span keeps presence; removing the annotation
	   clears all its spans. */
	virtual bool ListTagSpans(
		PFile                      pFile,
		std::vector<CFileTagSpan>& rOut) = 0;
	virtual bool AddTagSpan(
		PFile    pFile,
		PTag     pTag,
		int64_t  nStartMs,
		int64_t  nEndMs,
		int64_t* pnOutId = NULL) = 0;
	virtual bool UpdateTagSpan(
		int64_t nSpanId,
		int64_t nStartMs,
		int64_t nEndMs) = 0;
	virtual bool RemoveTagSpan(int64_t nSpanId) = 0;

	virtual bool ListEntitySpans(
		PFile                         pFile,
		std::vector<CFileEntitySpan>& rOut) = 0;
	virtual bool AddEntitySpan(
		PFile    pFile,
		PEntity  pEntity,
		int64_t  nStartMs,
		int64_t  nEndMs,
		int64_t* pnOutId = NULL) = 0;
	virtual bool UpdateEntitySpan(
		int64_t nSpanId,
		int64_t nStartMs,
		int64_t nEndMs) = 0;
	virtual bool RemoveEntitySpan(int64_t nSpanId) = 0;
};

#endif
