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

	bool SaveFileTags(PFile pFile) override;
	bool SaveFileAttributes(PFile pFile) override;
	bool SaveFileEntities(PFile pFile) override;

	bool RemoveFileTag(PFile pFile, PTag pTag) override;
	bool RemoveFileAttribute(PFile pFile, PAttr pAttr) override;
	bool RemoveFileEntity(PFile pFile, PEntity pEntity) override;
};

#endif
