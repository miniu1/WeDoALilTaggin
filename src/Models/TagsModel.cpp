#include "TagsModel.h"

#include "Ai/IAiTrainingEngine.h"
#include "Tag.h"
#include "TagManager.h"
#include "TemporalAnnotation.h"
#include "TagNamePrefixIndex.h"

namespace {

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

TagsModel::TagsModel(IAiTrainingEngine& rTraining)
	: m_rTraining(rTraining)
{
}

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
	TagManager::instance().ReconcileTags();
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
				m_rTraining.SuggestionVocabularyTags(),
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
		pTagRet = TagManager::instance().GetTagByName(sName);
		if (NULL == pTagRet)
		{
			pTagRet = TagManager::instance().CreateTagByName(sName);
		}
	}

	return pTagRet;
}

bool TagsModel::BindTagToCatalog(PTag pOldTag, PTag& rCatalogTag)
{
	bool bOk = false;
	rCatalogTag = NULL;

	if (NULL == pOldTag)
	{
		bOk = true;
	}
	else
	{
		rCatalogTag = ResolveOrCreateTag(pOldTag->getName());
		if (NULL == rCatalogTag)
		{
		}
		else
		{
			bOk = true;
			if (rCatalogTag != pOldTag)
			{
				DiscardIfNotCataloged(pOldTag);
			}
		}
	}

	return bOk;
}

void TagsModel::DiscardIfNotCataloged(PTag pTag)
{
	if (NULL != pTag
		&& TagManager::instance().GetTagByName(pTag->getName()) != pTag)
	{
		delete pTag;
	}
}

bool TagsModel::BindAttributeToCatalog(PAttr pAttr)
{
	bool bOk = false;

	if (NULL == pAttr)
	{
	}
	else
	{
		PTag pNewName = NULL;
		bOk = BindTagToCatalog(pAttr->getName(), pNewName);
		if (bOk && pNewName != pAttr->getName())
		{
			pAttr->setName(pNewName);
		}

		if (bOk)
		{
			const std::vector<PTag> vals = pAttr->getVals();
			for (size_t i = 0; i < vals.size(); ++i)
			{
				PTag const pOldVal = vals[i];
				PTag pNewVal = NULL;
				if (!BindTagToCatalog(pOldVal, pNewVal))
				{
					bOk = false;
					break;
				}
				else if (pNewVal != pOldVal)
				{
					pAttr->removeVal(pOldVal);
					pAttr->addVal(pNewVal);
				}
			}
		}
	}

	return bOk;
}

bool TagsModel::BindEntityToCatalog(PEntity pEntity)
{
	bool bOk = false;

	if (NULL == pEntity)
	{
	}
	else
	{
		bOk = true;
		const std::vector<PTag> tags = pEntity->GetTags();
		for (size_t i = 0; i < tags.size(); ++i)
		{
			PTag const pOldTag = tags[i];
			PTag pNewTag = NULL;
			if (!BindTagToCatalog(pOldTag, pNewTag))
			{
				bOk = false;
				break;
			}
			else if (pNewTag != pOldTag)
			{
				pEntity->RemoveTag(pOldTag);
				pEntity->AddTag(pNewTag);
			}
		}

		if (bOk)
		{
			const std::vector<PAttr>& rAttrs = pEntity->GetAttributes();
			for (size_t i = 0; i < rAttrs.size(); ++i)
			{
				if (!BindAttributeToCatalog(rAttrs[i]))
				{
					bOk = false;
					break;
				}
			}
		}

		if (bOk)
		{
			const std::vector<Entity*>& rSubs = pEntity->GetSubEntities();
			for (size_t i = 0; i < rSubs.size(); ++i)
			{
				if (!BindEntityToCatalog(rSubs[i]))
				{
					bOk = false;
					break;
				}
			}
		}
	}

	return bOk;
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

bool TagsModel::AddTagToFile(PFile pFile, PTag pTag)
{
	bool bOk = false;

	if (NULL == pFile || NULL == pTag)
	{
	}
	else
	{
		PTag const pResolved = ResolveOrCreateTag(pTag->getName());
		if (NULL != pResolved)
		{
			bOk = TagManager::instance().AddTagToFile(pFile, pResolved, true);
		}
	}

	return bOk;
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
			/* Interrogation apply already logs accept feedback; skip the
			   manual CLIP path so we do not double-write (TAG-49). */
			bOk = TagManager::instance().AddTagToFile(
				pFile,
				pTag,
				!bFromInterrogation);
		}
	}

	return bOk;
}

bool TagsModel::RemoveTagFromFile(PFile pFile, PTag pTag)
{
	return TagManager::instance().RemoveTagFromFile(pFile, pTag);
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
	bool bOk = false;

	if (!BindAttributeToCatalog(pAttr))
	{
	}
	else
	{
		bOk = TagManager::instance().AddAttributeToFile(pFile, pAttr);
	}

	return bOk;
}

bool TagsModel::RemoveAttributeFromFile(PFile pFile, PAttr pAttr)
{
	return TagManager::instance().RemoveAttributeFromFile(pFile, pAttr);
}

bool TagsModel::AddEntityToFile(PFile pFile, PEntity pEntity)
{
	bool bOk = false;

	if (!BindEntityToCatalog(pEntity))
	{
	}
	else
	{
		bOk = TagManager::instance().AddEntityToFile(pFile, pEntity);
	}

	return bOk;
}

bool TagsModel::RemoveEntityFromFile(PFile pFile, PEntity pEntity)
{
	return TagManager::instance().RemoveEntityFromFile(pFile, pEntity);
}

bool TagsModel::PersistEntity(PEntity pEntity)
{
	bool bOk = false;

	if (!BindEntityToCatalog(pEntity))
	{
	}
	else
	{
		bOk = TagManager::instance().PersistEntity(pEntity);
	}

	return bOk;
}

bool TagsModel::AddSubEntity(PEntity pParent, PEntity pSubEntity)
{
	bool bOk = false;

	if (!BindEntityToCatalog(pSubEntity))
	{
	}
	else
	{
		bOk = TagManager::instance().AddSubEntity(pParent, pSubEntity);
	}

	return bOk;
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
			bOk = TagManager::instance().PersistEntityTags(pEntity);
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
			bOk = TagManager::instance().PersistAttribute(pAttr);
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
	else if (!BindAttributeToCatalog(pAttr))
	{
	}
	else
	{
		pEntity->AddAttribute(pAttr);
		bOk = TagManager::instance().PersistEntityAttributes(pEntity);
		if (!bOk)
		{
			pEntity->RemoveAttribute(pAttr);
		}
	}

	return bOk;
}

bool TagsModel::ListTagSpans(PFile pFile, std::vector<CFileTagSpan>& rOut)
{
	return TagManager::instance().ListTagSpans(pFile, rOut);
}

bool TagsModel::AddTagSpan(
	PFile    pFile,
	PTag     pTag,
	int64_t  nStartMs,
	int64_t  nEndMs,
	int64_t* pnOutId)
{
	bool bOk = false;

	if (NULL == pFile)
	{
	}
	else if (NULL == pTag)
	{
	}
	else if (!TemporalAnnotation::IsValidRange(nStartMs, nEndMs))
	{
	}
	else if (!FileHasTag(pFile, pTag->getName()) && !AddTagToFile(pFile, pTag))
	{
	}
	else
	{
		bOk = TagManager::instance().InsertTagSpan(
			pFile, pTag, nStartMs, nEndMs, pnOutId);
	}

	return bOk;
}

bool TagsModel::UpdateTagSpan(int64_t nSpanId, int64_t nStartMs, int64_t nEndMs)
{
	return TagManager::instance().UpdateTagSpan(nSpanId, nStartMs, nEndMs);
}

bool TagsModel::RemoveTagSpan(int64_t nSpanId)
{
	return TagManager::instance().DeleteTagSpan(nSpanId);
}

bool TagsModel::ListEntitySpans(PFile pFile, std::vector<CFileEntitySpan>& rOut)
{
	return TagManager::instance().ListEntitySpans(pFile, rOut);
}

bool TagsModel::AddEntitySpan(
	PFile    pFile,
	PEntity  pEntity,
	int64_t  nStartMs,
	int64_t  nEndMs,
	int64_t* pnOutId)
{
	bool bOk = false;

	if (NULL == pFile)
	{
	}
	else if (NULL == pEntity)
	{
	}
	else if (!TemporalAnnotation::IsValidRange(nStartMs, nEndMs))
	{
	}
	else
	{
		bool bPresent = false;
		const std::vector<PEntity>& rEntities = pFile->getEntities();
		for (size_t i = 0; i < rEntities.size(); ++i)
		{
			if (rEntities[i] == pEntity)
			{
				bPresent = true;
				break;
			}
		}
		if (!bPresent && !AddEntityToFile(pFile, pEntity))
		{
		}
		else
		{
			bOk = TagManager::instance().InsertEntitySpan(
				pFile, pEntity, nStartMs, nEndMs, pnOutId);
		}
	}

	return bOk;
}

bool TagsModel::UpdateEntitySpan(int64_t nSpanId, int64_t nStartMs, int64_t nEndMs)
{
	return TagManager::instance().UpdateEntitySpan(nSpanId, nStartMs, nEndMs);
}

bool TagsModel::RemoveEntitySpan(int64_t nSpanId)
{
	return TagManager::instance().DeleteEntitySpan(nSpanId);
}
