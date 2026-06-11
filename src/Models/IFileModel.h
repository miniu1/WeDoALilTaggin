#ifndef I_FILE_MODEL_H
#define I_FILE_MODEL_H

#include "File.h"

#include <vector>

/* ========================================================================= */
/* ================================ IFileModel ============================= */
/* ========================================================================= */
/* Abstract view-model contract for per-file tag/attribute/entity persistence
   and catalog lookups. The file-detail panel controllers depend on this
   interface rather than the concrete FileModel. */
/* ========================================================================= */
class IFileModel
{
public:
	virtual ~IFileModel() {}

	virtual const std::vector<PTag>&    AllTags() const       = 0;
	virtual const std::vector<PAttr>&   AllAttributes() const = 0;
	virtual const std::vector<PEntity>& AllEntities() const   = 0;

	virtual bool SaveFileTags(PFile pFile)       = 0;
	virtual bool SaveFileAttributes(PFile pFile) = 0;
	virtual bool SaveFileEntities(PFile pFile)   = 0;

	virtual bool RemoveFileTag(PFile pFile, PTag pTag)          = 0;
	virtual bool RemoveFileAttribute(PFile pFile, PAttr pAttr)  = 0;
	virtual bool RemoveFileEntity(PFile pFile, PEntity pEntity) = 0;
};

#endif
