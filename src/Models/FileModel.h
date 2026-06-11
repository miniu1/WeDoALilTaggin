#ifndef FILE_MODEL_H
#define FILE_MODEL_H

#include "File.h"

#include <vector>

/* ========================================================================= */
/* ================================ FileModel ============================== */
/* ========================================================================= */
/* View-model for per-file tag/attribute/entity persistence and catalog
   lookups. Delegates storage to TagManager while exposing a narrow API for
   the file-detail panel controllers. */
/* ========================================================================= */
class FileModel
{
public:
	const std::vector<PTag>&    AllTags() const;
	const std::vector<PAttr>&   AllAttributes() const;
	const std::vector<PEntity>& AllEntities() const;

	bool SaveFileTags(PFile pFile);
	bool SaveFileAttributes(PFile pFile);
	bool SaveFileEntities(PFile pFile);

	bool RemoveFileTag(PFile pFile, PTag pTag);
	bool RemoveFileAttribute(PFile pFile, PAttr pAttr);
	bool RemoveFileEntity(PFile pFile, PEntity pEntity);
};

#endif
