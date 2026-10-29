#ifndef FILE_H
#define FILE_H

#include "Top.h"
#ifdef PURE_C
	#include "GeneralArray.h"
#endif
#include "UniqueGenericEntity.h"
#include "Entity.h"
#include "Attribute.h"
#include "Tag.h"

#ifdef PURE_C

typedef struct File {
	GArray entities;
	GArray attributes;
	GArray tags;
} File, *PFile;

PFile FileCreateDefault(void);
PFile FileCreate(size_t bufSizes); // bufSizes applies to all internal buffers
int   FileAppendEntity(PFile file, PEntity entity);
int   FileAppendAttribute(PFile file, PAttr attr);
int   FileAppendTag(PFile file, PTag tag);
int   FilePrintDetails(PFile file);
int   FileFree(PFile file);

#elif defined(CPP)

#include <vector>
#include <iostream>

#include "Media/MediaFileType.h"

class File : public UniqueGenericEntity {
private:
	std::string          m_sFilePath;
	EMediaKind           m_eMediaKind; /* derived from m_sFilePath; not persisted */

	std::vector<PTag>    tags;
	std::vector<PAttr>   attributes;
	std::vector<PEntity> entities;

public:
	                            File();
	                            File(const File& file);
								File(const int nFileId, const char* pszFilePath);
								File(const int nFileId, const unsigned char* pszFilePath);
	virtual                     ~File();

	int                         addEntity(const PEntity entity);
	const std::vector<PEntity>& getEntities(void) const;
	int                         removeEntity(const PEntity entityToRemove);

	int                         addAttribute(const PAttr attribute);
	const std::vector<PAttr>&   getAttributes(void) const;
	PAttr                       getAttribute(const std::string attrName) const;
	std::string                 getAttributeValueStdString(const std::string attrName) const;
	int                         removeAttribute(const PAttr attributeToRemove);

	int                         addTag(const PTag tag);
	const std::vector<PTag>&    getTags(void) const;
	int                         removeTag(const PTag tagToRemove);

	std::ostream&               print(std::ostream& out) const;

	/* Trailing path component WITHOUT its extension (the "stem").
	   Example: "C:/img/cat.png" -> "cat".
	   For files that have no extension or are dot-prefixed (e.g.
	   ".gitignore"), the full base name is returned unchanged. */
	std::string                 GetFileName() const;

	/* Trailing path component WITH its extension (the basename).
	   Example: "C:/img/cat.png" -> "cat.png". */
	std::string                 GetBaseName() const;

	std::string                 GetFilePath() const;
	void                        SetFilePath(const std::string& sPath);

	/* Media kind classified from the path's extension. */
	EMediaKind                  GetMediaKind() const;

	bool operator==(const File& pOtherFile) const;
};

typedef File& RFile;
typedef File* PFile;

std::ostream& operator<<(std::ostream& out, RFile file);
std::ostream& operator<<(std::ostream& out, PFile file);



#endif

#endif
