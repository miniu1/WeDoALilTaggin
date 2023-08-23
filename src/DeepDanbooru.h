#ifndef DEEPDANBOORU_H
#define DEEPDANBOORU_H

#include <vector>
#include "File.h"
#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"

class CDeepDanbooruManager
{
private:
	std::vector<PFile>   m_NewFiles;
	std::vector<PTag>    m_NewTags;
	std::vector<PAttr>   m_NewAttributes;
	std::vector<PEntity> m_NewEntities;

public:
	void AddNewFile (PFile pFile);
	void AddNewTag  (PTag pTag);

	std::vector<PFile>* GetNewFiles (void) const;
	std::vector<PTag>*  GetNewTags  (void) const;

	bool DoesTagExist(PTag pTag) const;

	void Train(void);
};

#endif