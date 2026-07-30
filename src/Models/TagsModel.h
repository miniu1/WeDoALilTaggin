#ifndef TAGS_MODEL_H
#define TAGS_MODEL_H

#include "ITagsModel.h"

#include "File.h"

#include <string>
#include <vector>

class IAiInterrogationEngine;
class IAiTrainingEngine;

/* ========================================================================= */
/* ================================ TagsModel ============================== */
/* ========================================================================= */
/* Mediator for tag/attribute/entity catalog access and file/entity mutations.
   Delegates storage to TagManager; autocomplete merges catalog matches with
   suggestion vocabularies; AI pending-queue side effects go through injected
   training / interrogation engines. */
/* ========================================================================= */
class TagsModel : public ITagsModel
{
public:
	TagsModel(
		IAiTrainingEngine&      rTraining,
		IAiInterrogationEngine& rInterrogation);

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

private:
	bool AddTagToFileInternal(
		PFile pFile,
		PTag  pTag,
		bool  bLogManualClip);

	IAiTrainingEngine&      m_rTraining;
	IAiInterrogationEngine& m_rInterrogation;
};

#endif
