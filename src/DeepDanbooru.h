#ifndef DEEPDANBOORU_H
#define DEEPDANBOORU_H

#include <vector>
#include <string>
#include "File.h"
#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"

#define DEEPDANBOORU_ROOT_DIR "G:\\DeepDanbooru\\"
#define DEEPDANBOORU_PROJECT_NAME "deepdanbooru-v3-20211112-sgd-e28"
#define DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH \
	DEEPDANBOORU_ROOT_DIR PATH_DELIMITOR DEEPDANBOORU_PROJECT_NAME PATH_DELIMITOR "tags.txt"
#define DEEPDANBOORU_DATABASE_FILEPATH "C:\\Users\\nil\\PycharmProjects\\ai_adven\\train\\test.db"

class CDeepDanbooruManager
{
public:
	static CDeepDanbooruManager& instance();

	CDeepDanbooruManager(const CDeepDanbooruManager&)            = delete;
	CDeepDanbooruManager& operator=(const CDeepDanbooruManager&) = delete;
	CDeepDanbooruManager(CDeepDanbooruManager&&)                 = delete;
	CDeepDanbooruManager& operator=(CDeepDanbooruManager&&)      = delete;

	void AddNewFile (PFile pFile);
	void AddNewTag  (PTag pTag);

	std::vector<PFile>* GetNewFiles (void) const;
	std::vector<PTag>*  GetNewTags  (void) const;

	bool DoesTagExist(PTag pTag) const;

	void Train(void);

private:
	CDeepDanbooruManager() = default;
	~CDeepDanbooruManager() = default;

	std::vector<PFile>   m_NewFiles;
	std::vector<PTag>    m_NewTags;
	std::vector<PAttr>   m_NewAttributes;
	std::vector<PEntity> m_NewEntities;
};

bool DeepDanbooruDoesTagExist(Tag* pTag);
void DeepDanbooruAddTagtoTagsTextFile(PTag pTag);
void DeepDanbooruAddTagToTagsTextFileIfNotExist(PTag pTag);
void DeepDanbooruAddAllNewFilesToDatabase(const std::string& rNewFilesListFilePath);
void DeepDanbooruAddFileToDatabase(PFile pFile);

#endif
