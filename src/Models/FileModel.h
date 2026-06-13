#ifndef FILE_MODEL_H
#define FILE_MODEL_H

#include "IFileModel.h"

#include "File.h"

#include <vector>

/* ========================================================================= */
/* ================================ FileModel ============================== */
/* ========================================================================= */
/* View-model for per-file tag/attribute/entity persistence and catalog
   lookups. Delegates storage to TagManager while exposing a narrow API for
   the file-detail panel controllers. Implements IFileModel so controllers
   depend only on the interface. */
/* ========================================================================= */
class FileModel : public IFileModel
{
public:
	const std::vector<PTag>&    AllTags() const override;
	const std::vector<PAttr>&   AllAttributes() const override;
	const std::vector<PEntity>& AllEntities() const override;

	bool AddTagToFile(PFile pFile, PTag pTag) override;
	bool RemoveTagFromFile(PFile pFile, PTag pTag) override;
	bool AddAttributeToFile(PFile pFile, PAttr pAttr) override;
	bool RemoveAttributeFromFile(PFile pFile, PAttr pAttr) override;
	bool AddEntityToFile(PFile pFile, PEntity pEntity) override;
	bool RemoveEntityFromFile(PFile pFile, PEntity pEntity) override;
};

#endif
