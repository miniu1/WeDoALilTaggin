#ifndef TAGS_MODEL_H
#define TAGS_MODEL_H

#include "ITagsModel.h"

#include "File.h"

#include <string>
#include <vector>

class IAiTrainingEngine;

/* ========================================================================= */
/* ================================ TagsModel ============================== */
/* ========================================================================= */
/* Mediator for tag/attribute/entity catalog access and file/entity mutations.
   Delegates storage and AI pending side effects to TagManager
   (CreateTagByName, AddTagToFile, RemoveTagFromFile). Autocomplete merges
   catalog matches with suggestion vocabularies from the training engine. */
/* ========================================================================= */
class TagsModel : public ITagsModel
{
public:
	explicit TagsModel(IAiTrainingEngine& rTraining);

	const std::vector<PTag>&    AllTags() const override;
	const std::vector<PAttr>&   AllAttributes() const override;
	const std::vector<PEntity>& AllEntities() const override;

	void ReconcileTags() override;
	std::vector<std::string> TagNamesMatchingPrefix(
		const std::string& sPrefix,
		size_t             unMaxResults =
			TagNamePrefixIndex::kTagAutocompleteMaxResults) const override;

	PTag ResolveOrCreateTag(const std::string& sName) override;

	bool FileHasTag(PFile pFile, const std::string& sName) const override;
	bool AddTagToFile(PFile pFile, PTag pTag) override;
	bool AddTagByNameToFile(
		PFile              pFile,
		const std::string& sName,
		bool               bFromInterrogation = false) override;
	bool RemoveTagFromFile(PFile pFile, PTag pTag) override;
	bool RemoveTagByNameFromFile(PFile pFile, const std::string& sName) override;

	bool AddAttributeToFile(PFile pFile, PAttr pAttr) override;
	bool RemoveAttributeFromFile(PFile pFile, PAttr pAttr) override;
	bool AddEntityToFile(PFile pFile, PEntity pEntity) override;
	bool RemoveEntityFromFile(PFile pFile, PEntity pEntity) override;

	bool PersistEntity(PEntity pEntity) override;
	bool AddSubEntity(PEntity pParent, PEntity pSubEntity) override;

	bool AddTagToEntity(PEntity pEntity, const std::string& sName) override;
	bool AddValueToAttribute(PAttr pAttr, const std::string& sName) override;
	bool AddAttributeToEntity(PEntity pEntity, PAttr pAttr) override;

	bool ListTagSpans(
		PFile                      pFile,
		std::vector<CFileTagSpan>& rOut) override;
	bool AddTagSpan(
		PFile    pFile,
		PTag     pTag,
		int64_t  nStartMs,
		int64_t  nEndMs,
		int64_t* pnOutId = NULL) override;
	bool UpdateTagSpan(
		int64_t nSpanId,
		int64_t nStartMs,
		int64_t nEndMs) override;
	bool RemoveTagSpan(int64_t nSpanId) override;

	bool ListEntitySpans(
		PFile                         pFile,
		std::vector<CFileEntitySpan>& rOut) override;
	bool AddEntitySpan(
		PFile    pFile,
		PEntity  pEntity,
		int64_t  nStartMs,
		int64_t  nEndMs,
		int64_t* pnOutId = NULL) override;
	bool UpdateEntitySpan(
		int64_t nSpanId,
		int64_t nStartMs,
		int64_t nEndMs) override;
	bool RemoveEntitySpan(int64_t nSpanId) override;

private:
	bool BindTagToCatalog(PTag pOldTag, PTag& rCatalogTag);
	void DiscardIfNotCataloged(PTag pTag);
	bool BindAttributeToCatalog(PAttr pAttr);
	bool BindEntityToCatalog(PEntity pEntity);

	IAiTrainingEngine& m_rTraining;
};

#endif
