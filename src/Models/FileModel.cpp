#include "FileModel.h"

#include "ClipManualTags.h"
#include "DeepDanbooru.h"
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

bool FileModel::AddTagToFile(PFile pFile, PTag pTag)
{
	const bool bOk = TagManager::instance().AddTagToFile(pFile, pTag);
	if (bOk)
	{
		CDeepDanbooruManager::instance().MarkFileDirty(pFile);
		/* TODO(TAG-49): skip when tag came from interrogation accept — duplicates clip row
		   and shadows the interrogation session in CollectClipTrainSamples. */
		LogManualClipTagIfCandidate(pFile, pTag);
	}
	return bOk;
}

bool FileModel::RemoveTagFromFile(PFile pFile, PTag pTag)
{
	const bool bOk = TagManager::instance().RemoveTagFromFile(pFile, pTag);
	if (bOk)
	{
		CDeepDanbooruManager::instance().MarkFileDirty(pFile);
		CDeepDanbooruManager::instance().RemoveNewTagIfUnused(pTag);
	}
	return bOk;
}

bool FileModel::AddAttributeToFile(PFile pFile, PAttr pAttr)
{
	return TagManager::instance().AddAttributeToFile(pFile, pAttr);
}

bool FileModel::RemoveAttributeFromFile(PFile pFile, PAttr pAttr)
{
	return TagManager::instance().RemoveAttributeFromFile(pFile, pAttr);
}

bool FileModel::AddEntityToFile(PFile pFile, PEntity pEntity)
{
	return TagManager::instance().AddEntityToFile(pFile, pEntity);
}

bool FileModel::RemoveEntityFromFile(PFile pFile, PEntity pEntity)
{
	return TagManager::instance().RemoveEntityFromFile(pFile, pEntity);
}
