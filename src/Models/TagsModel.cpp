#include "TagsModel.h"

#include "Ai/CAiManager.h"
#include "Tag.h"
#include "TagManager.h"
#include "TagNamePrefixIndex.h"

namespace {

PTag FindTagByName(const std::string& sName)
{
	PTag pFound = NULL;
	const std::vector<PTag>& rTags = TagManager::instance().tags();
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		const PTag pTag = rTags.at(i);
		if (NULL != pTag
			&& TagNamePrefixIndex::AsciiEqualCI(pTag->getName(), sName))
		{
			pFound = pTag;
			break;
		}
	}
	return pFound;
}

bool EntityHasTag(PEntity pEntity, const std::string& sName)
{
	bool bHasTag = false;

	if (NULL == pEntity || sName.empty())
	{
	}
	else
	{
		const std::vector<PTag>& rTags = pEntity->GetTags();
		for (size_t i = 0; i < rTags.size(); ++i)
		{
			if (NULL != rTags[i]
				&& TagNamePrefixIndex::AsciiEqualCI(rTags[i]->getName(), sName))
			{
				bHasTag = true;
				break;
			}
		}
	}

	return bHasTag;
}

bool AttributeHasValue(PAttr pAttr, const std::string& sName)
{
	bool bHasValue = false;

	if (NULL == pAttr || sName.empty())
	{
	}
	else
	{
		const std::vector<PTag>& rVals = pAttr->getVals();
		for (size_t i = 0; i < rVals.size(); ++i)
		{
			if (NULL != rVals[i]
				&& TagNamePrefixIndex::AsciiEqualCI(rVals[i]->getName(), sName))
			{
				bHasValue = true;
				break;
			}
		}
	}

	return bHasValue;
}

} /* anonymous namespace */

const std::vector<PTag>& TagsModel::AllTags() const
{
	return TagManager::instance().tags();
}

const std::vector<PAttr>& TagsModel::AllAttributes() const
{
	return TagManager::instance().attributes();
}

const std::vector<PEntity>& TagsModel::AllEntities() const
{
	return TagManager::instance().entities();
}

void TagsModel::ReconcileTags()
{
	TagManager::instance().ReconcileTagsFromDatabase();
}

std::vector<std::string> TagsModel::TagNamesMatchingPrefix(
	const std::string& sPrefix,
	size_t             unMaxResults) const
{
	std::vector<std::string> merged;

	if (0 == unMaxResults)
	{
	}
	else
	{
		const std::vector<std::string> catalogMatches =
			TagManager::instance().TagNamesMatchingPrefix(sPrefix, unMaxResults);
		const std::vector<std::string> suggestionMatches =
			TagNamePrefixIndex::NamesMatchingPrefix(
				CAiManager::instance().SuggestionVocabularyTags(),
				sPrefix,
				unMaxResults);
		merged = TagNamePrefixIndex::MergeMatchedNameLists(
			catalogMatches,
			suggestionMatches,
			unMaxResults);
	}

	return merged;
}

PTag TagsModel::ResolveOrCreateTag(const std::string& sName)
{
	PTag pTagRet = NULL;

	if (sName.empty())
	{
	}
	else
	{
		pTagRet = FindTagByName(sName);
		if (NULL == pTagRet)
		{
			PTag pNewTag = new Tag(sName);
			if (TagManager::instance().addTag(pNewTag))
			{
				TagManager::instance().SaveTagToDatabase(pNewTag);
				pTagRet = pNewTag;
			}
			else
			{
				delete pNewTag;
				pTagRet = FindTagByName(sName);
			}
		}
		if (NULL != pTagRet
			&& !CAiManager::instance().DoesTagExistInVocabulary(pTagRet))
		{
			CAiManager::instance().AddNewTag(pTagRet);
		}
	}

	return pTagRet;
}

bool TagsModel::FileHasTag(PFile pFile, const std::string& sName) const
{
	bool bHasTag = false;

	if (NULL != pFile && !sName.empty())
	{
		const std::vector<PTag>& rTags = pFile->getTags();
		for (size_t i = 0; i < rTags.size(); ++i)
		{
			if (NULL != rTags[i]
				&& TagNamePrefixIndex::AsciiEqualCI(rTags[i]->getName(), sName))
			{
				bHasTag = true;
				break;
			}
		}
	}

	return bHasTag;
}

bool TagsModel::AddTagToFileInternal(PFile pFile, PTag pTag, bool bLogManualClip)
{
	bool bOk = false;

	if (NULL == pFile || NULL == pTag)
	{
	}
	else
	{
		bOk = TagManager::instance().AddTagToFile(pFile, pTag);
		if (bOk)
		{
			CAiManager::instance().MarkFileDirty(pFile);
			if (bLogManualClip)
			{
				CAiManager::instance().OnManualTagAddedToFile(pFile, pTag);
			}
		}
	}

	return bOk;
}

bool TagsModel::AddTagToFile(PFile pFile, PTag pTag)
{
	return AddTagToFileInternal(pFile, pTag, true);
}

bool TagsModel::AddTagByNameToFile(
	PFile              pFile,
	const std::string& sName,
	bool               bFromInterrogation)
{
	bool bOk = false;

	if (NULL == pFile || sName.empty())
	{
	}
	else if (FileHasTag(pFile, sName))
	{
	}
	else
	{
		PTag const pTag = ResolveOrCreateTag(sName);
		if (NULL != pTag)
		{
			bOk = AddTagToFileInternal(pFile, pTag, !bFromInterrogation);
		}
	}

	return bOk;
}

bool TagsModel::RemoveTagFromFile(PFile pFile, PTag pTag)
{
	const bool bOk = TagManager::instance().RemoveTagFromFile(pFile, pTag);
	if (bOk)
	{
		CAiManager::instance().MarkFileDirty(pFile);
		CAiManager::instance().RemoveNewTagIfUnused(pTag);
	}
	return bOk;
}

bool TagsModel::RemoveTagByNameFromFile(PFile pFile, const std::string& sName)
{
	bool bOk = false;

	if (NULL != pFile && !sName.empty())
	{
		const std::vector<PTag>& rTags = pFile->getTags();
		for (size_t i = 0; i < rTags.size(); ++i)
		{
			const PTag pTag = rTags[i];
			if (NULL != pTag && pTag->getName() == sName)
			{
				bOk = RemoveTagFromFile(pFile, pTag);
				break;
			}
		}
	}

	return bOk;
}

bool TagsModel::AddAttributeToFile(PFile pFile, PAttr pAttr)
{
	return TagManager::instance().AddAttributeToFile(pFile, pAttr);
}

bool TagsModel::RemoveAttributeFromFile(PFile pFile, PAttr pAttr)
{
	return TagManager::instance().RemoveAttributeFromFile(pFile, pAttr);
}

bool TagsModel::AddEntityToFile(PFile pFile, PEntity pEntity)
{
	return TagManager::instance().AddEntityToFile(pFile, pEntity);
}

bool TagsModel::RemoveEntityFromFile(PFile pFile, PEntity pEntity)
{
	return TagManager::instance().RemoveEntityFromFile(pFile, pEntity);
}

bool TagsModel::AddTagToEntity(PEntity pEntity, const std::string& sName)
{
	bool bOk = false;

	if (NULL == pEntity || sName.empty())
	{
	}
	else if (EntityHasTag(pEntity, sName))
	{
		bOk = true;
	}
	else
	{
		PTag const pTag = ResolveOrCreateTag(sName);
		if (NULL != pTag)
		{
			pEntity->AddTag(pTag);
			bOk = TagManager::instance().SaveEntityTagsToDatabase(pEntity);
			if (!bOk)
			{
				pEntity->RemoveTag(pTag);
			}
		}
	}

	return bOk;
}

bool TagsModel::AddValueToAttribute(PAttr pAttr, const std::string& sName)
{
	bool bOk = false;

	if (NULL == pAttr || sName.empty())
	{
	}
	else if (AttributeHasValue(pAttr, sName))
	{
		bOk = true;
	}
	else
	{
		PTag const pTag = ResolveOrCreateTag(sName);
		if (NULL != pTag)
		{
			pAttr->addVal(pTag);
			bOk = TagManager::instance().SaveAttributeToDatabase(pAttr);
			if (!bOk)
			{
				pAttr->removeVal(pTag);
			}
		}
	}

	return bOk;
}

bool TagsModel::AddAttributeToEntity(PEntity pEntity, PAttr pAttr)
{
	bool bOk = false;

	if (NULL == pEntity || NULL == pAttr)
	{
	}
	else
	{
		pEntity->AddAttribute(pAttr);
		bOk = TagManager::instance().SaveEntityAttributesToDatabase(pEntity);
		if (!bOk)
		{
			pEntity->RemoveAttribute(pAttr);
		}
	}

	return bOk;
}

