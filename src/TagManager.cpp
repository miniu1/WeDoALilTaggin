#include "TagManager.h"

#include "Ai/AiThreadSafety.h"

#include "Ai/CAiManager.h"
#include "HistoryManager.h"
#include "Ai/IAiFeedbackStore.h"
#include "Top.h"

#include <wx/log.h>

#include "ITagStore.h"
#include "SqliteTagStore.h"
#include "Tag.h"

#include <algorithm>
#include <string>
#include <vector>

namespace {

template<typename T>
void deleteVector(T& v)
{
	for (auto* p : v)
	{
		delete p;
	}
	v.clear();
}

} // namespace

TagManager& TagManager::instance()
{
	static CSqliteTagStore sStore;
	static TagManager s(&sStore);
	return s;
}

TagManager::TagManager(ITagStore* pStore)
	: m_pTagStore(pStore)
{
}

const char* TagManager::DatabasePath() const
{
	const char* pszPath = "";
	if (NULL != m_pTagStore)
	{
		pszPath = m_pTagStore->DatabasePath();
	}
	return pszPath;
}

void TagManager::SetDatabasePath(const char* pszPath)
{
	if (NULL != m_pTagStore)
	{
		m_pTagStore->SetDatabasePath(pszPath);
	}
}

TagManager::~TagManager()
{
	AiThreadSafety::Lock guard;
	releaseAll();
}

void TagManager::clear()
{
	AiThreadSafety::Lock guard;
	releaseAll();
}

void TagManager::releaseAll()
{
	deleteVector(m_tags);
	deleteVector(m_attributes);
	deleteVector(m_entities);
	deleteVector(m_files);
	m_tagById.clear();
	m_attributeById.clear();
	m_entityById.clear();
	m_fileById.clear();
	InvalidateTagNameIndex();
}

bool TagManager::addTag(PTag pTag)
{
	AiThreadSafety::Lock guard;
	if (pTag == NULL)
	{
		return false;
	}

	const ENTITY_ID_T id = pTag->GetId();
	std::unordered_map<ENTITY_ID_T, PTag>::iterator it = m_tagById.find(id);
	if (it != m_tagById.end())
	{
		if (it->second == pTag)
		{
			return false;
		}
		if (id == INVALID_ID)
		{
			if (it->second->GetId() != INVALID_ID)
			{
				ReindexTag(it->second);
				it = m_tagById.find(id);
			}
			else
			{
				/* Two pending tags share INVALID_ID; keep both in the catalog vector
				   but only one map slot until SaveTagToDatabase assigns real ids. */
				if (std::find(m_tags.begin(), m_tags.end(), pTag) == m_tags.end())
				{
					m_tags.push_back(pTag);
					InvalidateTagNameIndex();
				}
				return true;
			}
		}
		if (it != m_tagById.end() && it->second != pTag)
		{
			return false;
		}
	}

	if (std::find(m_tags.begin(), m_tags.end(), pTag) == m_tags.end())
	{
		m_tags.push_back(pTag);
		InvalidateTagNameIndex();
	}
	m_tagById.insert({ id, pTag });

	return true;
}

bool TagManager::addAttribute(PAttr pAttribute)
{
	AiThreadSafety::Lock guard;
	if (pAttribute == NULL)
	{
		return false;
	}
	const ENTITY_ID_T id = pAttribute->GetId();
	if (m_attributeById.find(id) != m_attributeById.end())
	{
		return false;
	}
	m_attributes.push_back(pAttribute);
	m_attributeById.insert({ id, pAttribute });
	return true;
}

bool TagManager::addEntity(PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	if (pEntity == NULL)
	{
		return false;
	}
	const ENTITY_ID_T id = pEntity->GetId();
	if (m_entityById.find(id) != m_entityById.end())
	{
		return false;
	}
	m_entities.push_back(pEntity);
	m_entityById.insert({ id, pEntity });
	return true;
}

bool TagManager::addFile(PFile pFile)
{
	AiThreadSafety::Lock guard;
	if (pFile == NULL)
	{
		return false;
	}
	const ENTITY_ID_T id = pFile->GetId();
	if (m_fileById.find(id) != m_fileById.end())
	{
		return false;
	}
	m_files.push_back(pFile);
	m_fileById.insert({ id, pFile });
	return true;
}

void TagManager::ReindexFile(PFile pFile)
{
	if (NULL == pFile)
	{
		return;
	}
	/* Drop every map slot that still points at this file (including the
	   INVALID_ID slot left by the addFile-before-SaveFileToDatabase path). */
	for (auto it = m_fileById.begin(); it != m_fileById.end(); )
	{
		if (it->second == pFile)
		{
			it = m_fileById.erase(it);
		}
		else
		{
			++it;
		}
	}
	m_fileById.insert({ pFile->GetId(), pFile });
}

void TagManager::ReindexTag(PTag pTag)
{
	if (NULL == pTag)
	{
		return;
	}

	// Find and remove the tag from the map
	for (auto it = m_tagById.begin(); it != m_tagById.end(); )
	{
		if (it->second == pTag)
		{
			it = m_tagById.erase(it);
		}
		else
		{
			++it;
		}
	}

	// Add the tag to the vector if it's not already there
	if (std::find(m_tags.begin(), m_tags.end(), pTag) == m_tags.end())
	{
		m_tags.push_back(pTag);
		InvalidateTagNameIndex();
	}

	// Add the tag to the map if it has a valid id
	const ENTITY_ID_T id = pTag->GetId();
	if (id > INVALID_ID)
	{
		m_tagById.insert({ id, pTag });
	}
}

void TagManager::ReindexAttribute(PAttr pAttr)
{
	if (NULL == pAttr)
	{
		return;
	}

	for (auto it = m_attributeById.begin(); it != m_attributeById.end(); )
	{
		if (it->second == pAttr)
		{
			it = m_attributeById.erase(it);
		}
		else
		{
			++it;
		}
	}

	if (std::find(m_attributes.begin(), m_attributes.end(), pAttr) == m_attributes.end())
	{
		m_attributes.push_back(pAttr);
	}

	const ENTITY_ID_T id = pAttr->GetId();
	if (id > INVALID_ID)
	{
		m_attributeById.insert({ id, pAttr });
	}
}

void TagManager::ReindexEntity(PEntity pEntity)
{
	if (NULL == pEntity)
	{
		return;
	}

	// Clear every map slot that still points at this entity
	for (auto it = m_entityById.begin(); it != m_entityById.end(); )
	{
		if (it->second == pEntity)
		{
			it = m_entityById.erase(it);
		}
		else
		{
			++it;
		}
	}

	if (std::find(m_entities.begin(), m_entities.end(), pEntity) == m_entities.end())
	{
		m_entities.push_back(pEntity);
	}

	const ENTITY_ID_T id = pEntity->GetId();
	if (id > INVALID_ID)
	{
		m_entityById.insert({ id, pEntity });
	}
}

bool TagManager::removeFile(PFile pFile)
{
	AiThreadSafety::Lock guard;
	if (pFile == NULL)
	{
		return false;
	}
	const auto it = std::find(m_files.begin(), m_files.end(), pFile);
	if (it == m_files.end())
	{
		return false;
	}
	m_files.erase(it);
	/* Erase every index entry for this pointer, not only GetId(). UI-added
	   files may still be keyed under INVALID_ID if removeFile runs before
	   ReindexFile ran (or if only the real id was ever erased). Leaving a
	   stale INVALID_ID slot breaks a later undo restore: addFile() fails
	   while SaveFileToDatabase still succeeds, so the file lands in the DB
	   but not in m_files and RefreshThumbnailsFromCatalog() skips it. */
	for (auto mapIt = m_fileById.begin(); mapIt != m_fileById.end(); )
	{
		if (mapIt->second == pFile)
		{
			mapIt = m_fileById.erase(mapIt);
		}
		else
		{
			++mapIt;
		}
	}
	delete pFile;
	return true;
}

Tag* TagManager::getTagById(ENTITY_ID_T id) const
{
	AiThreadSafety::Lock guard;
	const auto it = m_tagById.find(id);
	return it != m_tagById.end() ? it->second : NULL;
}

PTag TagManager::GetTagByName(const std::string& sName) const
{
	AiThreadSafety::Lock guard;
	PTag pFound = NULL;

	if (sName.empty())
	{
	}
	else
	{
		EnsureTagNameIndex();
		const std::vector<PTag>::const_iterator it = std::lower_bound(
			m_tagsSortedByName.begin(),
			m_tagsSortedByName.end(),
			sName,
			[](PTag pTag, const std::string& sQuery) {
				return TagNamePrefixIndex::AsciiLessCI(pTag->getName(), sQuery);
			});
		if (it != m_tagsSortedByName.end()
			&& TagNamePrefixIndex::AsciiEqualCI((*it)->getName(), sName))
		{
			pFound = *it;
		}
	}

	return pFound;
}

PTag TagManager::CreateTagByName(const std::string& sName)
{
	AiThreadSafety::Lock guard;
	PTag pTagRet = NULL;

	if (sName.empty())
	{
	}
	else
	{
		pTagRet = GetTagByName(sName);
		if (NULL != pTagRet)
		{
		}
		else
		{
			PTag pNewTag = new Tag(sName);
			if (!addTag(pNewTag))
			{
				delete pNewTag;
				pTagRet = GetTagByName(sName);
			}
			else
			{
				PersistTag(pNewTag);
				pTagRet = pNewTag;
				if (static_cast<int>(pNewTag->GetId()) > INVALID_ID)
				{
					CAiManager::instance().AddNewTag(pNewTag);
				}
			}
		}
	}

	return pTagRet;
}

Attr* TagManager::getAttributeById(ENTITY_ID_T id) const
{
	AiThreadSafety::Lock guard;
	const auto it = m_attributeById.find(id);
	return it != m_attributeById.end() ? it->second : NULL;
}

Entity* TagManager::getEntityById(ENTITY_ID_T id) const
{
	AiThreadSafety::Lock guard;
	const auto it = m_entityById.find(id);
	return it != m_entityById.end() ? it->second : NULL;
}

File* TagManager::getFileById(ENTITY_ID_T id) const
{
	AiThreadSafety::Lock guard;
	const auto it = m_fileById.find(id);
	return it != m_fileById.end() ? it->second : NULL;
}

const std::vector<PTag>& TagManager::tags() const
{
	AiThreadSafety::Lock guard;
	return m_tags;
}

size_t TagManager::TagCount() const
{
	AiThreadSafety::Lock guard;
	return m_tags.size();
}

void TagManager::InvalidateTagNameIndex() const
{
	m_bTagNameIndexDirty = true;
}

void TagManager::EnsureTagNameIndex() const
{
	if (!m_bTagNameIndexDirty)
	{
	}
	else
	{
		m_tagsSortedByName.clear();
		m_tagsSortedByName.reserve(m_tags.size());
		for (size_t i = 0; i < m_tags.size(); ++i)
		{
			if (NULL != m_tags[i])
			{
				m_tagsSortedByName.push_back(m_tags[i]);
			}
		}
		std::sort(
			m_tagsSortedByName.begin(),
			m_tagsSortedByName.end(),
			[](PTag pLeft, PTag pRight) {
				return TagNamePrefixIndex::AsciiLessCI(
					pLeft->getName(),
					pRight->getName());
			});
		m_tagsSortedByName.erase(
			std::unique(
				m_tagsSortedByName.begin(),
				m_tagsSortedByName.end(),
				[](PTag pLeft, PTag pRight) {
					return TagNamePrefixIndex::AsciiEqualCI(
						pLeft->getName(),
						pRight->getName());
				}),
			m_tagsSortedByName.end());
		m_bTagNameIndexDirty = false;
	}
}

std::vector<std::string> TagManager::TagNamesMatchingPrefix(
	const std::string& sPrefix,
	size_t             unMaxResults) const
{
	AiThreadSafety::Lock guard;
	std::vector<std::string> catalogMatches;

	if (0 == unMaxResults)
	{
	}
	else
	{
		EnsureTagNameIndex();

		if (m_tagsSortedByName.empty())
		{
		}
		else if (sPrefix.empty())
		{
			const size_t unCount =
				(m_tagsSortedByName.size() < unMaxResults)
					? m_tagsSortedByName.size()
					: unMaxResults;
			catalogMatches.reserve(unCount);
			for (size_t i = 0; i < unCount; ++i)
			{
				catalogMatches.push_back(m_tagsSortedByName[i]->getName());
			}
		}
		else
		{
			const std::vector<PTag>::const_iterator itBegin = std::lower_bound(
				m_tagsSortedByName.begin(),
				m_tagsSortedByName.end(),
				sPrefix,
				[](PTag pTag, const std::string& sPref) {
					return TagNamePrefixIndex::AsciiLessCI(pTag->getName(), sPref);
				});

			for (std::vector<PTag>::const_iterator it = itBegin;
				 it != m_tagsSortedByName.end()
					 && catalogMatches.size() < unMaxResults;
				 ++it)
			{
				const std::string& sName = (*it)->getName();
				if (!TagNamePrefixIndex::StartsWithCI(sName, sPrefix))
				{
					break;
				}
				catalogMatches.push_back(sName);
			}
		}
	}

	return catalogMatches;
}

const std::vector<PAttr>& TagManager::attributes() const
{
	AiThreadSafety::Lock guard;
	return m_attributes;
}

const std::vector<PEntity>& TagManager::entities() const
{
	AiThreadSafety::Lock guard;
	return m_entities;
}

const std::vector<PFile>& TagManager::files() const
{
	AiThreadSafety::Lock guard;
	return m_files;
}

/* ========================================================================= */
/* Database persistence                                                      */
/* ========================================================================= */


/* ========================================================================= */
/* Database persistence - delegates to ITagStore                             */
/* ========================================================================= */

void TagManager::LoadAll()
{
	LoadAllFromDatabase();
}

void TagManager::ReconcileTags()
{
	ReconcileTagsFromDatabase();
}

bool TagManager::DeleteAll()
{
	return DeleteAllFromDatabase();
}

void TagManager::PersistTag(PTag pTag)
{
	SaveTagToDatabase(pTag);
}

bool TagManager::PersistAttribute(PAttr pAttribute)
{
	return SaveAttributeToDatabase(pAttribute);
}

bool TagManager::PersistEntity(PEntity pEntity)
{
	return SaveEntityToDatabase(pEntity);
}

bool TagManager::PersistFile(PFile pFile)
{
	return SaveFileToDatabase(pFile);
}

bool TagManager::PersistFileTags(PFile pFile)
{
	return SaveFileTagsToDatabase(pFile);
}

bool TagManager::PersistFileAttributes(PFile pFile)
{
	return SaveFileAttributesToDatabase(pFile);
}

bool TagManager::PersistFileEntities(PFile pFile)
{
	return SaveFileEntitiesToDatabase(pFile);
}

bool TagManager::PersistEntityTags(PEntity pEntity)
{
	return SaveEntityTagsToDatabase(pEntity);
}

bool TagManager::PersistEntityAttributes(PEntity pEntity)
{
	return SaveEntityAttributesToDatabase(pEntity);
}

bool TagManager::UnlinkTagFromFile(PFile pFile, PTag pTag)
{
	return RemoveFileTagFromDatabase(pFile, pTag);
}

bool TagManager::UnlinkAttributeFromFile(PFile pFile, PAttr pAttr)
{
	return RemoveFileAttributeFromDatabase(pFile, pAttr);
}

bool TagManager::UnlinkEntityFromFile(PFile pFile, PEntity pEntity)
{
	return RemoveFileEntityFromDatabase(pFile, pEntity);
}

bool TagManager::ForgetFile(PFile pFile)
{
	AiThreadSafety::Lock guard;
	bool bOk = false;
	if (NULL == pFile)
	{
	}
	else if (!DeleteFileFromDatabase(pFile))
	{
	}
	else if (!removeFile(pFile))
	{
	}
	else
	{
		bOk = true;
	}
	return bOk;
}

void TagManager::PersistNestedAttributes(const std::vector<PAttr>& rAttrs)
{
	for (size_t i = 0; i < rAttrs.size(); ++i)
	{
		PAttr pAttr = rAttrs[i];
		if (NULL != pAttr)
		{
			SaveAttributeToDatabase(pAttr);
		}
	}
}

void TagManager::ReindexAttributeAndTags(PAttr pAttr)
{
	if (NULL == pAttr)
	{
	}
	else
	{
		PTag pName = pAttr->getName();
		if (NULL != pName && pName->GetId() > INVALID_ID)
		{
			ReindexTag(pName);
		}
		const std::vector<PTag>& rVals = pAttr->getVals();
		for (size_t i = 0; i < rVals.size(); ++i)
		{
			PTag pVal = rVals[i];
			if (NULL != pVal && pVal->GetId() > INVALID_ID)
			{
				ReindexTag(pVal);
			}
		}
		if (pAttr->GetId() > INVALID_ID)
		{
			ReindexAttribute(pAttr);
		}
	}
}

void TagManager::LoadAllFromDatabase()
{
	AiThreadSafety::Lock guard;
	if (NULL == m_pTagStore)
	{
		wxLogError("LoadAllFromDatabase: tag store is NULL");
	}
	else
	{
		CTagStoreData storeData;
		m_pTagStore->LoadAll(storeData);

		const std::vector<PTag>& rTags = storeData.Tags();
		for (size_t i = 0; i < rTags.size(); ++i)
		{
			PTag pTag = rTags[i];
			if (NULL == pTag)
			{
			}
			else if (!addTag(pTag))
			{
				ReindexTag(pTag);
			}
		}

		const std::vector<PAttr>& rAttributes = storeData.Attributes();
		for (size_t i = 0; i < rAttributes.size(); ++i)
		{
			PAttr pAttr = rAttributes[i];
			if (NULL == pAttr)
			{
			}
			else if (!addAttribute(pAttr))
			{
				ReindexAttribute(pAttr);
			}
		}

		const std::vector<PEntity>& rEntities = storeData.Entities();
		for (size_t i = 0; i < rEntities.size(); ++i)
		{
			PEntity pEntity = rEntities[i];
			if (NULL == pEntity)
			{
			}
			else if (!addEntity(pEntity))
			{
				ReindexEntity(pEntity);
			}
		}

		const std::vector<PFile>& rFiles = storeData.Files();
		for (size_t i = 0; i < rFiles.size(); ++i)
		{
			PFile pFile = rFiles[i];
			if (NULL == pFile)
			{
			}
			else if (!addFile(pFile))
			{
				ReindexFile(pFile);
			}
		}

		storeData.ReleaseOwnership();
	}
}

void TagManager::LoadAllTagsFromDatabase()
{
	AiThreadSafety::Lock guard;
	if (NULL != m_pTagStore)
	{
		const size_t nFirstNew = m_tags.size();
		m_pTagStore->LoadAllTags(m_tags);
		for (size_t i = nFirstNew; i < m_tags.size(); ++i)
		{
			PTag pTag = m_tags[i];
			if (NULL != pTag)
			{
				ReindexTag(pTag);
			}
		}
		if (nFirstNew < m_tags.size())
		{
			InvalidateTagNameIndex();
		}
	}
}

void TagManager::LoadAllAttributesFromDatabase()
{
	AiThreadSafety::Lock guard;
	if (NULL != m_pTagStore)
	{
		const size_t nFirstNew = m_attributes.size();
		m_pTagStore->LoadAllAttributes(m_attributes, m_tags);
		for (size_t i = nFirstNew; i < m_attributes.size(); ++i)
		{
			PAttr pAttr = m_attributes[i];
			if (NULL != pAttr)
			{
				ReindexAttribute(pAttr);
			}
		}
	}
}

void TagManager::LoadAllEntitiesFromDatabase()
{
	AiThreadSafety::Lock guard;
	if (NULL != m_pTagStore)
	{
		const size_t nFirstNew = m_entities.size();
		m_pTagStore->LoadAllEntities(m_entities, m_tags, m_attributes);
		for (size_t i = nFirstNew; i < m_entities.size(); ++i)
		{
			PEntity pEntity = m_entities[i];
			if (NULL != pEntity)
			{
				ReindexEntity(pEntity);
			}
		}
	}
}

void TagManager::SaveTagToDatabase(PTag pTag)
{
	AiThreadSafety::Lock guard;
	if (NULL == m_pTagStore)
	{
		wxLogError("SaveTagToDatabase: tag store is NULL");
	}
	else
	{
		m_pTagStore->SaveTag(pTag);
		if (NULL != pTag && pTag->GetId() > INVALID_ID)
		{
			ReindexTag(pTag);
		}
	}
}

bool TagManager::SaveAttributeToDatabase(PAttr pAttr)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;

	if (NULL == m_pTagStore)
	{
		wxLogError("SaveAttributeToDatabase: tag store is NULL");
	}
	else
	{
		bRet = m_pTagStore->SaveAttribute(pAttr);
		if (NULL != pAttr)
		{
			PTag pName = pAttr->getName();
			if (NULL != pName && pName->GetId() > INVALID_ID)
			{
				ReindexTag(pName);
			}
			const std::vector<PTag>& rVals = pAttr->getVals();
			for (size_t i = 0; i < rVals.size(); ++i)
			{
				PTag pVal = rVals[i];
				if (NULL != pVal && pVal->GetId() > INVALID_ID)
				{
					ReindexTag(pVal);
				}
			}
		}
		if (bRet)
		{
			const ENTITY_ID_T nId = pAttr->GetId();
			PAttr pExisting = (nId > INVALID_ID) ? getAttributeById(nId) : NULL;
			if (NULL == pExisting)
			{
				if (!addAttribute(pAttr))
				{
					/* Attribute is already in m_attributes (added before persist)
					   but still keyed under INVALID_ID, so getAttributeById()
					   missed it. ReindexAttribute() re-keys the map to the real
					   id without pushing a second vector slot. */
					ReindexAttribute(pAttr);
				}
			}
			else if (pExisting != pAttr)
			{
				/* Same DB row (name tag + value set already existed); catalog
				   already holds a pointer for this id. Keep success so file/entity
				   links still proceed with this object (valid id). */
				wxLogDebug(
					"SaveAttributeToDatabase: attribute id %d already in catalog; skip duplicate register.",
					static_cast<int>(nId));
			}
			else
			{
				ReindexAttribute(pAttr);
			}
		}
	}

	return bRet;
}

bool TagManager::DoesAttributeExistInDatabase(PAttr pAttr)
{
	AiThreadSafety::Lock guard;
	bool bExists = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("DoesAttributeExistInDatabase: tag store is NULL");
	}
	else
	{
		bExists = m_pTagStore->DoesAttributeExist(pAttr);
	}
	return bExists;
}

bool TagManager::SaveEntityToDatabase(PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;

	if (NULL == pEntity)
	{
		wxLogError("Incoming entity is NULL!");
	}
	else if (NULL == m_pTagStore)
	{
		wxLogError("SaveEntityToDatabase: tag store is NULL");
	}
	else
	{
		bool bRowOk = m_pTagStore->DoesEntityExist(pEntity);
		if (!bRowOk)
		{
			bRowOk = m_pTagStore->SaveEntity(pEntity);
		}

		if (bRowOk)
		{
			const ENTITY_ID_T nId = pEntity->GetId();
			PEntity pExisting = (nId > INVALID_ID) ? getEntityById(nId) : NULL;
			if (NULL == pExisting)
			{
				if (!addEntity(pEntity))
				{
					ReindexEntity(pEntity);
				}
			}
			else if (pExisting != pEntity)
			{
				wxLogError("SaveEntityToDatabase: entity id collision for id %d", static_cast<int>(nId));
				bRowOk = false;
			}
			else
			{
				ReindexEntity(pEntity);
			}
		}

		if (bRowOk)
		{
			bRet = true;
			if (!SaveEntityTagsToDatabase(pEntity))
			{
				bRet = false;
			}
			if (!SaveEntityAttributesToDatabase(pEntity))
			{
				bRet = false;
			}

			const std::vector<Entity*>& rSubs = pEntity->GetSubEntities();
			for (size_t i = 0; i < rSubs.size(); ++i)
			{
				PEntity pSub = rSubs[i];
				if (NULL == pSub)
				{
					continue;
				}
				if (!SaveEntityToDatabase(pSub))
				{
					bRet = false;
					continue;
				}
				if (!SaveEntitySubEntityToDatabase(pEntity, pSub))
				{
					bRet = false;
				}
			}
		}
	}

	return bRet;
}

bool TagManager::DoesEntityExistInDatabase(PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	bool bEntityExists = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("DoesEntityExistInDatabase: tag store is NULL");
	}
	else
	{
		bEntityExists = m_pTagStore->DoesEntityExist(pEntity);
	}
	return bEntityExists;
}

bool TagManager::SaveEntityTagsToDatabase(PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("SaveEntityTagsToDatabase: tag store is NULL");
	}
	else
	{
		bRet = m_pTagStore->SaveEntityTags(pEntity);
		if (NULL != pEntity)
		{
			const std::vector<PTag>& rTags = pEntity->GetTags();
			for (size_t i = 0; i < rTags.size(); ++i)
			{
				PTag pTag = rTags[i];
				if (NULL != pTag && pTag->GetId() > INVALID_ID)
				{
					ReindexTag(pTag);
				}
			}
		}
	}
	return bRet;
}

bool TagManager::SaveEntityAttributesToDatabase(PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("SaveEntityAttributesToDatabase: tag store is NULL");
	}
	else
	{
		if (NULL != pEntity)
		{
			PersistNestedAttributes(pEntity->GetAttributes());
		}
		bRet = m_pTagStore->SaveEntityAttributes(pEntity);
		if (NULL != pEntity)
		{
			const std::vector<PAttr>& rAttrs = pEntity->GetAttributes();
			for (size_t i = 0; i < rAttrs.size(); ++i)
			{
				ReindexAttributeAndTags(rAttrs[i]);
			}
		}
	}
	return bRet;
}

bool TagManager::SaveEntitySubEntityToDatabase(PEntity pParent, PEntity pSubEntity)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("SaveEntitySubEntityToDatabase: tag store is NULL");
	}
	else
	{
		bRet = m_pTagStore->SaveEntitySubEntity(pParent, pSubEntity);
	}
	return bRet;
}

bool TagManager::SaveFileEntitiesToDatabase(PFile pFile)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("SaveFileEntitiesToDatabase: tag store is NULL");
	}
	else
	{
		bRet = m_pTagStore->SaveFileEntities(pFile);
	}
	return bRet;
}

bool TagManager::SaveFileAttributesToDatabase(PFile pFile)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("SaveFileAttributesToDatabase: tag store is NULL");
	}
	else
	{
		if (NULL != pFile)
		{
			PersistNestedAttributes(pFile->getAttributes());
		}
		bRet = m_pTagStore->SaveFileAttributes(pFile);
		if (NULL != pFile)
		{
			const std::vector<PAttr>& rAttrs = pFile->getAttributes();
			for (size_t i = 0; i < rAttrs.size(); ++i)
			{
				ReindexAttributeAndTags(rAttrs[i]);
			}
		}
	}
	return bRet;
}

bool TagManager::SaveFileTagsToDatabase(PFile pFile)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("SaveFileTagsToDatabase: tag store is NULL");
	}
	else
	{
		bRet = m_pTagStore->SaveFileTags(pFile);
		if (NULL != pFile)
		{
			const std::vector<PTag>& rTags = pFile->getTags();
			for (size_t i = 0; i < rTags.size(); ++i)
			{
				PTag pTag = rTags[i];
				if (NULL != pTag && pTag->GetId() > INVALID_ID)
				{
					ReindexTag(pTag);
				}
			}
		}
	}
	return bRet;
}

bool TagManager::SaveFileToDatabase(PFile pFile)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("SaveFileToDatabase: tag store is NULL");
	}
	else
	{
		bRet = m_pTagStore->SaveFile(pFile);
		if (NULL != pFile && pFile->GetId() > INVALID_ID)
		{
			ReindexFile(pFile);
		}
	}
	return bRet;
}

bool TagManager::DeleteFileFromDatabase(PFile pFile)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("DeleteFileFromDatabase: tag store is NULL");
	}
	else
	{
		bRet = m_pTagStore->DeleteFile(pFile);
	}
	return bRet;
}

bool TagManager::RemoveFileTagFromDatabase(PFile pFile, PTag pTag)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("RemoveFileTagFromDatabase: tag store is NULL");
	}
	else
	{
		bRet = m_pTagStore->RemoveFileTag(pFile, pTag);
	}
	return bRet;
}

bool TagManager::RemoveFileAttributeFromDatabase(PFile pFile, PAttr pAttr)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("RemoveFileAttributeFromDatabase: tag store is NULL");
	}
	else
	{
		bRet = m_pTagStore->RemoveFileAttribute(pFile, pAttr);
	}
	return bRet;
}

bool TagManager::RemoveFileEntityFromDatabase(PFile pFile, PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	bool bRet = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("RemoveFileEntityFromDatabase: tag store is NULL");
	}
	else
	{
		bRet = m_pTagStore->RemoveFileEntity(pFile, pEntity);
	}
	return bRet;
}


/* ------------------------------------------------------------------------- */
/* User-intent mutations (persist + HistoryManager).                        */
/* ------------------------------------------------------------------------- */

bool TagManager::AddTagToFile(PFile pFile, PTag pTag, bool bNotifyManualClip)
{
	AiThreadSafety::Lock guard;
	bool bOk = false;

	if (NULL == pFile || NULL == pTag)
	{
	}
	else
	{
		/* Persist + catalog (ReindexTag) before the file_tags link; SaveFileTags
		   assumes tags already have valid ids. */
		SaveTagToDatabase(pTag);
		if (static_cast<int>(pTag->GetId()) <= INVALID_ID)
		{
			wxLogError("AddTagToFile: tag could not be persisted.");
		}
		else
		{
			pFile->addTag(pTag);
			if (!SaveFileTagsToDatabase(pFile))
			{
			}
			else
			{
				HistoryManager::instance().RecordTagAddedToFile(pFile, pTag);
				CAiManager::instance().MarkFileDirty(pFile);
				if (bNotifyManualClip)
				{
					CAiManager::instance().OnManualTagAddedToFile(pFile, pTag);
				}
				bOk = true;
			}
		}
	}

	return bOk;
}

bool TagManager::RemoveTagFromFile(PFile pFile, PTag pTag)
{
	AiThreadSafety::Lock guard;
	bool bOk = false;

	if (NULL == pFile || NULL == pTag)
	{
	}
	else
	{
		pFile->removeTag(pTag);
		if (!RemoveFileTagFromDatabase(pFile, pTag))
		{
		}
		else
		{
			HistoryManager::instance().RecordTagRemovedFromFile(pFile, pTag);
			CAiManager::instance().MarkFileDirty(pFile);
			CAiManager::instance().RemoveNewTagIfUnused(pTag);
			bOk = true;
		}
	}

	return bOk;
}

bool TagManager::AddAttributeToFile(PFile pFile, PAttr pAttr)
{
	AiThreadSafety::Lock guard;
	bool bOk = false;

	if (NULL == pFile || NULL == pAttr)
	{
	}
	else if (!SaveAttributeToDatabase(pAttr))
	{
		/* SaveAttributeToDatabase persists tags/attr row and registers the
		   attribute in the in-memory catalog (addAttribute / ReindexAttribute). */
	}
	else
	{
		pFile->addAttribute(pAttr);
		if (!SaveFileAttributesToDatabase(pFile))
		{
		}
		else
		{
			HistoryManager::instance().RecordAttributeAddedToFile(pFile, pAttr);
			bOk = true;
		}
	}

	return bOk;
}

bool TagManager::RemoveAttributeFromFile(PFile pFile, PAttr pAttr)
{
	AiThreadSafety::Lock guard;
	if (NULL == pFile || NULL == pAttr)
	{
		return false;
	}
	pFile->removeAttribute(pAttr);
	if (!RemoveFileAttributeFromDatabase(pFile, pAttr))
	{
		return false;
	}
	HistoryManager::instance().RecordAttributeRemovedFromFile(pFile, pAttr);
	return true;
}

bool TagManager::AddEntityToFile(PFile pFile, PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	bool bOk = false;

	if (NULL == pFile || NULL == pEntity)
	{
	}
	else if (!SaveEntityToDatabase(pEntity))
	{
	}
	else
	{
		pFile->addEntity(pEntity);
		if (!SaveFileEntitiesToDatabase(pFile))
		{
		}
		else
		{
			HistoryManager::instance().RecordEntityAddedToFile(pFile, pEntity);
			bOk = true;
		}
	}

	return bOk;
}

bool TagManager::RemoveEntityFromFile(PFile pFile, PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	if (NULL == pFile || NULL == pEntity)
	{
		return false;
	}
	pFile->removeEntity(pEntity);
	if (!RemoveFileEntityFromDatabase(pFile, pEntity))
	{
		return false;
	}
	HistoryManager::instance().RecordEntityRemovedFromFile(pFile, pEntity);
	return true;
}

bool TagManager::AddSubEntity(PEntity pParent, PEntity pSubEntity)
{
	AiThreadSafety::Lock guard;
	bool bOk = false;

	if (NULL == pParent || NULL == pSubEntity)
	{
	}
	else if (!SaveEntityToDatabase(pSubEntity))
	{
	}
	else if (!SaveEntityToDatabase(pParent))
	{
		/* Parent row + graph must exist before the junction insert. */
	}
	else
	{
		const std::vector<Entity*>& rSubs = pParent->GetSubEntities();
		bool bAlreadyLinked = false;
		for (size_t i = 0; i < rSubs.size(); ++i)
		{
			if (rSubs[i] == pSubEntity)
			{
				bAlreadyLinked = true;
				break;
			}
		}
		if (!bAlreadyLinked)
		{
			pParent->AddSubEntity(pSubEntity);
		}

		if (!SaveEntitySubEntityToDatabase(pParent, pSubEntity))
		{
		}
		else
		{
			bOk = true;
		}
	}

	return bOk;
}

bool TagManager::CommitNewFile(PFile pFile)
{
	AiThreadSafety::Lock guard;
	if (NULL == pFile)
	{
		return false;
	}
	if (!addFile(pFile))
	{
		delete pFile;
		return false;
	}
	if (!SaveFileToDatabase(pFile))
	{
		removeFile(pFile);
		return false;
	}
	HistoryManager::instance().RecordFileAdded(pFile);
	return true;
}

bool TagManager::DeleteFile(PFile pFile)
{
	AiThreadSafety::Lock guard;
	if (NULL == pFile)
	{
		return false;
	}
	const FileSnapshot snap = HistoryManager::CaptureFile(pFile);
	if (!DeleteFileFromDatabase(pFile))
	{
		return false;
	}
	if (!removeFile(pFile))
	{
		return false;
	}
	HistoryManager::instance().RecordFileDeleted(snap);
	return true;
}

bool TagManager::DeleteAllFromDatabase()
{
	AiThreadSafety::Lock guard;
	bool bOk = false;
	if (NULL == m_pTagStore)
	{
		wxLogError("DeleteAllFromDatabase: tag store is NULL");
	}
	else
	{
		bOk = m_pTagStore->DeleteAll();
		if (bOk)
		{
			clear();
			HistoryManager::instance().Clear();
			CAiManager::instance().ClearPendingQueue();
			CAiManager::instance().Feedback().ClearAll();
		}
	}
	return bOk;
}

void TagManager::ReconcileTagsFromDatabase()
{
	AiThreadSafety::Lock guard;
	if (NULL == m_pTagStore)
	{
		wxLogError("ReconcileTagsFromDatabase: tag store is NULL");
	}
	else
	{
		std::vector<PTag> loadedTags;
		m_pTagStore->LoadAllTags(loadedTags);
		for (size_t i = 0; i < loadedTags.size(); ++i)
		{
			PTag pTag = loadedTags[i];
			if (NULL == pTag)
			{
			}
			else if (NULL != getTagById(pTag->GetId()))
			{
				delete pTag;
			}
			else if (!addTag(pTag))
			{
				delete pTag;
			}
		}
	}
}
