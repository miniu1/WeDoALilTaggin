#include "TagsModel.h"

#include "ClipManualTags.h"
#include "DeepDanbooru.h"
#include "DeepDanbooruConfig.h"
#include "SuggestionRouter.h"
#include "Tag.h"
#include "TagFeedbackStore.h"
#include "TagManager.h"

#include <set>

namespace {

PTag FindTagByName(const std::string& sName)
{
	const std::vector<PTag>& rTags = TagManager::instance().tags();
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		const PTag pTag = rTags.at(i);
		if (NULL != pTag && *pTag == sName)
		{
			return pTag;
		}
	}
	return NULL;
}

bool EntityHasTag(PEntity pEntity, const std::string& sName)
{
	if (NULL == pEntity || sName.empty())
	{
		return false;
	}

	const std::vector<PTag>& rTags = pEntity->GetTags();
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL != rTags[i] && rTags[i]->getName() == sName)
		{
			return true;
		}
	}
	return false;
}

bool AttributeHasValue(PAttr pAttr, const std::string& sName)
{
	if (NULL == pAttr || sName.empty())
	{
		return false;
	}

	const std::vector<PTag>& rVals = pAttr->getVals();
	for (size_t i = 0; i < rVals.size(); ++i)
	{
		if (NULL != rVals[i] && rVals[i]->getName() == sName)
		{
			return true;
		}
	}
	return false;
}

void LogInterrogationFeedback(
	PFile pFile,
	const std::vector<DeepDanbooruTagSuggestion>& rAll,
	const std::vector<DeepDanbooruTagSuggestion>& rSelectedNew,
	const ITagsModel&                            rTagsModel)
{
	if (NULL == pFile)
	{
		return;
	}

	std::set<std::string> selectedNewTags;
	for (size_t i = 0; i < rSelectedNew.size(); ++i)
	{
		selectedNewTags.insert(rSelectedNew[i].sTag);
	}

	std::set<std::string> onFileBeforeApply;
	for (size_t i = 0; i < rAll.size(); ++i)
	{
		if (rTagsModel.FileHasTag(pFile, rAll[i].sTag))
		{
			onFileBeforeApply.insert(rAll[i].sTag);
		}
	}

	TagFeedbackStore& store = TagFeedbackStore::instance();
	const int nSession = store.BeginFeedbackSession();
	const std::string sFingerprint = DeepDanbooruConfig::instance().ModelFingerprint();
	const std::string sPath = pFile->GetFilePath();

	for (size_t i = 0; i < rAll.size(); ++i)
	{
		const DeepDanbooruTagSuggestion& item = rAll[i];
		const std::string sSource = item.sSource.empty() ? "danbooru" : item.sSource;
		const bool bAccepted = (onFileBeforeApply.find(item.sTag) != onFileBeforeApply.end())
			|| (selectedNewTags.find(item.sTag) != selectedNewTags.end());
		store.Log(sPath, item.sTag, item.fScore, sSource, bAccepted, nSession, sFingerprint);
	}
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

std::vector<std::string> TagsModel::TagNamesForAutocomplete() const
{
	std::vector<std::string> names;
	const std::vector<PTag>& rTags = AllTags();
	names.reserve(rTags.size());
	for (size_t i = 0; i < rTags.size(); ++i)
	{
		if (NULL != rTags.at(i))
		{
			names.push_back(rTags.at(i)->getName());
		}
	}
	return names;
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
			&& !CDeepDanbooruManager::instance().DoesTagExist(pTagRet))
		{
			CDeepDanbooruManager::instance().AddNewTag(pTagRet);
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
			if (NULL != rTags[i] && rTags[i]->getName() == sName)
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
			CDeepDanbooruManager::instance().MarkFileDirty(pFile);
			if (bLogManualClip)
			{
				LogManualClipTagIfCandidate(pFile, pTag);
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
		CDeepDanbooruManager::instance().MarkFileDirty(pFile);
		CDeepDanbooruManager::instance().RemoveNewTagIfUnused(pTag);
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

bool TagsModel::ApplyInterrogationResults(
	PFile pFile,
	const std::vector<DeepDanbooruTagSuggestion>& rAll,
	const std::vector<DeepDanbooruTagSuggestion>& rSelectedNew)
{
	bool bChanged = false;

	if (NULL == pFile)
	{
	}
	else
	{
		LogInterrogationFeedback(pFile, rAll, rSelectedNew, *this);

		for (size_t i = 0; i < rSelectedNew.size(); ++i)
		{
			if (AddTagByNameToFile(pFile, rSelectedNew[i].sTag, true))
			{
				bChanged = true;
			}
		}

		MaybePromoteClipTags(rSelectedNew);
	}

	return bChanged;
}
