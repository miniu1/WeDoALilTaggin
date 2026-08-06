#define _CRT_SECURE_NO_WARNINGS
#include "TagManager.h"

#include "Ai/AiThreadSafety.h"

#include "Ai/CAiManager.h"
#include "AttributeDbIdentity.h"
#include "HistoryManager.h"
#include "Ai/IAiFeedbackStore.h"
#include "Top.h"

#include <wx/log.h>

#include "sqlite3.h"

#include <algorithm>
#include <cstdio>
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

static const char* const TAGGING_DATABASE_FILEPATH =
	"C:\\Users\\nil\\Documents\\Programming\\programs\\C\\WeDoALilTaggin\\Tags.db";

#define SQLITE_PREPARE_FLAGS_NONE                      -1

#define SQL_TABLE_TAGS_ID_COL_IDX                       0
#define SQL_TABLE_TAGS_NAME_COL_IDX                     1

#define SQL_TABLE_ATTRIBUTES_ID_COL_IDX                 0
#define SQL_TABLE_ATTRIBUTES_NAME_TAG_ID_COL_IDX        1

#define SQL_TABLE_ATTRIBUTE_VALUES_ATTRIBUTE_ID_COL_IDX 0
#define SQL_TABLE_ATTRIBUTE_VALUES_VALUE_TAG_ID_COL_IDX 1

#define SQL_TABLE_ENTITIES_ID_COL_IDX                   0

#define SQL_TABLE_FILES_ID_COL_IDX                      0
#define SQL_TABLE_FILES_FILEPATH_COL_IDX                1

#define TAG_MANAGER_SQL_BUFFER_SIZE                     128

} // namespace

TagManager& TagManager::instance()
{
	static TagManager s;
	return s;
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
					return pLeft->getName() == pRight->getName();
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

void TagManager::LoadAllFromDatabase()
{
	AiThreadSafety::Lock guard;
	int           nRet                                = RET_OK;
	sqlite3*      pDatabase                           = NULL;
	sqlite3_stmt* pSelecFilesStatement                = NULL;
	sqlite3_stmt* pSelectTagsStatement                = NULL;
	sqlite3_stmt* pSelectAttrsStatement               = NULL;
	sqlite3_stmt* pSelectEntitiesStatement            = NULL;
	char          szSqlSelectAllTags[TAG_MANAGER_SQL_BUFFER_SIZE]     = { "\0" };
	char          szSqlSelectAllAttrs[TAG_MANAGER_SQL_BUFFER_SIZE]    = { "\0" };
	char          szSqlSelectAllEntities[TAG_MANAGER_SQL_BUFFER_SIZE] = { "\0" };
	char          szSqlSelectAllFiles[TAG_MANAGER_SQL_BUFFER_SIZE]    = { "\0" };

	snprintf(
		szSqlSelectAllTags,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllTags),
		"SELECT id, val FROM tags;"
	);

	snprintf(
		szSqlSelectAllAttrs,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllAttrs),
		"SELECT id, name_tag_id FROM attributes;"
	);

	snprintf(
		szSqlSelectAllEntities,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
		"SELECT id FROM entities;"
	);

	snprintf(
		szSqlSelectAllFiles,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllFiles),
		"SELECT id, filepath FROM files;"
	);

	if (sqlite3_open(TAGGING_DATABASE_FILEPATH, &pDatabase) != SQLITE_OK)
	{
		wxLogError("%s: Failed to open database file (%s)", __FUNCTION__, TAGGING_DATABASE_FILEPATH);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllTags, SQLITE_PREPARE_FLAGS_NONE, &pSelectTagsStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("%s: Failed to prepare sql statement for tags: %d", __FUNCTION__, nRet);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllAttrs, SQLITE_PREPARE_FLAGS_NONE, &pSelectAttrsStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("%s: Failed to prepare sql statement for attributes: %d", __FUNCTION__, nRet);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, SQLITE_PREPARE_FLAGS_NONE, &pSelectEntitiesStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("%s: Failed to prepare sql statement for entities: %d", __FUNCTION__, nRet);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllFiles, SQLITE_PREPARE_FLAGS_NONE, &pSelecFilesStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("%s: Failed to prepare sql statement for files: %d", __FUNCTION__, nRet);
	}
	else
	{
		Tag*          pTag               = NULL;
		Attr*         pAttr              = NULL;
		Entity*       pEntity            = NULL;
		File*         pFile              = NULL;

		sqlite3_stmt* pAttrVals          = NULL;
		sqlite3_stmt* pEntityTags        = NULL;
		sqlite3_stmt* pEntityAttrs       = NULL;
		sqlite3_stmt* pEntitySubEntities = NULL;
		sqlite3_stmt* pFileTags          = NULL;
		sqlite3_stmt* pFileAttrs         = NULL;
		sqlite3_stmt* pFileEntities      = NULL;

		bool          bValidAttr         = true;
		bool          bValidEntity       = true;
		bool          bValidFile         = true;

		/* Load all tags first */
		while (sqlite3_step(pSelectTagsStatement) == SQLITE_ROW)
		{
			const int nTagId = sqlite3_column_int(pSelectTagsStatement, SQL_TABLE_TAGS_ID_COL_IDX);
			const unsigned char* pszTagName = sqlite3_column_text(pSelectTagsStatement, SQL_TABLE_TAGS_NAME_COL_IDX);

			if ((nTagId >= 0) && (pszTagName != NULL))
			{
				pTag = new Tag(nTagId, pszTagName);
				addTag(pTag);
			}
		}

		/* Then load all attributes */
		while (sqlite3_step(pSelectAttrsStatement) == SQLITE_ROW)
		{
			const int nAttrId    = sqlite3_column_int(pSelectAttrsStatement, SQL_TABLE_ATTRIBUTES_ID_COL_IDX);
			const int nNameTagId = sqlite3_column_int(pSelectAttrsStatement, SQL_TABLE_ATTRIBUTES_NAME_TAG_ID_COL_IDX);

			if (nAttrId < 0)
			{
				wxLogError("ID returned for attribute [%d] was negative!", nAttrId);
			}
			else if (nNameTagId < 0)
			{
				wxLogError("ID returned for name_tag_id [%d] was negative!", nNameTagId);
			}
			else
			{
				Tag* pNameTag = getTagById(nNameTagId);
				if (NULL == pNameTag)
				{
					wxLogError("Failed to find Tag object for name_tag_id %d", nNameTagId);
					bValidAttr = false;
				}
				else
				{
					pAttr = new Attr();
					bValidAttr = true;

					pAttr->SetId(nAttrId);
					pAttr->setName(pNameTag);

					snprintf(
						szSqlSelectAllAttrs,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllAttrs),
						"SELECT value_tag_id FROM attribute_values WHERE attribute_id = %d;",
						nAttrId
					);

					if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllAttrs, -1, &pAttrVals, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement: %d", nRet);
						bValidAttr = false;
					}
					else
					{
						Tag* pValueTag = NULL;

						while (sqlite3_step(pAttrVals) == SQLITE_ROW)
						{
							const int nValueTagId = sqlite3_column_int(pAttrVals, 0);

							if (nValueTagId < 0)
							{
								wxLogError("ID returned for value_tag_id [%d] was negative!", nValueTagId);
								bValidAttr = false;
							}
							else
							{
								pValueTag = getTagById(nValueTagId);

								if (NULL == pValueTag)
								{
									wxLogError("Failed to find Tag object for value_tag_id %d", nValueTagId);
									bValidAttr = false;
								}
								else
								{
									pAttr->addVal(pValueTag);
								}
							}
						}

						sqlite3_finalize(pAttrVals);
						pAttrVals = NULL;

						if (!bValidAttr && (NULL != pAttr))
						{
							delete pAttr;
							pAttr = NULL;
						}
						else
						{
							addAttribute(pAttr);
						}
					}
				}
			}
		}

		/* Load all entities; load each entity's tags and attributes here, then sub-entities
		   after all entities have been created so cross-references resolve. */
		while (sqlite3_step(pSelectEntitiesStatement) == SQLITE_ROW)
		{
			const int nEntityId = sqlite3_column_int(pSelectEntitiesStatement, SQL_TABLE_FILES_ID_COL_IDX);

			if (nEntityId < 0)
			{
				wxLogError("ID returned for entity [%d] was negative!", nEntityId);
			}
			else
			{
				pEntity = new Entity();
				pEntity->SetId(nEntityId);

				bValidEntity = true;

				snprintf(
					szSqlSelectAllEntities,
					ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
					"SELECT tag_id FROM entity_tags WHERE entity_id = %d;",
					nEntityId
				);

				if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, -1, &pEntityTags, NULL)) != SQLITE_OK)
				{
					wxLogError("Failed to prepare sql statement: %d", nRet);
					bValidEntity = false;
				}
				else
				{
					Tag* pEntityTag = NULL;

					while (sqlite3_step(pEntityTags) == SQLITE_ROW)
					{
						const int nTagId = sqlite3_column_int(pEntityTags, 0);

						if (nTagId < 0)
						{
							wxLogError("ID returned for tag [%d] was negative!", nTagId);
							bValidEntity = false;
						}
						else
						{
							pEntityTag = getTagById(nTagId);
							if (NULL == pEntityTag)
							{
								wxLogError("getTagById() returned NULL unexpectedly for ID [%d]!", nTagId);
								bValidEntity = false;
							}
							else
							{
								pEntity->AddTag(pEntityTag);
							}
						}
					}

					sqlite3_finalize(pEntityTags);
					pEntityTags = NULL;
				}

				if (bValidEntity)
				{
					snprintf(
						szSqlSelectAllEntities,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
						"SELECT attribute_id FROM entity_attributes WHERE entity_id = %d;",
						nEntityId
					);

					if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, -1, &pEntityAttrs, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement: %d", nRet);
						bValidEntity = false;
					}
					else
					{
						Attr* pEntityAttr = NULL;

						while (sqlite3_step(pEntityAttrs) == SQLITE_ROW)
						{
							const int nAttrId = sqlite3_column_int(pEntityAttrs, 0);

							if (nAttrId < 0)
							{
								wxLogError("ID returned for attribute [%d] was negative!", nAttrId);
								bValidEntity = false;
							}
							else
							{
								pEntityAttr = getAttributeById(nAttrId);
								if (NULL == pEntityAttr)
								{
									wxLogError("getAttributeById() returned NULL unexpectedly for ID [%d]!", nAttrId);
									bValidEntity = false;
								}
								else
								{
									pEntity->AddAttribute(pEntityAttr);
								}
							}
						}
					}

					sqlite3_finalize(pEntityAttrs);
					pEntityAttrs = NULL;
				}

				if (!bValidEntity && (NULL != pEntity))
				{
					delete pEntity;
					pEntity = NULL;
				}
				else
				{
					addEntity(pEntity);
				}
			}
		}

		/* Re-run the entities query to wire up sub-entities now that every entity exists. */
		sqlite3_finalize(pSelectEntitiesStatement);
		pSelectEntitiesStatement = NULL;

		snprintf(
			szSqlSelectAllEntities,
			ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
			"SELECT id FROM entities;"
		);

		if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, -1, &pSelectEntitiesStatement, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare sql statement: %d", nRet);
		}
		else
		{
			while (sqlite3_step(pSelectEntitiesStatement) == SQLITE_ROW)
			{
				const int nEntityId = sqlite3_column_int(pSelectEntitiesStatement, SQL_TABLE_FILES_ID_COL_IDX);

				pEntity = getEntityById(nEntityId);
				if (NULL == pEntity)
				{
					wxLogError("getEntityById() returned NULL unexpectedly for ID [%d]!", nEntityId);
				}
				else
				{
					snprintf(
						szSqlSelectAllEntities,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
						"SELECT sub_entity_id FROM entity_sub_entities WHERE entity_id = %d;",
						nEntityId
					);

					if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, -1, &pEntitySubEntities, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement: %d", nRet);
					}
					else
					{
						Entity* pSubEntity = NULL;
						while (sqlite3_step(pEntitySubEntities) == SQLITE_ROW)
						{
							const int nSubEntityId = sqlite3_column_int(pEntitySubEntities, 0);

							pSubEntity = getEntityById(nSubEntityId);
							if (NULL == pSubEntity)
							{
								wxLogError("getEntityById() returned NULL unexpectedly for ID [%d]!", nSubEntityId);
							}
							else
							{
								pEntity->AddSubEntity(pSubEntity);
							}
						}

						sqlite3_finalize(pEntitySubEntities);
						pEntitySubEntities = NULL;
					}
				}
			}
		}

		/* Finally load all files */
		while (sqlite3_step(pSelecFilesStatement) == SQLITE_ROW)
		{
			const int nFileId = sqlite3_column_int(pSelecFilesStatement, SQL_TABLE_FILES_ID_COL_IDX);
			const unsigned char* pszFilePath = sqlite3_column_text(
				pSelecFilesStatement,
				SQL_TABLE_FILES_FILEPATH_COL_IDX
			);

			if (nFileId < 0)
			{
				wxLogError("ID returned for file [%d] was negative!", nFileId);
			}
			else if (pszFilePath == NULL)
			{
				wxLogError("Missing filepath for file id [%d]!", nFileId);
			}
			else
			{
				pFile      = new File(nFileId, pszFilePath);
				bValidFile = true;

				snprintf(
					szSqlSelectAllFiles,
					ARRAY_ELEMENT_COUNT(szSqlSelectAllFiles),
					"SELECT tag_id FROM file_tags WHERE file_id = %d;",
					nFileId
				);

				if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllFiles, -1, &pFileTags, NULL)) != SQLITE_OK)
				{
					wxLogError("Failed to prepare sql statement: %d", nRet);
					bValidFile = false;
				}
				else
				{
					Tag* pFileTag = NULL;

					while (sqlite3_step(pFileTags) == SQLITE_ROW)
					{
						const int nTagId = sqlite3_column_int(pFileTags, 0);

						if (nTagId < 0)
						{
							wxLogError("ID returned for tag_id [%d] was negative!", nTagId);
							bValidFile = false;
						}
						else
						{
							pFileTag = getTagById(nTagId);
							if (NULL == pFileTag)
							{
								wxLogError("getTagById() returned NULL unexpectedly for ID [%d]!", nTagId);
								bValidFile = false;
							}
							else
							{
								pFile->addTag(pFileTag);
							}
						}
					}

					sqlite3_finalize(pFileTags);
					pFileTags = NULL;
				}

				if (bValidFile)
				{
					snprintf(
						szSqlSelectAllFiles,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllFiles),
						"SELECT attribute_id FROM file_attributes WHERE file_id = %d;",
						nFileId
					);

					if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllFiles, -1, &pFileAttrs, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement: %d", nRet);
						bValidFile = false;
					}
					else
					{
						Attr* pFileAttr = NULL;

						while (sqlite3_step(pFileAttrs) == SQLITE_ROW)
						{
							const int nAttrId = sqlite3_column_int(pFileAttrs, 0);

							if (nAttrId < 0)
							{
								wxLogError("ID returned for attribute_id [%d] was negative!", nAttrId);
								bValidFile = false;
							}
							else
							{
								pFileAttr = getAttributeById(nAttrId);
								if (NULL == pFileAttr)
								{
									wxLogError("getAttributeById() returned NULL unexpectedly for ID [%d]!", nAttrId);
									bValidFile = false;
								}
								else
								{
									pFile->addAttribute(pFileAttr);
								}
							}
						}
					}

					sqlite3_finalize(pFileAttrs);
					pFileAttrs = NULL;
				}

				if (bValidFile)
				{
					snprintf(
						szSqlSelectAllFiles,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllFiles),
						"SELECT entity_id FROM file_entities WHERE file_id = %d;",
						nFileId
					);

					if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllFiles, -1, &pFileEntities, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement: %d", nRet);
						bValidFile = false;
					}
					else
					{
						Entity* pFileEntity = NULL;

						while (sqlite3_step(pFileEntities) == SQLITE_ROW)
						{
							const int nEntityId = sqlite3_column_int(pFileEntities, 0);

							if (nEntityId < 0)
							{
								wxLogError("ID returned for entity_id [%d] was negative!", nEntityId);
								bValidFile = false;
							}
							else
							{
								pFileEntity = getEntityById(nEntityId);
								if (NULL == pFileEntity)
								{
									wxLogError("getEntityById() returned NULL unexpectedly for ID [%d]!", nEntityId);
									bValidFile = false;
								}
								else
								{
									pFile->addEntity(pFileEntity);
								}
							}
						}
					}

					sqlite3_finalize(pFileEntities);
					pFileEntities = NULL;
				}

				if (!bValidFile && (NULL != pFile))
				{
					delete pFile;
					pFile = NULL;
				}
				else
				{
					addFile(pFile);
				}
			}
		}

		sqlite3_finalize(pSelecFilesStatement);
		pSelecFilesStatement = NULL;
		sqlite3_finalize(pSelectEntitiesStatement);
		pSelectEntitiesStatement = NULL;
		sqlite3_finalize(pSelectAttrsStatement);
		pSelectAttrsStatement = NULL;
		sqlite3_finalize(pSelectTagsStatement);
		pSelectTagsStatement = NULL;
	}

	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}
}

void TagManager::LoadAllTagsFromDatabase()
{
	AiThreadSafety::Lock guard;
}

void TagManager::LoadAllAttributesFromDatabase()
{
	AiThreadSafety::Lock guard;
}

void TagManager::LoadAllEntitiesFromDatabase()
{
	AiThreadSafety::Lock guard;
}

void TagManager::SaveTagToDatabase(PTag pTag)
{
	AiThreadSafety::Lock guard;
	sqlite3*      pTagsDatabase                 = NULL;
	sqlite3_stmt* pSqlStmt                      = NULL;
	const char*   pszDatabaseFilePath           = TAGGING_DATABASE_FILEPATH;
	int           nSqlite3Ret                   = SQLITE_ERROR;

	if (NULL == pTag)
	{
		wxLogError("Incoming tag is NULL!");
	}
	else if (sqlite3_open(pszDatabaseFilePath, &pTagsDatabase) != SQLITE_OK)
	{
		wxLogError("Failed to open database file (%s)", pszDatabaseFilePath);
	}
	else
	{
		const std::string sName      = pTag->getName();
		static const char szSelect[] = "SELECT id FROM tags WHERE val = ?;";

		if ((nSqlite3Ret = sqlite3_prepare_v2(pTagsDatabase, szSelect, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare tag lookup: %d", nSqlite3Ret);
		}
		else if (
			(nSqlite3Ret = sqlite3_bind_text(
				pSqlStmt,
				1,
				sName.c_str(),
				(int)sName.length(),
				SQLITE_STATIC
			)) != SQLITE_OK
		)
		{
			wxLogError("Failed to bind tag name for lookup: %d", nSqlite3Ret);
		}
		else
		{
			nSqlite3Ret = sqlite3_step(pSqlStmt);
			if (nSqlite3Ret == SQLITE_ROW)
			{
				pTag->SetId(static_cast<ENTITY_ID_T>(sqlite3_column_int(pSqlStmt, 0)));
				wxLogDebug("Tag [%s] already in database (id = %d)", sName.c_str(), (int)pTag->GetId());
				ReindexTag(pTag);
			}
			else if (nSqlite3Ret != SQLITE_DONE)
			{
				wxLogError("sqlite3_step() failed on tag lookup: %d", nSqlite3Ret);
			}
			else
			{
				sqlite3_finalize(pSqlStmt);
				pSqlStmt = NULL;

				static const char szInsert[] = "INSERT INTO tags (val) VALUES (?);";
				if ((nSqlite3Ret = sqlite3_prepare_v2(pTagsDatabase, szInsert, -1, &pSqlStmt, NULL)) != SQLITE_OK)
				{
					wxLogError("Failed to prepare tag insert: %d", nSqlite3Ret);
				}
				else if (
					(nSqlite3Ret = sqlite3_bind_text(
						pSqlStmt,
						1,
						sName.c_str(),
						(int)sName.length(),
						SQLITE_STATIC
					)) != SQLITE_OK
				)
				{
					wxLogError("Failed to bind tag name for insert: %d", nSqlite3Ret);
				}
				else if ((nSqlite3Ret = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
				{
					wxLogError("Failed to execute tag insert: %d", nSqlite3Ret);
				}
				else
				{
					pTag->SetId(static_cast<ENTITY_ID_T>(sqlite3_last_insert_rowid(pTagsDatabase)));
					ReindexTag(pTag);
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
}

bool TagManager::SaveAttributeToDatabase(PAttr pAttr)
{
	AiThreadSafety::Lock guard;
	bool          bRet                    = false;
	sqlite3*      pDatabase               = NULL;
	sqlite3_stmt* pSqlStmt                = NULL;
	const char*   pszDatabaseFilePath     = TAGGING_DATABASE_FILEPATH;
	int           nSqlite3Ret             = SQLITE_ERROR;

	if (NULL == pAttr)
	{
		wxLogError("Incoming attribute is NULL!");
	}
	else if (NULL == pAttr->getName())
	{
		wxLogError("Attribute has no name tag!");
	}
	else
	{
		PTag pNameT = pAttr->getName();
		if (static_cast<int>(pNameT->GetId()) <= INVALID_ID)
		{
			SaveTagToDatabase(pNameT);
		}
		if (static_cast<int>(pNameT->GetId()) <= INVALID_ID)
		{
			wxLogError("Attribute name tag could not be persisted.");
		}
		else
		{
			const std::vector<PTag>& rVals     = pAttr->getVals();
			bool                     bTagsOk = true;
			for (size_t t = 0; t < rVals.size(); t++)
			{
				PTag pVal = rVals[t];
				if (NULL == pVal)
				{
					continue;
				}
				if (static_cast<int>(pVal->GetId()) <= INVALID_ID)
				{
					SaveTagToDatabase(pVal);
				}
				if (static_cast<int>(pVal->GetId()) <= INVALID_ID)
				{
					wxLogError("Value tag at index [%d] could not be persisted.", (int)t);
					bTagsOk = false;
					break;
				}
			}
			if (bTagsOk)
			{
				if (DoesAttributeExistInDatabase(pAttr))
				{
					wxLogDebug(
						"Attribute name_tag_id [%d] with matching values already in database (id = %d)",
						static_cast<int>(pNameT->GetId()),
						static_cast<int>(pAttr->GetId()));
					bRet = true;
				}
				else if (sqlite3_open(pszDatabaseFilePath, &pDatabase) != SQLITE_OK)
				{
					wxLogError("Failed to open database file (%s)", pszDatabaseFilePath);
				}
				else
				{
					const int nNameTagId = static_cast<int>(pNameT->GetId());
					static const char szInsert[] = "INSERT INTO attributes (name_tag_id) VALUES (?);";

					if ((nSqlite3Ret = sqlite3_prepare_v2(pDatabase, szInsert, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare attribute insert: %d", nSqlite3Ret);
					}
					else if ((nSqlite3Ret = sqlite3_bind_int(pSqlStmt, 1, nNameTagId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind name_tag_id for insert: %d", nSqlite3Ret);
					}
					else if ((nSqlite3Ret = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
					{
						wxLogError("Failed to execute attribute insert: %d", nSqlite3Ret);
					}
					else
					{
						const sqlite3_int64 nAttrRowId = sqlite3_last_insert_rowid(pDatabase);
						pAttr->SetId(static_cast<ENTITY_ID_T>(nAttrRowId));

						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;

						static const char szValIns[] =
							"INSERT INTO attribute_values (attribute_id, value_tag_id) VALUES (?, ?);";
						if ((nSqlite3Ret = sqlite3_prepare_v2(pDatabase, szValIns, -1, &pSqlStmt, NULL)) != SQLITE_OK)
						{
							wxLogError("Failed to prepare attribute_values insert: %d", nSqlite3Ret);
						}
						else
						{
							bool                     bValuesOk = true;
							const std::vector<PTag>& rValsInner = pAttr->getVals();

							for (size_t i = 0; i < rValsInner.size(); i++)
							{
								PTag pValTag = rValsInner[i];
								if (NULL == pValTag)
								{
									wxLogError("Attribute value tag is NULL at index [%d]", (int)i);
									bValuesOk = false;
									break;
								}
								if (static_cast<int>(pValTag->GetId()) <= INVALID_ID)
								{
									wxLogError(
										"Value tag at index [%d] is not persisted; save tags first.",
										(int)i
									);
									bValuesOk = false;
									break;
								}
								if ((nSqlite3Ret = sqlite3_bind_int64(pSqlStmt, 1, nAttrRowId)) != SQLITE_OK)
								{
									wxLogError("Failed to bind attribute_id: %d", nSqlite3Ret);
									bValuesOk = false;
									break;
								}
								if (
									(nSqlite3Ret = sqlite3_bind_int(
										pSqlStmt,
										2,
										static_cast<int>(pValTag->GetId())
									)) != SQLITE_OK
								)
								{
									wxLogError("Failed to bind value_tag_id: %d", nSqlite3Ret);
									bValuesOk = false;
									break;
								}
								nSqlite3Ret = sqlite3_step(pSqlStmt);
								if (nSqlite3Ret != SQLITE_DONE)
								{
									wxLogError("Failed to insert attribute_values row: %d", nSqlite3Ret);
									bValuesOk = false;
									break;
								}
								nSqlite3Ret = sqlite3_reset(pSqlStmt);
								if (nSqlite3Ret != SQLITE_OK)
								{
									wxLogError("sqlite3_reset failed: %d", nSqlite3Ret);
									bValuesOk = false;
									break;
								}
							}

							if (bValuesOk)
							{
								bRet = true;
							}
						}
					}

					if (NULL != pSqlStmt)
					{
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
					}
				}
			}
		}
	}

	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}

	if (bRet)
	{
		const ENTITY_ID_T nId = pAttr->GetId();
		PAttr pExisting = (nId > INVALID_ID) ? getAttributeById(nId) : NULL;
		if (NULL == pExisting)
		{
			if (!addAttribute(pAttr))
			{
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

	return bRet;
}

bool TagManager::DoesAttributeExistInDatabase(PAttr pAttr)
{
	AiThreadSafety::Lock guard;
	bool     bExists   = false;
	sqlite3* pDatabase = NULL;

	if (NULL == pAttr)
	{
		wxLogError("Attribute is NULL");
	}
	else if (NULL == pAttr->getName())
	{
		wxLogError("Attribute has no name tag");
	}
	else if (static_cast<int>(pAttr->getName()->GetId()) <= INVALID_ID)
	{
		wxLogError("Attribute name tag is not persisted");
	}
	else
	{
		bool                     bValueTagsOk = true;
		std::vector<int>         valueTagIds;
		const std::vector<PTag>& rVals = pAttr->getVals();

		for (size_t i = 0; i < rVals.size(); ++i)
		{
			PTag pVal = rVals[i];
			if (NULL == pVal)
			{
				continue;
			}
			if (static_cast<int>(pVal->GetId()) <= INVALID_ID)
			{
				wxLogError(
					"DoesAttributeExistInDatabase: value tag at index [%d] is not persisted",
					static_cast<int>(i));
				bValueTagsOk = false;
				break;
			}
			valueTagIds.push_back(static_cast<int>(pVal->GetId()));
		}

		if (!bValueTagsOk)
		{
		}
		else if (sqlite3_open(TAGGING_DATABASE_FILEPATH, &pDatabase) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s)",
				TAGGING_DATABASE_FILEPATH);
		}
		else
		{
			int nFoundId = 0;
			if (AttributeDbIdentity::FindAttributeIdByNameAndValues(
					pDatabase,
					static_cast<int>(pAttr->getName()->GetId()),
					valueTagIds,
					&nFoundId))
			{
				pAttr->SetId(static_cast<ENTITY_ID_T>(nFoundId));
				bExists = true;
			}
		}
	}

	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}

	return bExists;
}

bool TagManager::SaveEntityToDatabase(PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	bool          bRet                    = false;
	sqlite3*      pDatabase               = NULL;
	sqlite3_stmt* pSqlStmt                = NULL;
	const char*   pszDatabaseFilePath     = TAGGING_DATABASE_FILEPATH;
	int           nSqlite3Ret             = SQLITE_ERROR;

	if (NULL == pEntity)
	{
		wxLogError("Incoming entity is NULL!");
	}
	else
	{
		bool bRowOk = DoesEntityExistInDatabase(pEntity);
		if (bRowOk)
		{
		}
		else if (sqlite3_open(pszDatabaseFilePath, &pDatabase) != SQLITE_OK)
		{
			wxLogError("Failed to open database file (%s)", pszDatabaseFilePath);
		}
		else
		{
			static const char szInsert[] = "INSERT INTO entities DEFAULT VALUES;";

			if ((nSqlite3Ret = sqlite3_prepare_v2(pDatabase, szInsert, -1, &pSqlStmt, NULL)) != SQLITE_OK)
			{
				wxLogError("Failed to prepare entity insert: %d", nSqlite3Ret);
			}
			else if ((nSqlite3Ret = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
			{
				wxLogError("Failed to execute entity insert: %d", nSqlite3Ret);
			}
			else
			{
				pEntity->SetId(static_cast<ENTITY_ID_T>(sqlite3_last_insert_rowid(pDatabase)));
				bRowOk = true;
			}

			if (NULL != pSqlStmt)
			{
				sqlite3_finalize(pSqlStmt);
				pSqlStmt = NULL;
			}
		}

		if (NULL != pDatabase)
		{
			sqlite3_close(pDatabase);
			pDatabase = NULL;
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
	sqlite3* pDatabase     = NULL;
	bool     bEntityExists = false;

	if (NULL == pEntity)
	{
		wxLogError("Entity is NULL");
	}
	else
	{
		/* The entity id is bound rather than concatenated so the query text
		   stays constant regardless of the id value (parameterized like the
		   other lookups in this file). */
		static const char szSelectEntity[] = "SELECT id FROM entities WHERE id = ?;";
		const int nEntityId = static_cast<int>(pEntity->GetId());
		sqlite3_stmt* pSelectStatement = NULL;
		int nSqlRet = SQLITE_ERROR;
		if (sqlite3_open(TAGGING_DATABASE_FILEPATH, &pDatabase) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s)",
				TAGGING_DATABASE_FILEPATH
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pDatabase,
			szSelectEntity, -1, &pSelectStatement, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare sql statement: [%s] | Error code = %d", szSelectEntity, nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSelectStatement, 1, nEntityId)) != SQLITE_OK)
		{
			wxLogError("Failed to bind entity id: %d", nSqlRet);
		}
		else if (((nSqlRet = sqlite3_step(pSelectStatement)) != SQLITE_DONE) && (nSqlRet != SQLITE_ROW))
		{
			wxLogError("Invalid SQL return code: [%d]", nSqlRet);
		}
		else
		{
			bEntityExists = (nSqlRet == SQLITE_ROW);
		}
	}

	return bEntityExists;
}

bool TagManager::SaveEntityTagsToDatabase(PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	bool          bRet               = false;
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pDatabase          = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = TAGGING_DATABASE_FILEPATH;

	if (NULL == pEntity)
	{
		wxLogError("Incoming entity is NULL!");
	}
	else
	{
		const int nEntityId = static_cast<int>(pEntity->GetId());
		if (nEntityId <= INVALID_ID)
		{
			wxLogError("Invalid entity id; persist the entity row first.");
		}
		else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else
		{
			const std::vector<PTag>& tags = pEntity->GetTags();
			bRet                          = true;

			static const char szSelectTag[] = "SELECT id FROM tags WHERE id = ?;";
			static const char szInsertEntityTag[] =
				"INSERT INTO entity_tags (entity_id, tag_id) VALUES (?, ?);";

			for (size_t i = 0; i < tags.size(); i++)
			{
				PTag pCurrentTag = tags.at(i);
				if (NULL == pCurrentTag)
				{
					wxLogError("Tag is NULL at entity tag index [%zu]!", i);
					bRet = false;
					continue;
				}

				const int nCurrentTagId = static_cast<int>(pCurrentTag->GetId());
				if (nCurrentTagId <= INVALID_ID)
				{
					SaveTagToDatabase(pCurrentTag);
				}
				if (static_cast<int>(pCurrentTag->GetId()) <= INVALID_ID)
				{
					wxLogError(
						"Invalid tag id at entity tag index [%zu] after save.",
						i
					);
					bRet = false;
					continue;
				}

				if ((nSqlRet = sqlite3_prepare_v2(
					pDatabase, szSelectTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
				{
					wxLogError("Failed to prepare tag lookup: %d", nSqlRet);
					bRet = false;
					continue;
				}
				if ((nSqlRet = sqlite3_bind_int(
					pSqlStmt, 1, static_cast<int>(pCurrentTag->GetId()))) != SQLITE_OK)
				{
					wxLogError("Failed to bind tag id: %d", nSqlRet);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;
					bRet     = false;
					continue;
				}

				nSqlRet = sqlite3_step(pSqlStmt);
				sqlite3_finalize(pSqlStmt);
				pSqlStmt = NULL;

				if (nSqlRet != SQLITE_ROW)
				{
					wxLogError(
						"Tag (ID = %d) does not exist in database at entity tag index [%zu]",
						static_cast<int>(pCurrentTag->GetId()),
						i
					);
					bRet = false;
					continue;
				}

				if ((nSqlRet = sqlite3_prepare_v2(
					pDatabase, szInsertEntityTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
				{
					wxLogError("Failed to prepare entity_tags insert: %d", nSqlRet);
					bRet = false;
					continue;
				}
				if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nEntityId)) != SQLITE_OK)
				{
					wxLogError("Failed to bind entity_id: %d", nSqlRet);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;
					bRet     = false;
					continue;
				}
				if ((nSqlRet = sqlite3_bind_int(
					pSqlStmt, 2, static_cast<int>(pCurrentTag->GetId()))) != SQLITE_OK)
				{
					wxLogError("Failed to bind tag_id: %d", nSqlRet);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;
					bRet     = false;
					continue;
				}

				nSqlRet = sqlite3_step(pSqlStmt);
				sqlite3_finalize(pSqlStmt);
				pSqlStmt = NULL;

				if (SQLITE_DONE == nSqlRet)
				{
					wxLogInfo("Successfully added entity tag to database");
				}
				else if (SQLITE_CONSTRAINT == nSqlRet)
				{
					wxLogInfo(
						"entity_tags link (entity_id=%d, tag_id=%d) already exists; skipping",
						nEntityId,
						static_cast<int>(pCurrentTag->GetId())
					);
				}
				else
				{
					wxLogError(
						"Failed to add entity tag to database, error code = %d",
						nSqlRet
					);
					bRet = false;
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}

	return bRet;
}

bool TagManager::SaveEntityAttributesToDatabase(PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	bool          bRet               = false;
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pDatabase          = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = TAGGING_DATABASE_FILEPATH;

	if (NULL == pEntity)
	{
		wxLogError("Incoming entity is NULL!");
	}
	else
	{
		const int nEntityId = static_cast<int>(pEntity->GetId());
		if (nEntityId <= INVALID_ID)
		{
			wxLogError("Invalid entity id; persist the entity row first.");
		}
		else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else
		{
			const std::vector<PAttr>& attrs = pEntity->GetAttributes();
			bRet                            = true;

			static const char szInsertEntityAttr[] =
				"INSERT INTO entity_attributes (entity_id, attribute_id) VALUES (?, ?);";

			for (size_t i = 0; i < attrs.size(); i++)
			{
				PAttr pCurrentAttr = attrs.at(i);
				if (NULL == pCurrentAttr)
				{
					wxLogError("Attribute is NULL at entity attribute index [%zu]!", i);
					bRet = false;
					continue;
				}

				bool bNeedAttrSave = false;
				if (static_cast<int>(pCurrentAttr->GetId()) <= INVALID_ID)
				{
					bNeedAttrSave = true;
				}
				else
				{
					PTag pN = pCurrentAttr->getName();
					if (NULL == pN || static_cast<int>(pN->GetId()) <= INVALID_ID)
					{
						bNeedAttrSave = true;
					}
				}
				if (!bNeedAttrSave)
				{
					const std::vector<PTag>& rV = pCurrentAttr->getVals();
					for (size_t vi = 0; vi < rV.size(); vi++)
					{
						PTag pV = rV[vi];
						if (NULL != pV && static_cast<int>(pV->GetId()) <= INVALID_ID)
						{
							bNeedAttrSave = true;
							break;
						}
					}
				}
				if (bNeedAttrSave && !SaveAttributeToDatabase(pCurrentAttr))
				{
					wxLogError(
						"Could not persist attribute at entity index [%zu] before entity link.",
						i
					);
					bRet = false;
					continue;
				}

				const int nCurrentAttrId = static_cast<int>(pCurrentAttr->GetId());
				if (nCurrentAttrId <= INVALID_ID)
				{
					wxLogError(
						"Invalid attribute id at entity index [%zu] after save.",
						i
					);
					bRet = false;
					continue;
				}

				if ((nSqlRet = sqlite3_prepare_v2(
					pDatabase, szInsertEntityAttr, -1, &pSqlStmt, NULL)) != SQLITE_OK)
				{
					wxLogError("Failed to prepare entity_attributes insert: %d", nSqlRet);
					bRet = false;
					continue;
				}
				if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nEntityId)) != SQLITE_OK)
				{
					wxLogError("Failed to bind entity_id: %d", nSqlRet);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;
					bRet     = false;
					continue;
				}
				if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentAttrId)) != SQLITE_OK)
				{
					wxLogError("Failed to bind attribute_id: %d", nSqlRet);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;
					bRet     = false;
					continue;
				}

				nSqlRet = sqlite3_step(pSqlStmt);
				sqlite3_finalize(pSqlStmt);
				pSqlStmt = NULL;

				if (SQLITE_DONE == nSqlRet)
				{
					wxLogInfo("Successfully added entity attribute to database");
				}
				else if (SQLITE_CONSTRAINT == nSqlRet)
				{
					wxLogInfo(
						"entity_attributes link (entity_id=%d, attribute_id=%d) already exists; skipping",
						nEntityId,
						nCurrentAttrId
					);
				}
				else
				{
					wxLogError(
						"Failed to add entity attribute to database, error code = %d",
						nSqlRet
					);
					bRet = false;
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}

	return bRet;
}

bool TagManager::SaveEntitySubEntityToDatabase(PEntity pParent, PEntity pSubEntity)
{
	AiThreadSafety::Lock guard;
	bool          bRet               = false;
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pDatabase          = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = TAGGING_DATABASE_FILEPATH;

	if (NULL == pParent || NULL == pSubEntity)
	{
		wxLogError("Parent or sub-entity is NULL!");
	}
	else
	{
		const int nParentId = static_cast<int>(pParent->GetId());
		const int nSubId    = static_cast<int>(pSubEntity->GetId());
		if (nParentId <= INVALID_ID || nSubId <= INVALID_ID)
		{
			wxLogError("Invalid entity id; persist both entity rows first.");
		}
		else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else
		{
			static const char szInsertEntitySubEntity[] =
				"INSERT INTO entity_sub_entities (entity_id, sub_entity_id) VALUES (?, ?);";

			if ((nSqlRet = sqlite3_prepare_v2(
				pDatabase, szInsertEntitySubEntity, -1, &pSqlStmt, NULL)) != SQLITE_OK)
			{
				wxLogError("Failed to prepare entity_sub_entities insert: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nParentId)) != SQLITE_OK)
			{
				wxLogError("Failed to bind parent entity_id: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nSubId)) != SQLITE_OK)
			{
				wxLogError("Failed to bind sub_entity_id: %d", nSqlRet);
			}
			else
			{
				nSqlRet = sqlite3_step(pSqlStmt);
				if (SQLITE_DONE == nSqlRet)
				{
					bRet = true;
				}
				else if (SQLITE_CONSTRAINT == nSqlRet)
				{
					wxLogInfo(
						"entity_sub_entities link (entity_id=%d, sub_entity_id=%d) already exists; skipping",
						nParentId,
						nSubId
					);
					bRet = true;
				}
				else
				{
					wxLogError(
						"Failed to add entity sub-entity link to database, error code = %d",
						nSqlRet
					);
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
		if (NULL != pDatabase)
		{
			sqlite3_close(pDatabase);
		}
	}

	return bRet;
}

bool TagManager::SaveFileEntitiesToDatabase(PFile pFile)
{
	AiThreadSafety::Lock guard;
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = TAGGING_DATABASE_FILEPATH;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else
	{
		const std::string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare file lookup: %d", nSqlRet);
		}
		else if (
			(nSqlRet = sqlite3_bind_text(
				pSqlStmt,
				1,
				sFilePath.c_str(),
				(int)sFilePath.length(),
				SQLITE_STATIC
			)) != SQLITE_OK
		)
		{
			wxLogError("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_ROW)
		{
			if (nSqlRet == SQLITE_DONE)
			{
				wxLogInfo("File does not exist in database; save the file row first.");
			}
			else
			{
				wxLogError("File lookup failed: invalid SQL return code [%d]", nSqlRet);
			}
		}
		else
		{
			const int nFileId = sqlite3_column_int(pSqlStmt, 0);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if (nFileId <= INVALID_ID)
			{
				wxLogError("Invalid file id read from database [%d]", nFileId);
			}
			else
			{
				const std::vector<PEntity>& entities = pFile->getEntities();
				bRet = true;

				static const char szSelectEntity[]   = "SELECT id FROM entities WHERE id = ?;";
				static const char szInsertFileEntity[] =
					"INSERT INTO file_entities (file_id, entity_id) VALUES (?, ?);";

				for (int i = 0; i < (int)entities.size(); i++)
				{
					Entity* pCurrentEntity = entities.at(i);
					if (NULL == pCurrentEntity)
					{
						wxLogError("Entity is NULL at index [%d]!", i);
						bRet = false;
						continue;
					}

					const int nCurrentEntityId = static_cast<int>(pCurrentEntity->GetId());
					if (nCurrentEntityId <= INVALID_ID)
					{
						wxLogError("Invalid entity id at index [%d]!", i);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectEntity, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare entity lookup: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nCurrentEntityId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind entity id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}

					nSqlRet = sqlite3_step(pSqlStmt);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;

					if (nSqlRet != SQLITE_ROW)
					{
						wxLogError(
							"Entity (ID = %d) does not exist in database at index [%d]",
							nCurrentEntityId,
							i
						);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFileEntity, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare file_entities insert: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind file_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentEntityId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind entity_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}

					nSqlRet = sqlite3_step(pSqlStmt);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;

					if (SQLITE_DONE == nSqlRet)
					{
						wxLogInfo("Successfully added file's entity to database");
					}
					else if (SQLITE_CONSTRAINT == nSqlRet)
					{
						/* The (file_id, entity_id) row already exists (composite
						   primary key on file_entities). The link is already in
						   the desired state, so treat this as success rather than
						   an error. */
						wxLogInfo(
							"file_entities link (file_id=%d, entity_id=%d) already exists; skipping",
							nFileId,
							nCurrentEntityId
						);
					}
					else
					{
						wxLogError("Failed to add file's entity to database, error code = %d", nSqlRet);
						bRet = false;
					}
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}

	return bRet;
}

bool TagManager::SaveFileAttributesToDatabase(PFile pFile)
{
	AiThreadSafety::Lock guard;
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = TAGGING_DATABASE_FILEPATH;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else
	{
		const std::string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare sql statement: %d", nSqlRet);
		}
		else if (
			(nSqlRet = sqlite3_bind_text(
				pSqlStmt,
				1,
				sFilePath.c_str(),
				(int)sFilePath.length(),
				SQLITE_STATIC
			)) != SQLITE_OK
		)
		{
			wxLogError("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_ROW)
		{
			wxLogError(
				"The file does not exist in the database, you probably didn't mean to call this function. return code: [%d]",
				nSqlRet
			);
		}
		else
		{
			const int nFileId = sqlite3_column_int(pSqlStmt, 0);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if (nFileId <= INVALID_ID)
			{
				wxLogError("Invalid file id read from database [%d]", nFileId);
			}
			else
			{
				const std::vector<PAttr>& attrs = pFile->getAttributes();
				bRet                            = true;

				static const char szInsertFileAttr[] =
					"INSERT INTO file_attributes (file_id, attribute_id) VALUES (?, ?);";

				for (int i = 0; i < (int)attrs.size(); i++)
				{
					Attr* pCurrentAttr = attrs.at(i);
					if (NULL == pCurrentAttr)
					{
						wxLogError("Attribute is NULL at index [%d]!", i);
						bRet = false;
						continue;
					}

					/* Path is on `File` / `files.filepath` only, not as an attribute. */
					{
						PTag pNameTag = pCurrentAttr->getName();
						if (NULL != pNameTag && pNameTag->getName() == "filepath")
						{
							continue;
						}
					}

					/* SaveAttributeToDatabase is idempotent (reuse by name+values,
					   else INSERT), but skip it if this attribute and all of its tags
					   already have valid ids from a prior load or save. */
					{
						bool bNeedAttrSave = false;
						if (static_cast<int>(pCurrentAttr->GetId()) <= INVALID_ID)
						{
							bNeedAttrSave = true;
						}
						else
						{
							PTag pN = pCurrentAttr->getName();
							if (NULL == pN || static_cast<int>(pN->GetId()) <= INVALID_ID)
							{
								bNeedAttrSave = true;
							}
						}
						if (!bNeedAttrSave)
						{
							const std::vector<PTag>& rV = pCurrentAttr->getVals();
							for (size_t vi = 0; vi < rV.size(); vi++)
							{
								PTag pV = rV[vi];
								if (NULL != pV && static_cast<int>(pV->GetId()) <= INVALID_ID)
								{
									bNeedAttrSave = true;
									break;
								}
							}
						}
						if (bNeedAttrSave && !SaveAttributeToDatabase(pCurrentAttr))
						{
							wxLogError(
								"Could not persist attribute (and its tags) at index [%d] before file link.",
								i
							);
							bRet = false;
							continue;
						}
					}

					const int nCurrentAttrId = static_cast<int>(pCurrentAttr->GetId());
					if (nCurrentAttrId <= INVALID_ID)
					{
						wxLogError("Invalid attribute id at index [%d] after save.", i);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFileAttr, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare file_attributes insert: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind file_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentAttrId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind attribute_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}

					nSqlRet = sqlite3_step(pSqlStmt);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;

					if (SQLITE_DONE == nSqlRet)
					{
						wxLogInfo("Successfully added file's attribute to database");
					}
					else if (SQLITE_CONSTRAINT == nSqlRet)
					{
						/* The (file_id, attribute_id) row already exists
						   (composite primary key on file_attributes). The link
						   is already in the desired state, so treat this as
						   success rather than an error. */
						wxLogInfo(
							"file_attributes link (file_id=%d, attribute_id=%d) already exists; skipping",
							nFileId,
							nCurrentAttrId
						);
					}
					else
					{
						wxLogError("Failed to add file's attribute to database, error code = %d", nSqlRet);
						bRet = false;
					}
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}

	return bRet;
}

bool TagManager::DeleteFileFromDatabase(PFile pFile)
{
	AiThreadSafety::Lock guard;
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = TAGGING_DATABASE_FILEPATH;
	bool          bRet               = false;

	if (NULL == pFile)
	{
		wxLogError("DeleteFileFromDatabase: file pointer is NULL");
		return false;
	}

	const std::string sFilePath = pFile->GetFilePath();

	if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		wxLogError(
			"Failed to open database (%s): %d",
			szDatabaseFilePath,
			nSqlRet
		);
		return false;
	}

	nSqlRet = sqlite3_exec(pTagsDatabase, "BEGIN IMMEDIATE;", NULL, NULL, NULL);
	if (nSqlRet != SQLITE_OK)
	{
		wxLogError("BEGIN TRANSACTION failed: %d", nSqlRet);
		sqlite3_close(pTagsDatabase);
		return false;
	}

	static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";
	if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
	{
		wxLogError("Failed to prepare filepath lookup for delete: %d", nSqlRet);
		sqlite3_exec(pTagsDatabase, "ROLLBACK;", NULL, NULL, NULL);
		sqlite3_close(pTagsDatabase);
		return false;
	}
	if (
		(nSqlRet = sqlite3_bind_text(
			pSqlStmt,
			1,
			sFilePath.c_str(),
			(int)sFilePath.length(),
			SQLITE_STATIC
		)) != SQLITE_OK
	)
	{
		wxLogError("Failed to bind filepath for delete: %d", nSqlRet);
		sqlite3_finalize(pSqlStmt);
		sqlite3_exec(pTagsDatabase, "ROLLBACK;", NULL, NULL, NULL);
		sqlite3_close(pTagsDatabase);
		return false;
	}

	nSqlRet = sqlite3_step(pSqlStmt);
	if (nSqlRet != SQLITE_ROW)
	{
		sqlite3_finalize(pSqlStmt);
		pSqlStmt = NULL;
		sqlite3_exec(pTagsDatabase, "COMMIT;", NULL, NULL, NULL);
		sqlite3_close(pTagsDatabase);
		return true;
	}

	const int nFileId = sqlite3_column_int(pSqlStmt, 0);
	sqlite3_finalize(pSqlStmt);
	pSqlStmt = NULL;

	if (nFileId <= INVALID_ID)
	{
		sqlite3_exec(pTagsDatabase, "ROLLBACK;", NULL, NULL, NULL);
		sqlite3_close(pTagsDatabase);
		return false;
	}

	static const char* const kDeleteStmts[] = {
		"DELETE FROM file_tags WHERE file_id = ?;",
		"DELETE FROM file_attributes WHERE file_id = ?;",
		"DELETE FROM file_entities WHERE file_id = ?;",
		"DELETE FROM files WHERE id = ?;"
	};

	bRet = true;
	for (size_t i = 0; i < sizeof(kDeleteStmts) / sizeof(kDeleteStmts[0]); i++)
	{
		if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, kDeleteStmts[i], -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("DeleteFileFromDatabase: prepare failed (%zu): %d", i, nSqlRet);
			bRet = false;
			break;
		}
		if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
		{
			wxLogError("DeleteFileFromDatabase: bind failed (%zu): %d", i, nSqlRet);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
			bRet = false;
			break;
		}
		nSqlRet = sqlite3_step(pSqlStmt);
		sqlite3_finalize(pSqlStmt);
		pSqlStmt = NULL;
		if (nSqlRet != SQLITE_DONE)
		{
			wxLogError("DeleteFileFromDatabase: step failed (%zu): %d", i, nSqlRet);
			bRet = false;
			break;
		}
	}

	if (bRet)
	{
		sqlite3_exec(pTagsDatabase, "COMMIT;", NULL, NULL, NULL);
	}
	else
	{
		sqlite3_exec(pTagsDatabase, "ROLLBACK;", NULL, NULL, NULL);
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}

	sqlite3_close(pTagsDatabase);

	return bRet;
}

bool TagManager::RemoveFileTagFromDatabase(PFile pFile, PTag pTag)
{
	AiThreadSafety::Lock guard;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = TAGGING_DATABASE_FILEPATH;
	bool          bRet                 = false;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else if (NULL == pTag)
	{
		wxLogError("Incoming tag is NULL!");
	}
	else
	{
		const int nFileId = static_cast<int>(pFile->GetId());
		const int nTagId  = static_cast<int>(pTag->GetId());
		if (nFileId <= INVALID_ID || nTagId <= INVALID_ID)
		{
			/* No persisted ids — no junction row to delete. */
			return true;
		}

		static const char szDeleteFileTag[] =
			"DELETE FROM file_tags WHERE file_id = ? AND tag_id = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szDeleteFileTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare file_tags delete: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
		{
			wxLogError("Failed to bind file_id: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nTagId)) != SQLITE_OK)
		{
			wxLogError("Failed to bind tag_id: %d", nSqlRet);
		}
		else
		{
			nSqlRet = sqlite3_step(pSqlStmt);
			if (nSqlRet != SQLITE_DONE)
			{
				wxLogError("file_tags delete failed, error code = %d", nSqlRet);
			}
			else
			{
				wxLogInfo("Removed file_tags link (file_id=%d, tag_id=%d)", nFileId, nTagId);
				bRet = true;
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}

		if (NULL != pTagsDatabase)
		{
			sqlite3_close(pTagsDatabase);
			pTagsDatabase = NULL;
		}
	}

	return bRet;
}

bool TagManager::RemoveFileAttributeFromDatabase(PFile pFile, PAttr pAttr)
{
	AiThreadSafety::Lock guard;
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = TAGGING_DATABASE_FILEPATH;
	bool          bRet               = false;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else if (NULL == pAttr)
	{
		wxLogError("Incoming attribute is NULL!");
	}
	else
	{
		const int nFileId = static_cast<int>(pFile->GetId());
		const int nAttrId = static_cast<int>(pAttr->GetId());
		if (nFileId <= INVALID_ID || nAttrId <= INVALID_ID)
		{
			/* No persisted ids — no junction row to delete. */
			return true;
		}

		static const char szDeleteFileAttr[] =
			"DELETE FROM file_attributes WHERE file_id = ? AND attribute_id = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szDeleteFileAttr, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare file_attributes delete: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
		{
			wxLogError("Failed to bind file_id: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nAttrId)) != SQLITE_OK)
		{
			wxLogError("Failed to bind attribute_id: %d", nSqlRet);
		}
		else
		{
			nSqlRet = sqlite3_step(pSqlStmt);
			if (nSqlRet != SQLITE_DONE)
			{
				wxLogError("file_attributes delete failed, error code = %d", nSqlRet);
			}
			else
			{
				wxLogInfo("Removed file_attributes link (file_id=%d, attribute_id=%d)", nFileId, nAttrId);
				bRet = true;
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}

		if (NULL != pTagsDatabase)
		{
			sqlite3_close(pTagsDatabase);
			pTagsDatabase = NULL;
		}
	}

	return bRet;
}

bool TagManager::RemoveFileEntityFromDatabase(PFile pFile, PEntity pEntity)
{
	AiThreadSafety::Lock guard;
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = TAGGING_DATABASE_FILEPATH;
	bool          bRet               = false;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else if (NULL == pEntity)
	{
		wxLogError("Incoming entity is NULL!");
	}
	else
	{
		const int nFileId   = static_cast<int>(pFile->GetId());
		const int nEntityId = static_cast<int>(pEntity->GetId());
		if (nFileId <= INVALID_ID || nEntityId <= INVALID_ID)
		{
			/* No persisted ids — no junction row to delete. */
			return true;
		}

		static const char szDeleteFileEntity[] =
			"DELETE FROM file_entities WHERE file_id = ? AND entity_id = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szDeleteFileEntity, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare file_entities delete: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
		{
			wxLogError("Failed to bind file_id: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nEntityId)) != SQLITE_OK)
		{
			wxLogError("Failed to bind entity_id: %d", nSqlRet);
		}
		else
		{
			nSqlRet = sqlite3_step(pSqlStmt);
			if (nSqlRet != SQLITE_DONE)
			{
				wxLogError("file_entities delete failed, error code = %d", nSqlRet);
			}
			else
			{
				wxLogInfo("Removed file_entities link (file_id=%d, entity_id=%d)", nFileId, nEntityId);
				bRet = true;
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}

		if (NULL != pTagsDatabase)
		{
			sqlite3_close(pTagsDatabase);
			pTagsDatabase = NULL;
		}
	}

	return bRet;
}

bool TagManager::SaveFileTagsToDatabase(PFile pFile)
{
	AiThreadSafety::Lock guard;
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = TAGGING_DATABASE_FILEPATH;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else
	{
		const std::string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare file lookup: %d", nSqlRet);
		}
		else if (
			(nSqlRet = sqlite3_bind_text(
				pSqlStmt,
				1,
				sFilePath.c_str(),
				(int)sFilePath.length(),
				SQLITE_STATIC
			)) != SQLITE_OK
		)
		{
			wxLogError("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_ROW)
		{
			wxLogError(
				"File does not exist in database; save the file row first. Error code = %d",
				nSqlRet
			);
		}
		else
		{
			const int nFileId = sqlite3_column_int(pSqlStmt, 0);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if (nFileId <= INVALID_ID)
			{
				wxLogError("Invalid file id read from database [%d]", nFileId);
			}
			else
			{
				wxLogInfo("Attempting to add all tags for file [%s] to database", sFilePath);

				const std::vector<PTag>& tags = pFile->getTags();
				bRet                          = true;

				static const char szSelectTag[]    = "SELECT id FROM tags WHERE id = ?;";
				static const char szInsertFileTag[] =
					"INSERT INTO file_tags (file_id, tag_id) VALUES (?, ?);";

				for (int i = 0; i < (int)tags.size(); i++)
				{
					Tag* pCurrentTag = tags.at(i);
					if (NULL == pCurrentTag)
					{
						wxLogError("%s: Tag is NULL at index [%d]!", __FUNCTION__, i);
						bRet = false;
						continue;
					}

					const int nCurrentTagId = static_cast<int>(pCurrentTag->GetId());
					if (nCurrentTagId <= INVALID_ID)
					{
						wxLogError(
							"%s: tag id invalid at index [%d] (persist tags first).",
							__FUNCTION__,
							i
						);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare tag lookup: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nCurrentTagId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind tag id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}

					nSqlRet = sqlite3_step(pSqlStmt);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;

					if (nSqlRet != SQLITE_ROW)
					{
						wxLogError(
							"Tag (ID = %d) does not exist in database at index [%d]",
							nCurrentTagId,
							i
						);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFileTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare file_tags insert: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind file_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentTagId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind tag_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}

					nSqlRet = sqlite3_step(pSqlStmt);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;

					if (SQLITE_DONE == nSqlRet)
					{
						wxLogInfo("Successfully added file's tag to database");
					}
					else if (SQLITE_CONSTRAINT == nSqlRet)
					{
						/* The (file_id, tag_id) row already exists (composite
						   primary key on file_tags). The link is already in the
						   desired state, so treat this as success rather than an
						   error. */
						wxLogInfo(
							"file_tags link (file_id=%d, tag_id=%d) already exists; skipping",
							nFileId,
							nCurrentTagId
						);
					}
					else
					{
						wxLogError("Failed to add file's tag to database, error code = %d", nSqlRet);
						bRet = false;
					}
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}

	return bRet;
}

bool TagManager::SaveFileToDatabase(PFile pFile)
{
	AiThreadSafety::Lock guard;
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = TAGGING_DATABASE_FILEPATH;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else
	{
		const std::string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		wxLogDebug("Attempting to add file [%s] to database", sFilePath);

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare file lookup: %d", nSqlRet);
		}
		else if (
			(nSqlRet = sqlite3_bind_text(
				pSqlStmt,
				1,
				sFilePath.c_str(),
				(int)sFilePath.length(),
				SQLITE_STATIC
			)) != SQLITE_OK
		)
		{
			wxLogError("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) == SQLITE_ROW)
		{
			const int nFileId = sqlite3_column_int(pSqlStmt, 0);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if (nFileId > INVALID_ID)
			{
				pFile->SetId(static_cast<ENTITY_ID_T>(nFileId));
				ReindexFile(pFile);
			}
			bRet = true;
		}
		else if (nSqlRet == SQLITE_DONE)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			static const char szInsertFile[] = "INSERT INTO files (filepath) VALUES (?);";

			if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
			{
				wxLogError("Failed to prepare file insert: %d", nSqlRet);
			}
			else if (
				(nSqlRet = sqlite3_bind_text(
					pSqlStmt,
					1,
					sFilePath.c_str(),
					(int)sFilePath.length(),
					SQLITE_STATIC
				)) != SQLITE_OK
			)
			{
				wxLogError("Failed to bind filepath for insert: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
			{
				wxLogError("Failed to add file to database, error code = %d", nSqlRet);
			}
			else
			{
				wxLogInfo("Successfully added file to database");
				pFile->SetId(static_cast<ENTITY_ID_T>(sqlite3_last_insert_rowid(pTagsDatabase)));
				ReindexFile(pFile);

				const bool bTags  = SaveFileTagsToDatabase(pFile);
				const bool bAttrs = SaveFileAttributesToDatabase(pFile);
				const bool bEnts  = SaveFileEntitiesToDatabase(pFile);
				bRet = bTags && bAttrs && bEnts;
				if (!bRet)
				{
					wxLogError(
						"File row was inserted but one or more of tags / attributes / entities link saves failed."
					);
				}
			}

			if (NULL != pSqlStmt)
			{
				sqlite3_finalize(pSqlStmt);
				pSqlStmt = NULL;
			}
		}
		else
		{
			wxLogError("File lookup failed: %d", nSqlRet);
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}

	return bRet;
}

/* ------------------------------------------------------------------------- */
/* User-intent mutations (persist + HistoryManager).                        */
/* ------------------------------------------------------------------------- */

bool TagManager::AddTagToFile(PFile pFile, PTag pTag)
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
				bOk = true;
			}
		}
	}

	return bOk;
}

bool TagManager::RemoveTagFromFile(PFile pFile, PTag pTag)
{
	AiThreadSafety::Lock guard;
	if (NULL == pFile || NULL == pTag)
	{
		return false;
	}
	pFile->removeTag(pTag);
	if (!RemoveFileTagFromDatabase(pFile, pTag))
	{
		return false;
	}
	HistoryManager::instance().RecordTagRemovedFromFile(pFile, pTag);
	return true;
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
	int      nSqlRet            = SQLITE_ERROR;
	sqlite3* pTagsDatabase      = NULL;
	const char* szDatabaseFilePath = TAGGING_DATABASE_FILEPATH;

	if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		wxLogError(
			"Failed to open database (%s): %d",
			szDatabaseFilePath,
			nSqlRet
		);
		return false;
	}

	nSqlRet = sqlite3_exec(pTagsDatabase, "BEGIN IMMEDIATE;", NULL, NULL, NULL);
	if (nSqlRet != SQLITE_OK)
	{
		wxLogError("DeleteAllFromDatabase: BEGIN TRANSACTION failed: %d", nSqlRet);
		sqlite3_close(pTagsDatabase);
		return false;
	}

	static const char* const aDeleteSql[] = {
		"DELETE FROM file_tags;",
		"DELETE FROM file_attributes;",
		"DELETE FROM file_entities;",
		"DELETE FROM entity_tags;",
		"DELETE FROM entity_attributes;",
		"DELETE FROM entity_sub_entities;",
		"DELETE FROM attribute_values;",
		"DELETE FROM files;",
		"DELETE FROM attributes;",
		"DELETE FROM entities;",
		"DELETE FROM tags;",
		"DELETE FROM sqlite_sequence;",
	};

	bool bOk = true;
	for (size_t i = 0; i < sizeof(aDeleteSql) / sizeof(aDeleteSql[0]); ++i)
	{
		char* pszErr = NULL;
		nSqlRet = sqlite3_exec(pTagsDatabase, aDeleteSql[i], NULL, NULL, &pszErr);
		if (nSqlRet != SQLITE_OK)
		{
			wxLogError(
				"DeleteAllFromDatabase: statement failed (%s): %s",
				aDeleteSql[i],
				(NULL != pszErr) ? pszErr : "unknown error"
			);
			if (NULL != pszErr)
			{
				sqlite3_free(pszErr);
			}
			bOk = false;
			break;
		}
	}

	if (bOk)
	{
		nSqlRet = sqlite3_exec(pTagsDatabase, "COMMIT;", NULL, NULL, NULL);
		if (nSqlRet != SQLITE_OK)
		{
			wxLogError("DeleteAllFromDatabase: COMMIT failed: %d", nSqlRet);
			bOk = false;
		}
	}
	else
	{
		sqlite3_exec(pTagsDatabase, "ROLLBACK;", NULL, NULL, NULL);
	}

	sqlite3_close(pTagsDatabase);

	if (bOk)
	{
		clear();
		HistoryManager::instance().Clear();
		CAiManager::instance().ClearPendingQueue();
		CAiManager::instance().Feedback().ClearAll();
	}
	return bOk;
}

void TagManager::ReconcileTagsFromDatabase()
{
	AiThreadSafety::Lock guard;
	sqlite3*      pDatabase = NULL;
	sqlite3_stmt* pStmt     = NULL;
	int           nRet      = SQLITE_ERROR;

	if (sqlite3_open(TAGGING_DATABASE_FILEPATH, &pDatabase) != SQLITE_OK)
	{
		return;
	}

	static const char szSelect[] = "SELECT id, val FROM tags;";
	if ((nRet = sqlite3_prepare_v2(pDatabase, szSelect, -1, &pStmt, NULL)) != SQLITE_OK)
	{
		sqlite3_close(pDatabase);
		return;
	}

	while (sqlite3_step(pStmt) == SQLITE_ROW)
	{
		const ENTITY_ID_T nTagId =
			static_cast<ENTITY_ID_T>(sqlite3_column_int(pStmt, 0));
		const unsigned char* pszName = sqlite3_column_text(pStmt, 1);
		if (nTagId <= INVALID_ID || NULL == pszName)
		{
			continue;
		}
		if (NULL != getTagById(nTagId))
		{
			continue;
		}

		PTag pTag = new Tag(nTagId, pszName);
		m_tags.push_back(pTag);
		InvalidateTagNameIndex();
		ReindexTag(pTag);
	}

	sqlite3_finalize(pStmt);
	sqlite3_close(pDatabase);
}
