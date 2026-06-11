#include "FileModel.h"

#include "TagManager.h"

const std::vector<PTag>& FileModel::AllTags() const
{
	return TagManager::instance().tags();
}

const std::vector<PAttr>& FileModel::AllAttributes() const
{
	return TagManager::instance().attributes();
}

const std::vector<PEntity>& FileModel::AllEntities() const
{
	return TagManager::instance().entities();
}

bool FileModel::SaveFileTags(PFile pFile)
{
	return TagManager::instance().SaveFileTagsToDatabase(pFile);
}

bool FileModel::SaveFileAttributes(PFile pFile)
{
	return TagManager::instance().SaveFileAttributesToDatabase(pFile);
}

bool FileModel::SaveFileEntities(PFile pFile)
{
	return TagManager::instance().SaveFileEntitiesToDatabase(pFile);
}

bool FileModel::RemoveFileTag(PFile pFile, PTag pTag)
{
	return TagManager::instance().RemoveFileTagFromDatabase(pFile, pTag);
}

bool FileModel::RemoveFileAttribute(PFile pFile, PAttr pAttr)
{
	return TagManager::instance().RemoveFileAttributeFromDatabase(pFile, pAttr);
}

bool FileModel::RemoveFileEntity(PFile pFile, PEntity pEntity)
{
	return TagManager::instance().RemoveFileEntityFromDatabase(pFile, pEntity);
}
