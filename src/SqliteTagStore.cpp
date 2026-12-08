#include "SqliteTagStore.h"

#include "AttributeDbIdentity.h"
#include "CatalogSchema.h"
#include "TemporalAnnotation.h"
#include "TagStorePath.h"
#include "Top.h"

#include <wx/config.h>
#include <wx/fileconf.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>

#include <cstdlib>

#include "sqlite3.h"

#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>
#include "logging/Logging.h"

namespace {

const wxChar* const kCatalogSettingsConfigPath  = wxT("settings.ini");
const wxChar* const kCatalogSettingsConfigGroup = wxT("Catalog");
const wxChar* const kCatalogSettingsDatabaseKey = wxT("DatabasePath");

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

#define SQL_BUFFER_SIZE                     128

} // namespace

namespace {

std::string ReadSavedCatalogDatabasePath()
{
	std::string sPath;
	wxFileConfig config(
		wxEmptyString,
		wxEmptyString,
		kCatalogSettingsConfigPath,
		wxEmptyString,
		wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(kCatalogSettingsConfigGroup);
	wxString sSaved;
	if (config.Read(kCatalogSettingsDatabaseKey, &sSaved) && !sSaved.empty())
	{
		sPath = sSaved.ToStdString();
	}
	return sPath;
}

} // namespace

CSqliteTagStore::CSqliteTagStore()
{
	const std::string sSaved = ReadSavedCatalogDatabasePath();
	wxFileName        fnExe(wxStandardPaths::Get().GetExecutablePath());
	const std::string sExeDir = fnExe.GetPath().ToStdString();
	m_sDatabasePath = ResolveTagStoreDatabasePath(
		sSaved.empty() ? NULL : sSaved.c_str(),
		sExeDir.c_str(),
		std::getenv(TAG_STORE_PATH_ENV_VAR));
}

CSqliteTagStore::CSqliteTagStore(const char* pszDatabasePath)
	: m_sDatabasePath(
		ResolveTagStoreDatabasePath(pszDatabasePath, NULL, NULL))
{
}

const char* CSqliteTagStore::DatabasePath() const
{
	return m_sDatabasePath.c_str();
}

void CSqliteTagStore::SetDatabasePath(const char* pszPath)
{
	if (NULL != pszPath && '\0' != pszPath[0])
	{
		m_sDatabasePath = pszPath;
		PersistDatabasePathToSettings();
	}
}

void CSqliteTagStore::PersistDatabasePathToSettings() const
{
	wxFileConfig config(
		wxEmptyString,
		wxEmptyString,
		kCatalogSettingsConfigPath,
		wxEmptyString,
		wxCONFIG_USE_LOCAL_FILE);
	config.SetPath(kCatalogSettingsConfigGroup);
	config.Write(
		kCatalogSettingsDatabaseKey,
		wxString::FromUTF8(m_sDatabasePath.c_str()));
	config.Flush();
}

namespace {

typedef std::vector<std::pair<int, std::string>> FilePathRepairs;

/* Catalog paths are stored as UTF-8. Older builds stored the locale (ANSI)
   encoding, which decodes as empty UTF-8 for non-ASCII names; convert those
   back through the same locale converter so they can be rewritten. */
std::string StoredFilePathToUtf8(const char* pszStored, bool& rbConverted)
{
	std::string sPath = (NULL != pszStored) ? pszStored : "";
	rbConverted = false;
	if (!sPath.empty() && wxString::FromUTF8(sPath.c_str()).empty())
	{
		const wxString sDecoded(sPath.c_str(), wxConvLibc);
		if (!sDecoded.empty())
		{
			sPath = sDecoded.ToStdString(wxConvUTF8);
			rbConverted = true;
		}
	}
	return sPath;
}

void RewriteRepairedFilePaths(sqlite3* pDatabase, const FilePathRepairs& rRepairs)
{
	static const char szUpdate[] = "UPDATE files SET filepath = ? WHERE id = ?;";
	for (size_t i = 0; i < rRepairs.size(); ++i)
	{
		sqlite3_stmt* pUpdate = NULL;
		if (sqlite3_prepare_v2(pDatabase, szUpdate, SQLITE_PREPARE_FLAGS_NONE, &pUpdate, NULL) != SQLITE_OK)
		{
			LOGERR("Failed to prepare filepath repair for file id [%d]", rRepairs[i].first);
		}
		else
		{
			sqlite3_bind_text(pUpdate, 1, rRepairs[i].second.c_str(), -1, SQLITE_TRANSIENT);
			sqlite3_bind_int(pUpdate, 2, rRepairs[i].first);
			if (sqlite3_step(pUpdate) != SQLITE_DONE)
			{
				LOGERR("Failed to rewrite filepath as UTF-8 for file id [%d]", rRepairs[i].first);
			}
			else
			{
				LOGWARN("Rewrote locale-encoded filepath as UTF-8 for file id [%d]", rRepairs[i].first);
			}
		}
		if (NULL != pUpdate)
		{
			sqlite3_finalize(pUpdate);
		}
	}
}

template<typename T>
void BuildIdMap(const std::vector<T*>& rItems, std::unordered_map<ENTITY_ID_T, T*>& rMap)
{
	rMap.clear();
	for (size_t i = 0; i < rItems.size(); ++i)
	{
		T* pItem = rItems[i];
		if (NULL != pItem)
		{
			rMap[pItem->GetId()] = pItem;
		}
	}
}

} // namespace

void CSqliteTagStore::LoadAll(CTagStoreData& rData)
{
	sqlite3* pDatabase = NULL;
	if (sqlite3_open(DatabasePath(), &pDatabase) != SQLITE_OK)
	{
		LOGERR("LoadAll: failed to open database file (%s)", DatabasePath());
	}
	else if (!CatalogSchema::EnsureCatalogSchema(pDatabase))
	{
		LOGERR("LoadAll: EnsureCatalogSchema failed for (%s)", DatabasePath());
	}
	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}

	LoadAllTags(rData.Tags());
	LoadAllAttributes(rData.Attributes(), rData.Tags());
	LoadAllEntities(rData.Entities(), rData.Tags(), rData.Attributes());
	LoadAllFiles(rData.Files(), rData.Tags(), rData.Attributes(), rData.Entities());
}

void CSqliteTagStore::LoadAllTags(std::vector<PTag>& rTags)
{
	sqlite3*      pDatabase            = NULL;
	sqlite3_stmt* pSelectTagsStatement = NULL;
	int           nRet                 = RET_OK;
	char          szSqlSelectAllTags[SQL_BUFFER_SIZE] = { "\0" };

	snprintf(
		szSqlSelectAllTags,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllTags),
		"SELECT id, val FROM tags;"
	);

	if (sqlite3_open(DatabasePath(), &pDatabase) != SQLITE_OK)
	{
		LOGERR("Failed to open database file (%s)", DatabasePath());
	}
	else if ((nRet = sqlite3_prepare_v2(
				 pDatabase,
				 szSqlSelectAllTags,
				 SQLITE_PREPARE_FLAGS_NONE,
				 &pSelectTagsStatement,
				 NULL)) != SQLITE_OK)
	{
		LOGERR("Failed to prepare sql statement for tags: %d", nRet);
	}
	else
	{
		while (sqlite3_step(pSelectTagsStatement) == SQLITE_ROW)
		{
			const int nTagId = sqlite3_column_int(pSelectTagsStatement, SQL_TABLE_TAGS_ID_COL_IDX);
			const unsigned char* pszTagName = sqlite3_column_text(
				pSelectTagsStatement,
				SQL_TABLE_TAGS_NAME_COL_IDX);

			if ((nTagId >= 0) && (pszTagName != NULL))
			{
				rTags.push_back(new Tag(nTagId, pszTagName));
			}
		}

		sqlite3_finalize(pSelectTagsStatement);
		pSelectTagsStatement = NULL;
	}

	if (NULL != pSelectTagsStatement)
	{
		sqlite3_finalize(pSelectTagsStatement);
	}
	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}
}

void CSqliteTagStore::LoadAllAttributes(
	std::vector<PAttr>&      rAttributes,
	const std::vector<PTag>& rTags)
{
	sqlite3*      pDatabase             = NULL;
	sqlite3_stmt* pSelectAttrsStatement = NULL;
	int           nRet                  = RET_OK;
	char          szSqlSelectAllAttrs[SQL_BUFFER_SIZE] = { "\0" };
	std::unordered_map<ENTITY_ID_T, PTag> tagById;

	BuildIdMap(rTags, tagById);

	snprintf(
		szSqlSelectAllAttrs,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllAttrs),
		"SELECT id, name_tag_id FROM attributes;"
	);

	if (sqlite3_open(DatabasePath(), &pDatabase) != SQLITE_OK)
	{
		LOGERR("Failed to open database file (%s)", DatabasePath());
	}
	else if (!CatalogSchema::EnsureCatalogSchema(pDatabase))
	{
		LOGERR("LoadAllAttributes: EnsureCatalogSchema failed for (%s)", DatabasePath());
	}
	else if ((nRet = sqlite3_prepare_v2(
				 pDatabase,
				 szSqlSelectAllAttrs,
				 SQLITE_PREPARE_FLAGS_NONE,
				 &pSelectAttrsStatement,
				 NULL)) != SQLITE_OK)
	{
		LOGERR(
			"Failed to prepare sql statement for attributes: %d (%s)",
			nRet,
			sqlite3_errmsg(pDatabase));
	}
	else
	{
		while (sqlite3_step(pSelectAttrsStatement) == SQLITE_ROW)
		{
			const int nAttrId    = sqlite3_column_int(pSelectAttrsStatement, SQL_TABLE_ATTRIBUTES_ID_COL_IDX);
			const int nNameTagId = sqlite3_column_int(pSelectAttrsStatement, SQL_TABLE_ATTRIBUTES_NAME_TAG_ID_COL_IDX);
			bool      bValidAttr = true;
			Attr*     pAttr      = NULL;
			sqlite3_stmt* pAttrVals = NULL;

			if (nAttrId < 0)
			{
				LOGERR("ID returned for attribute [%d] was negative!", nAttrId);
			}
			else if (nNameTagId < 0)
			{
				LOGERR("ID returned for name_tag_id [%d] was negative!", nNameTagId);
			}
			else
			{
				std::unordered_map<ENTITY_ID_T, PTag>::iterator itName =
					tagById.find(static_cast<ENTITY_ID_T>(nNameTagId));
				Tag* pNameTag = (itName != tagById.end()) ? itName->second : NULL;
				if (NULL == pNameTag)
				{
					LOGERR("Failed to find Tag object for name_tag_id %d", nNameTagId);
				}
				else
				{
					pAttr = new Attr();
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
						LOGERR("Failed to prepare sql statement: %d", nRet);
						bValidAttr = false;
					}
					else
					{
						while (sqlite3_step(pAttrVals) == SQLITE_ROW)
						{
							const int nValueTagId = sqlite3_column_int(pAttrVals, 0);

							if (nValueTagId < 0)
							{
								LOGERR("ID returned for value_tag_id [%d] was negative!", nValueTagId);
								bValidAttr = false;
							}
							else
							{
								std::unordered_map<ENTITY_ID_T, PTag>::iterator itVal =
									tagById.find(static_cast<ENTITY_ID_T>(nValueTagId));
								Tag* pValueTag = (itVal != tagById.end()) ? itVal->second : NULL;
								if (NULL == pValueTag)
								{
									LOGERR("Failed to find Tag object for value_tag_id %d", nValueTagId);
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
					}

					if (!bValidAttr)
					{
						delete pAttr;
						pAttr = NULL;
					}
					else
					{
						rAttributes.push_back(pAttr);
					}
				}
			}

			if (NULL != pAttrVals)
			{
				sqlite3_finalize(pAttrVals);
			}
		}

		sqlite3_finalize(pSelectAttrsStatement);
		pSelectAttrsStatement = NULL;
	}

	if (NULL != pSelectAttrsStatement)
	{
		sqlite3_finalize(pSelectAttrsStatement);
	}
	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}
}

void CSqliteTagStore::LoadAllEntities(
	std::vector<PEntity>&     rEntities,
	const std::vector<PTag>&  rTags,
	const std::vector<PAttr>& rAttributes)
{
	sqlite3*      pDatabase                = NULL;
	sqlite3_stmt* pSelectEntitiesStatement = NULL;
	int           nRet                     = RET_OK;
	char          szSqlSelectAllEntities[SQL_BUFFER_SIZE] = { "\0" };
	std::unordered_map<ENTITY_ID_T, PTag>  tagById;
	std::unordered_map<ENTITY_ID_T, PAttr> attrById;

	BuildIdMap(rTags, tagById);
	BuildIdMap(rAttributes, attrById);

	snprintf(
		szSqlSelectAllEntities,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
		"SELECT id FROM entities;"
	);

	if (sqlite3_open(DatabasePath(), &pDatabase) != SQLITE_OK)
	{
		LOGERR("Failed to open database file (%s)", DatabasePath());
	}
	else if ((nRet = sqlite3_prepare_v2(
				 pDatabase,
				 szSqlSelectAllEntities,
				 SQLITE_PREPARE_FLAGS_NONE,
				 &pSelectEntitiesStatement,
				 NULL)) != SQLITE_OK)
	{
		LOGERR("Failed to prepare sql statement for entities: %d", nRet);
	}
	else
	{
		while (sqlite3_step(pSelectEntitiesStatement) == SQLITE_ROW)
		{
			const int nEntityId = sqlite3_column_int(pSelectEntitiesStatement, SQL_TABLE_ENTITIES_ID_COL_IDX);
			bool      bValidEntity = true;
			Entity*   pEntity      = NULL;
			sqlite3_stmt* pEntityTags  = NULL;
			sqlite3_stmt* pEntityAttrs = NULL;

			if (nEntityId < 0)
			{
				LOGERR("ID returned for entity [%d] was negative!", nEntityId);
			}
			else
			{
				pEntity = new Entity();
				pEntity->SetId(nEntityId);

				snprintf(
					szSqlSelectAllEntities,
					ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
					"SELECT tag_id FROM entity_tags WHERE entity_id = %d;",
					nEntityId
				);

				if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, -1, &pEntityTags, NULL)) != SQLITE_OK)
				{
					LOGERR("Failed to prepare sql statement: %d", nRet);
					bValidEntity = false;
				}
				else
				{
					while (sqlite3_step(pEntityTags) == SQLITE_ROW)
					{
						const int nTagId = sqlite3_column_int(pEntityTags, 0);

						if (nTagId < 0)
						{
							LOGERR("ID returned for tag [%d] was negative!", nTagId);
							bValidEntity = false;
						}
						else
						{
							std::unordered_map<ENTITY_ID_T, PTag>::iterator itTag =
								tagById.find(static_cast<ENTITY_ID_T>(nTagId));
							Tag* pEntityTag = (itTag != tagById.end()) ? itTag->second : NULL;
							if (NULL == pEntityTag)
							{
								LOGERR("getTagById() returned NULL unexpectedly for ID [%d]!", nTagId);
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
						LOGERR("Failed to prepare sql statement: %d", nRet);
						bValidEntity = false;
					}
					else
					{
						while (sqlite3_step(pEntityAttrs) == SQLITE_ROW)
						{
							const int nAttrId = sqlite3_column_int(pEntityAttrs, 0);

							if (nAttrId < 0)
							{
								LOGERR("ID returned for attribute [%d] was negative!", nAttrId);
								bValidEntity = false;
							}
							else
							{
								std::unordered_map<ENTITY_ID_T, PAttr>::iterator itAttr =
									attrById.find(static_cast<ENTITY_ID_T>(nAttrId));
								Attr* pEntityAttr = (itAttr != attrById.end()) ? itAttr->second : NULL;
								if (NULL == pEntityAttr)
								{
									LOGERR("getAttributeById() returned NULL unexpectedly for ID [%d]!", nAttrId);
									bValidEntity = false;
								}
								else
								{
									pEntity->AddAttribute(pEntityAttr);
								}
							}
						}

						sqlite3_finalize(pEntityAttrs);
						pEntityAttrs = NULL;
					}
				}

				if (!bValidEntity)
				{
					delete pEntity;
					pEntity = NULL;
				}
				else
				{
					rEntities.push_back(pEntity);
				}
			}

			if (NULL != pEntityTags)
			{
				sqlite3_finalize(pEntityTags);
			}
			if (NULL != pEntityAttrs)
			{
				sqlite3_finalize(pEntityAttrs);
			}
		}

		sqlite3_finalize(pSelectEntitiesStatement);
		pSelectEntitiesStatement = NULL;

		/* Wire sub-entities after every entity exists so cross-references resolve. */
		snprintf(
			szSqlSelectAllEntities,
			ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
			"SELECT id FROM entities;"
		);

		if ((nRet = sqlite3_prepare_v2(
				 pDatabase,
				 szSqlSelectAllEntities,
				 SQLITE_PREPARE_FLAGS_NONE,
				 &pSelectEntitiesStatement,
				 NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare sql statement: %d", nRet);
		}
		else
		{
			std::unordered_map<ENTITY_ID_T, PEntity> entityById;
			BuildIdMap(rEntities, entityById);

			while (sqlite3_step(pSelectEntitiesStatement) == SQLITE_ROW)
			{
				const int nEntityId = sqlite3_column_int(pSelectEntitiesStatement, SQL_TABLE_ENTITIES_ID_COL_IDX);
				std::unordered_map<ENTITY_ID_T, PEntity>::iterator itEntity =
					entityById.find(static_cast<ENTITY_ID_T>(nEntityId));
				Entity* pEntity = (itEntity != entityById.end()) ? itEntity->second : NULL;
				sqlite3_stmt* pEntitySubEntities = NULL;

				if (NULL == pEntity)
				{
					LOGERR("getEntityById() returned NULL unexpectedly for ID [%d]!", nEntityId);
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
						LOGERR("Failed to prepare sql statement: %d", nRet);
					}
					else
					{
						while (sqlite3_step(pEntitySubEntities) == SQLITE_ROW)
						{
							const int nSubEntityId = sqlite3_column_int(pEntitySubEntities, 0);
							std::unordered_map<ENTITY_ID_T, PEntity>::iterator itSub =
								entityById.find(static_cast<ENTITY_ID_T>(nSubEntityId));
							Entity* pSubEntity = (itSub != entityById.end()) ? itSub->second : NULL;
							if (NULL == pSubEntity)
							{
								LOGERR("getEntityById() returned NULL unexpectedly for ID [%d]!", nSubEntityId);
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

				if (NULL != pEntitySubEntities)
				{
					sqlite3_finalize(pEntitySubEntities);
				}
			}

			sqlite3_finalize(pSelectEntitiesStatement);
			pSelectEntitiesStatement = NULL;
		}
	}

	if (NULL != pSelectEntitiesStatement)
	{
		sqlite3_finalize(pSelectEntitiesStatement);
	}
	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}
}

void CSqliteTagStore::LoadAllFiles(
	std::vector<PFile>&         rFiles,
	const std::vector<PTag>&    rTags,
	const std::vector<PAttr>&   rAttributes,
	const std::vector<PEntity>& rEntities)
{
	sqlite3*      pDatabase            = NULL;
	sqlite3_stmt* pSelecFilesStatement = NULL;
	int           nRet                 = RET_OK;
	char          szSqlSelectAllFiles[SQL_BUFFER_SIZE] = { "\0" };
	std::unordered_map<ENTITY_ID_T, PTag>    tagById;
	std::unordered_map<ENTITY_ID_T, PAttr>   attrById;
	std::unordered_map<ENTITY_ID_T, PEntity> entityById;
	FilePathRepairs                          pathRepairs;

	BuildIdMap(rTags, tagById);
	BuildIdMap(rAttributes, attrById);
	BuildIdMap(rEntities, entityById);

	snprintf(
		szSqlSelectAllFiles,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllFiles),
		"SELECT id, filepath FROM files;"
	);

	if (sqlite3_open(DatabasePath(), &pDatabase) != SQLITE_OK)
	{
		LOGERR("Failed to open database file (%s)", DatabasePath());
	}
	else if ((nRet = sqlite3_prepare_v2(
				 pDatabase,
				 szSqlSelectAllFiles,
				 SQLITE_PREPARE_FLAGS_NONE,
				 &pSelecFilesStatement,
				 NULL)) != SQLITE_OK)
	{
		LOGERR("Failed to prepare sql statement for files: %d", nRet);
	}
	else
	{
		while (sqlite3_step(pSelecFilesStatement) == SQLITE_ROW)
		{
			const int nFileId = sqlite3_column_int(pSelecFilesStatement, SQL_TABLE_FILES_ID_COL_IDX);
			const unsigned char* pszFilePath = sqlite3_column_text(
				pSelecFilesStatement,
				SQL_TABLE_FILES_FILEPATH_COL_IDX
			);
			bool  bValidFile = true;
			File* pFile      = NULL;
			sqlite3_stmt* pFileTags     = NULL;
			sqlite3_stmt* pFileAttrs    = NULL;
			sqlite3_stmt* pFileEntities = NULL;

			if (nFileId < 0)
			{
				LOGERR("ID returned for file [%d] was negative!", nFileId);
			}
			else if (pszFilePath == NULL)
			{
				LOGERR("Missing filepath for file id [%d]!", nFileId);
			}
			else
			{
				bool bConverted = false;
				const std::string sFilePath = StoredFilePathToUtf8(
					reinterpret_cast<const char*>(pszFilePath), bConverted);
				if (bConverted)
				{
					pathRepairs.push_back(std::make_pair(nFileId, sFilePath));
				}
				pFile = new File(nFileId, reinterpret_cast<const unsigned char*>(sFilePath.c_str()));

				snprintf(
					szSqlSelectAllFiles,
					ARRAY_ELEMENT_COUNT(szSqlSelectAllFiles),
					"SELECT tag_id FROM file_tags WHERE file_id = %d;",
					nFileId
				);

				if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllFiles, -1, &pFileTags, NULL)) != SQLITE_OK)
				{
					LOGERR("Failed to prepare sql statement: %d", nRet);
					bValidFile = false;
				}
				else
				{
					while (sqlite3_step(pFileTags) == SQLITE_ROW)
					{
						const int nTagId = sqlite3_column_int(pFileTags, 0);

						if (nTagId < 0)
						{
							LOGERR("ID returned for tag_id [%d] was negative!", nTagId);
							bValidFile = false;
						}
						else
						{
							std::unordered_map<ENTITY_ID_T, PTag>::iterator itTag =
								tagById.find(static_cast<ENTITY_ID_T>(nTagId));
							Tag* pFileTag = (itTag != tagById.end()) ? itTag->second : NULL;
							if (NULL == pFileTag)
							{
								LOGERR("getTagById() returned NULL unexpectedly for ID [%d]!", nTagId);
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
						LOGERR("Failed to prepare sql statement: %d", nRet);
						bValidFile = false;
					}
					else
					{
						while (sqlite3_step(pFileAttrs) == SQLITE_ROW)
						{
							const int nAttrId = sqlite3_column_int(pFileAttrs, 0);

							if (nAttrId < 0)
							{
								LOGERR("ID returned for attribute_id [%d] was negative!", nAttrId);
								bValidFile = false;
							}
							else
							{
								std::unordered_map<ENTITY_ID_T, PAttr>::iterator itAttr =
									attrById.find(static_cast<ENTITY_ID_T>(nAttrId));
								Attr* pFileAttr = (itAttr != attrById.end()) ? itAttr->second : NULL;
								if (NULL == pFileAttr)
								{
									LOGERR("getAttributeById() returned NULL unexpectedly for ID [%d]!", nAttrId);
									bValidFile = false;
								}
								else
								{
									pFile->addAttribute(pFileAttr);
								}
							}
						}

						sqlite3_finalize(pFileAttrs);
						pFileAttrs = NULL;
					}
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
						LOGERR("Failed to prepare sql statement: %d", nRet);
						bValidFile = false;
					}
					else
					{
						while (sqlite3_step(pFileEntities) == SQLITE_ROW)
						{
							const int nEntityId = sqlite3_column_int(pFileEntities, 0);

							if (nEntityId < 0)
							{
								LOGERR("ID returned for entity_id [%d] was negative!", nEntityId);
								bValidFile = false;
							}
							else
							{
								std::unordered_map<ENTITY_ID_T, PEntity>::iterator itEntity =
									entityById.find(static_cast<ENTITY_ID_T>(nEntityId));
								Entity* pFileEntity = (itEntity != entityById.end()) ? itEntity->second : NULL;
								if (NULL == pFileEntity)
								{
									LOGERR("getEntityById() returned NULL unexpectedly for ID [%d]!", nEntityId);
									bValidFile = false;
								}
								else
								{
									pFile->addEntity(pFileEntity);
								}
							}
						}

						sqlite3_finalize(pFileEntities);
						pFileEntities = NULL;
					}
				}

				if (!bValidFile)
				{
					delete pFile;
					pFile = NULL;
				}
				else
				{
					rFiles.push_back(pFile);
				}
			}

			if (NULL != pFileTags)
			{
				sqlite3_finalize(pFileTags);
			}
			if (NULL != pFileAttrs)
			{
				sqlite3_finalize(pFileAttrs);
			}
			if (NULL != pFileEntities)
			{
				sqlite3_finalize(pFileEntities);
			}
		}

		sqlite3_finalize(pSelecFilesStatement);
		pSelecFilesStatement = NULL;

		RewriteRepairedFilePaths(pDatabase, pathRepairs);
	}

	if (NULL != pSelecFilesStatement)
	{
		sqlite3_finalize(pSelecFilesStatement);
	}
	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}
}

void CSqliteTagStore::SaveTag(PTag pTag)
{
	sqlite3*      pTagsDatabase                 = NULL;
	sqlite3_stmt* pSqlStmt                      = NULL;
	const char*   pszDatabaseFilePath           = DatabasePath();
	int           nSqlite3Ret                   = SQLITE_ERROR;

	if (NULL == pTag)
	{
		LOGERR("Incoming tag is NULL!");
	}
	else if (sqlite3_open(pszDatabaseFilePath, &pTagsDatabase) != SQLITE_OK)
	{
		LOGERR("Failed to open database file (%s)", pszDatabaseFilePath);
	}
	else
	{
		const std::string sName      = pTag->getName();
		static const char szSelect[] = "SELECT id FROM tags WHERE val = ?;";

		if ((nSqlite3Ret = sqlite3_prepare_v2(pTagsDatabase, szSelect, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare tag lookup: %d", nSqlite3Ret);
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
			LOGERR("Failed to bind tag name for lookup: %d", nSqlite3Ret);
		}
		else
		{
			nSqlite3Ret = sqlite3_step(pSqlStmt);
			if (nSqlite3Ret == SQLITE_ROW)
			{
				pTag->SetId(static_cast<ENTITY_ID_T>(sqlite3_column_int(pSqlStmt, 0)));
				LOGDBG("Tag [%s] already in database (id = %d)", sName.c_str(), (int)pTag->GetId());
			}
			else if (nSqlite3Ret != SQLITE_DONE)
			{
				LOGERR("sqlite3_step() failed on tag lookup: %d", nSqlite3Ret);
			}
			else
			{
				sqlite3_finalize(pSqlStmt);
				pSqlStmt = NULL;

				static const char szInsert[] = "INSERT INTO tags (val) VALUES (?);";
				if ((nSqlite3Ret = sqlite3_prepare_v2(pTagsDatabase, szInsert, -1, &pSqlStmt, NULL)) != SQLITE_OK)
				{
					LOGERR("Failed to prepare tag insert: %d", nSqlite3Ret);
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
					LOGERR("Failed to bind tag name for insert: %d", nSqlite3Ret);
				}
				else if ((nSqlite3Ret = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
				{
					LOGERR("Failed to execute tag insert: %d", nSqlite3Ret);
				}
				else
				{
					pTag->SetId(static_cast<ENTITY_ID_T>(sqlite3_last_insert_rowid(pTagsDatabase)));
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

bool CSqliteTagStore::SaveAttribute(PAttr pAttr)
{
	bool          bRet                    = false;
	sqlite3*      pDatabase               = NULL;
	sqlite3_stmt* pSqlStmt                = NULL;
	const char*   pszDatabaseFilePath     = DatabasePath();
	int           nSqlite3Ret             = SQLITE_ERROR;

	if (NULL == pAttr)
	{
		LOGERR("Incoming attribute is NULL!");
	}
	else if (NULL == pAttr->getName())
	{
		LOGERR("Attribute has no name tag!");
	}
	else
	{
		PTag pNameT = pAttr->getName();
		if (static_cast<int>(pNameT->GetId()) <= INVALID_ID)
		{
			SaveTag(pNameT);
		}
		if (static_cast<int>(pNameT->GetId()) <= INVALID_ID)
		{
			LOGERR("Attribute name tag could not be persisted.");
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
					SaveTag(pVal);
				}
				if (static_cast<int>(pVal->GetId()) <= INVALID_ID)
				{
					LOGERR("Value tag at index [%d] could not be persisted.", (int)t);
					bTagsOk = false;
					break;
				}
			}
			if (bTagsOk)
			{
				if (DoesAttributeExist(pAttr))
				{
					LOGDBG(
						"Attribute name_tag_id [%d] with matching values already in database (id = %d)",
						static_cast<int>(pNameT->GetId()),
						static_cast<int>(pAttr->GetId()));
					bRet = true;
				}
				else if (sqlite3_open(pszDatabaseFilePath, &pDatabase) != SQLITE_OK)
				{
					LOGERR("Failed to open database file (%s)", pszDatabaseFilePath);
				}
				else if (!CatalogSchema::EnsureCatalogSchema(pDatabase))
				{
					LOGERR(
						"SaveAttribute: EnsureCatalogSchema failed for (%s)",
						pszDatabaseFilePath);
				}
				else
				{
					const int nNameTagId = static_cast<int>(pNameT->GetId());
					static const char szInsert[] = "INSERT INTO attributes (name_tag_id) VALUES (?);";

					if ((nSqlite3Ret = sqlite3_prepare_v2(pDatabase, szInsert, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						LOGERR("Failed to prepare attribute insert: %d", nSqlite3Ret);
					}
					else if ((nSqlite3Ret = sqlite3_bind_int(pSqlStmt, 1, nNameTagId)) != SQLITE_OK)
					{
						LOGERR("Failed to bind name_tag_id for insert: %d", nSqlite3Ret);
					}
					else if ((nSqlite3Ret = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
					{
						LOGERR("Failed to execute attribute insert: %d", nSqlite3Ret);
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
							LOGERR("Failed to prepare attribute_values insert: %d", nSqlite3Ret);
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
									LOGERR("Attribute value tag is NULL at index [%d]", (int)i);
									bValuesOk = false;
									break;
								}
								if (static_cast<int>(pValTag->GetId()) <= INVALID_ID)
								{
									LOGERR(
										"Value tag at index [%d] is not persisted; save tags first.",
										(int)i
									);
									bValuesOk = false;
									break;
								}
								if ((nSqlite3Ret = sqlite3_bind_int64(pSqlStmt, 1, nAttrRowId)) != SQLITE_OK)
								{
									LOGERR("Failed to bind attribute_id: %d", nSqlite3Ret);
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
									LOGERR("Failed to bind value_tag_id: %d", nSqlite3Ret);
									bValuesOk = false;
									break;
								}
								nSqlite3Ret = sqlite3_step(pSqlStmt);
								if (nSqlite3Ret != SQLITE_DONE)
								{
									LOGERR("Failed to insert attribute_values row: %d", nSqlite3Ret);
									bValuesOk = false;
									break;
								}
								nSqlite3Ret = sqlite3_reset(pSqlStmt);
								if (nSqlite3Ret != SQLITE_OK)
								{
									LOGERR("sqlite3_reset failed: %d", nSqlite3Ret);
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

	return bRet;
}

bool CSqliteTagStore::DoesAttributeExist(PAttr pAttr)
{
	bool     bExists   = false;
	sqlite3* pDatabase = NULL;

	if (NULL == pAttr)
	{
		LOGERR("Attribute is NULL");
	}
	else if (NULL == pAttr->getName())
	{
		LOGERR("Attribute has no name tag");
	}
	else if (static_cast<int>(pAttr->getName()->GetId()) <= INVALID_ID)
	{
		LOGERR("Attribute name tag is not persisted");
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
				LOGERR(
					"DoesAttributeExist: value tag at index [%d] is not persisted",
					static_cast<int>(i));
				bValueTagsOk = false;
				break;
			}
			valueTagIds.push_back(static_cast<int>(pVal->GetId()));
		}

		if (!bValueTagsOk)
		{
		}
		else if (sqlite3_open(DatabasePath(), &pDatabase) != SQLITE_OK)
		{
			LOGERR(
				"Failed to open main database file (%s)",
				DatabasePath());
		}
		else if (!CatalogSchema::EnsureCatalogSchema(pDatabase))
		{
			LOGERR(
				"DoesAttributeExist: EnsureCatalogSchema failed for (%s)",
				DatabasePath());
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

bool CSqliteTagStore::SaveEntityTags(PEntity pEntity)
{
	bool          bRet               = false;
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pDatabase          = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();

	if (NULL == pEntity)
	{
		LOGERR("Incoming entity is NULL!");
	}
	else
	{
		const int nEntityId = static_cast<int>(pEntity->GetId());
		if (nEntityId <= INVALID_ID)
		{
			LOGERR("Invalid entity id; persist the entity row first.");
		}
		else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pDatabase)) != SQLITE_OK)
		{
			LOGERR(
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
					LOGERR("Tag is NULL at entity tag index [%zu]!", i);
					bRet = false;
					continue;
				}

				const int nCurrentTagId = static_cast<int>(pCurrentTag->GetId());
				if (nCurrentTagId <= INVALID_ID)
				{
					SaveTag(pCurrentTag);
				}
				if (static_cast<int>(pCurrentTag->GetId()) <= INVALID_ID)
				{
					LOGERR(
						"Invalid tag id at entity tag index [%zu] after save.",
						i
					);
					bRet = false;
					continue;
				}

				if ((nSqlRet = sqlite3_prepare_v2(
					pDatabase, szSelectTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
				{
					LOGERR("Failed to prepare tag lookup: %d", nSqlRet);
					bRet = false;
					continue;
				}
				if ((nSqlRet = sqlite3_bind_int(
					pSqlStmt, 1, static_cast<int>(pCurrentTag->GetId()))) != SQLITE_OK)
				{
					LOGERR("Failed to bind tag id: %d", nSqlRet);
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
					LOGERR(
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
					LOGERR("Failed to prepare entity_tags insert: %d", nSqlRet);
					bRet = false;
					continue;
				}
				if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nEntityId)) != SQLITE_OK)
				{
					LOGERR("Failed to bind entity_id: %d", nSqlRet);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;
					bRet     = false;
					continue;
				}
				if ((nSqlRet = sqlite3_bind_int(
					pSqlStmt, 2, static_cast<int>(pCurrentTag->GetId()))) != SQLITE_OK)
				{
					LOGERR("Failed to bind tag_id: %d", nSqlRet);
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
					LOGINFO("Successfully added entity tag to database");
				}
				else if (SQLITE_CONSTRAINT == nSqlRet)
				{
					LOGINFO(
						"entity_tags link (entity_id=%d, tag_id=%d) already exists; skipping",
						nEntityId,
						static_cast<int>(pCurrentTag->GetId())
					);
				}
				else
				{
					LOGERR(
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

bool CSqliteTagStore::SaveEntityAttributes(PEntity pEntity)
{
	bool          bRet               = false;
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pDatabase          = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();

	if (NULL == pEntity)
	{
		LOGERR("Incoming entity is NULL!");
	}
	else
	{
		const int nEntityId = static_cast<int>(pEntity->GetId());
		if (nEntityId <= INVALID_ID)
		{
			LOGERR("Invalid entity id; persist the entity row first.");
		}
		else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pDatabase)) != SQLITE_OK)
		{
			LOGERR(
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
					LOGERR("Attribute is NULL at entity attribute index [%zu]!", i);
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
				if (bNeedAttrSave && !SaveAttribute(pCurrentAttr))
				{
					LOGERR(
						"Could not persist attribute at entity index [%zu] before entity link.",
						i
					);
					bRet = false;
					continue;
				}

				const int nCurrentAttrId = static_cast<int>(pCurrentAttr->GetId());
				if (nCurrentAttrId <= INVALID_ID)
				{
					LOGERR(
						"Invalid attribute id at entity index [%zu] after save.",
						i
					);
					bRet = false;
					continue;
				}

				if ((nSqlRet = sqlite3_prepare_v2(
					pDatabase, szInsertEntityAttr, -1, &pSqlStmt, NULL)) != SQLITE_OK)
				{
					LOGERR("Failed to prepare entity_attributes insert: %d", nSqlRet);
					bRet = false;
					continue;
				}
				if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nEntityId)) != SQLITE_OK)
				{
					LOGERR("Failed to bind entity_id: %d", nSqlRet);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;
					bRet     = false;
					continue;
				}
				if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentAttrId)) != SQLITE_OK)
				{
					LOGERR("Failed to bind attribute_id: %d", nSqlRet);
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
					LOGINFO("Successfully added entity attribute to database");
				}
				else if (SQLITE_CONSTRAINT == nSqlRet)
				{
					LOGINFO(
						"entity_attributes link (entity_id=%d, attribute_id=%d) already exists; skipping",
						nEntityId,
						nCurrentAttrId
					);
				}
				else
				{
					LOGERR(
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

bool CSqliteTagStore::SaveEntitySubEntity(PEntity pParent, PEntity pSubEntity)
{
	bool          bRet               = false;
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pDatabase          = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();

	if (NULL == pParent || NULL == pSubEntity)
	{
		LOGERR("Parent or sub-entity is NULL!");
	}
	else
	{
		const int nParentId = static_cast<int>(pParent->GetId());
		const int nSubId    = static_cast<int>(pSubEntity->GetId());
		if (nParentId <= INVALID_ID || nSubId <= INVALID_ID)
		{
			LOGERR("Invalid entity id; persist both entity rows first.");
		}
		else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pDatabase)) != SQLITE_OK)
		{
			LOGERR(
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
				LOGERR("Failed to prepare entity_sub_entities insert: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nParentId)) != SQLITE_OK)
			{
				LOGERR("Failed to bind parent entity_id: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nSubId)) != SQLITE_OK)
			{
				LOGERR("Failed to bind sub_entity_id: %d", nSqlRet);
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
					LOGINFO(
						"entity_sub_entities link (entity_id=%d, sub_entity_id=%d) already exists; skipping",
						nParentId,
						nSubId
					);
					bRet = true;
				}
				else
				{
					LOGERR(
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

bool CSqliteTagStore::SaveFileEntities(PFile pFile)
{
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = DatabasePath();

	if (NULL == pFile)
	{
		LOGERR("Incoming file is NULL!");
	}
	else
	{
		const std::string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			LOGERR(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare file lookup: %d", nSqlRet);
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
			LOGERR("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_ROW)
		{
			if (nSqlRet == SQLITE_DONE)
			{
				LOGINFO("File does not exist in database; save the file row first.");
			}
			else
			{
				LOGERR("File lookup failed: invalid SQL return code [%d]", nSqlRet);
			}
		}
		else
		{
			const int nFileId = sqlite3_column_int(pSqlStmt, 0);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if (nFileId <= INVALID_ID)
			{
				LOGERR("Invalid file id read from database [%d]", nFileId);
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
						LOGERR("Entity is NULL at index [%d]!", i);
						bRet = false;
						continue;
					}

					const int nCurrentEntityId = static_cast<int>(pCurrentEntity->GetId());
					if (nCurrentEntityId <= INVALID_ID)
					{
						LOGERR("Invalid entity id at index [%d]!", i);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectEntity, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						LOGERR("Failed to prepare entity lookup: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nCurrentEntityId)) != SQLITE_OK)
					{
						LOGERR("Failed to bind entity id: %d", nSqlRet);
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
						LOGERR(
							"Entity (ID = %d) does not exist in database at index [%d]",
							nCurrentEntityId,
							i
						);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFileEntity, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						LOGERR("Failed to prepare file_entities insert: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
					{
						LOGERR("Failed to bind file_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentEntityId)) != SQLITE_OK)
					{
						LOGERR("Failed to bind entity_id: %d", nSqlRet);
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
						LOGINFO("Successfully added file's entity to database");
					}
					else if (SQLITE_CONSTRAINT == nSqlRet)
					{
						/* The (file_id, entity_id) row already exists (composite
						   primary key on file_entities). The link is already in
						   the desired state, so treat this as success rather than
						   an error. */
						LOGINFO(
							"file_entities link (file_id=%d, entity_id=%d) already exists; skipping",
							nFileId,
							nCurrentEntityId
						);
					}
					else
					{
						LOGERR("Failed to add file's entity to database, error code = %d", nSqlRet);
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

bool CSqliteTagStore::SaveFileAttributes(PFile pFile)
{
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = DatabasePath();

	if (NULL == pFile)
	{
		LOGERR("Incoming file is NULL!");
	}
	else
	{
		const std::string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			LOGERR(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare sql statement: %d", nSqlRet);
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
			LOGERR("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_ROW)
		{
			LOGERR(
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
				LOGERR("Invalid file id read from database [%d]", nFileId);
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
						LOGERR("Attribute is NULL at index [%d]!", i);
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

					/* SaveAttribute is idempotent (reuse by name+values,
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
						if (bNeedAttrSave && !SaveAttribute(pCurrentAttr))
						{
							LOGERR(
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
						LOGERR("Invalid attribute id at index [%d] after save.", i);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFileAttr, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						LOGERR("Failed to prepare file_attributes insert: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
					{
						LOGERR("Failed to bind file_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentAttrId)) != SQLITE_OK)
					{
						LOGERR("Failed to bind attribute_id: %d", nSqlRet);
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
						LOGINFO("Successfully added file's attribute to database");
					}
					else if (SQLITE_CONSTRAINT == nSqlRet)
					{
						/* The (file_id, attribute_id) row already exists
						   (composite primary key on file_attributes). The link
						   is already in the desired state, so treat this as
						   success rather than an error. */
						LOGINFO(
							"file_attributes link (file_id=%d, attribute_id=%d) already exists; skipping",
							nFileId,
							nCurrentAttrId
						);
					}
					else
					{
						LOGERR("Failed to add file's attribute to database, error code = %d", nSqlRet);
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

bool CSqliteTagStore::SaveFileTags(PFile pFile)
{
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = DatabasePath();

	if (NULL == pFile)
	{
		LOGERR("Incoming file is NULL!");
	}
	else
	{
		const std::string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			LOGERR(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare file lookup: %d", nSqlRet);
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
			LOGERR("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_ROW)
		{
			LOGERR(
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
				LOGERR("Invalid file id read from database [%d]", nFileId);
			}
			else
			{
				LOGINFO("Attempting to add all tags for file [%s] to database", sFilePath.c_str());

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
						LOGERR("Tag is NULL at index [%d]!", i);
						bRet = false;
						continue;
					}

					const int nCurrentTagId = static_cast<int>(pCurrentTag->GetId());
					if (nCurrentTagId <= INVALID_ID)
					{
						LOGERR(
							"tag id invalid at index [%d] (persist tags first).",
							i
						);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						LOGERR("Failed to prepare tag lookup: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nCurrentTagId)) != SQLITE_OK)
					{
						LOGERR("Failed to bind tag id: %d", nSqlRet);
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
						LOGERR(
							"Tag (ID = %d) does not exist in database at index [%d]",
							nCurrentTagId,
							i
						);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFileTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						LOGERR("Failed to prepare file_tags insert: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
					{
						LOGERR("Failed to bind file_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentTagId)) != SQLITE_OK)
					{
						LOGERR("Failed to bind tag_id: %d", nSqlRet);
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
						LOGINFO("Successfully added file's tag to database");
					}
					else if (SQLITE_CONSTRAINT == nSqlRet)
					{
						/* The (file_id, tag_id) row already exists (composite
						   primary key on file_tags). The link is already in the
						   desired state, so treat this as success rather than an
						   error. */
						LOGINFO(
							"file_tags link (file_id=%d, tag_id=%d) already exists; skipping",
							nFileId,
							nCurrentTagId
						);
					}
					else
					{
						LOGERR("Failed to add file's tag to database, error code = %d", nSqlRet);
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

bool CSqliteTagStore::SaveFile(PFile pFile)
{
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = DatabasePath();

	if (NULL == pFile)
	{
		LOGERR("Incoming file is NULL!");
	}
	else
	{
		const std::string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		LOGDBG("Attempting to add file [%s] to database", sFilePath.c_str());

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			LOGERR(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare file lookup: %d", nSqlRet);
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
			LOGERR("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) == SQLITE_ROW)
		{
			const int nFileId = sqlite3_column_int(pSqlStmt, 0);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if (nFileId > INVALID_ID)
			{
				pFile->SetId(static_cast<ENTITY_ID_T>(nFileId));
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
				LOGERR("Failed to prepare file insert: %d", nSqlRet);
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
				LOGERR("Failed to bind filepath for insert: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
			{
				LOGERR("Failed to add file to database, error code = %d", nSqlRet);
			}
			else
			{
				LOGINFO("Successfully added file to database");
				pFile->SetId(static_cast<ENTITY_ID_T>(sqlite3_last_insert_rowid(pTagsDatabase)));

				const bool bTags  = SaveFileTags(pFile);
				const bool bAttrs = SaveFileAttributes(pFile);
				const bool bEnts  = SaveFileEntities(pFile);
				bRet = bTags && bAttrs && bEnts;
				if (!bRet)
				{
					LOGERR(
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
			LOGERR("File lookup failed: %d", nSqlRet);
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

bool CSqliteTagStore::DeleteFile(PFile pFile)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (NULL == pFile)
	{
		LOGERR("DeleteFile: file pointer is NULL");
		return false;
	}

	const std::string sFilePath = pFile->GetFilePath();

	if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR(
			"Failed to open database (%s): %d",
			szDatabaseFilePath,
			nSqlRet
		);
		return false;
	}

	nSqlRet = sqlite3_exec(pTagsDatabase, "BEGIN IMMEDIATE;", NULL, NULL, NULL);
	if (nSqlRet != SQLITE_OK)
	{
		LOGERR("BEGIN TRANSACTION failed: %d", nSqlRet);
		sqlite3_close(pTagsDatabase);
		return false;
	}

	static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";
	if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
	{
		LOGERR("Failed to prepare filepath lookup for delete: %d", nSqlRet);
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
		LOGERR("Failed to bind filepath for delete: %d", nSqlRet);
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
		"DELETE FROM file_tag_spans WHERE file_id = ?;",
		"DELETE FROM file_entity_spans WHERE file_id = ?;",
		"DELETE FROM file_media_meta WHERE file_id = ?;",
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
			LOGERR("DeleteFile: prepare failed (%zu): %d", i, nSqlRet);
			bRet = false;
			break;
		}
		if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
		{
			LOGERR("DeleteFile: bind failed (%zu): %d", i, nSqlRet);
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
			LOGERR("DeleteFile: step failed (%zu): %d", i, nSqlRet);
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

bool CSqliteTagStore::RemoveFileTag(PFile pFile, PTag pTag)
{
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = DatabasePath();
	bool          bRet                 = false;

	if (NULL == pFile)
	{
		LOGERR("Incoming file is NULL!");
	}
	else if (NULL == pTag)
	{
		LOGERR("Incoming tag is NULL!");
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

		static const char szDeleteFileTagSpans[] =
			"DELETE FROM file_tag_spans WHERE file_id = ? AND tag_id = ?;";
		static const char szDeleteFileTag[] =
			"DELETE FROM file_tags WHERE file_id = ? AND tag_id = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			LOGERR(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szDeleteFileTagSpans, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare file_tag_spans delete: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
		{
			LOGERR("Failed to bind file_id for tag spans: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nTagId)) != SQLITE_OK)
		{
			LOGERR("Failed to bind tag_id for tag spans: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
		{
			LOGERR("file_tag_spans delete failed, error code = %d", nSqlRet);
		}
		else
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szDeleteFileTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
			{
				LOGERR("Failed to prepare file_tags delete: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
			{
				LOGERR("Failed to bind file_id: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nTagId)) != SQLITE_OK)
			{
				LOGERR("Failed to bind tag_id: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
			{
				LOGERR("file_tags delete failed, error code = %d", nSqlRet);
			}
			else
			{
				LOGINFO("Removed file_tags link (file_id=%d, tag_id=%d)", nFileId, nTagId);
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

bool CSqliteTagStore::RemoveFileAttribute(PFile pFile, PAttr pAttr)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (NULL == pFile)
	{
		LOGERR("Incoming file is NULL!");
	}
	else if (NULL == pAttr)
	{
		LOGERR("Incoming attribute is NULL!");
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
			LOGERR(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szDeleteFileAttr, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare file_attributes delete: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
		{
			LOGERR("Failed to bind file_id: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nAttrId)) != SQLITE_OK)
		{
			LOGERR("Failed to bind attribute_id: %d", nSqlRet);
		}
		else
		{
			nSqlRet = sqlite3_step(pSqlStmt);
			if (nSqlRet != SQLITE_DONE)
			{
				LOGERR("file_attributes delete failed, error code = %d", nSqlRet);
			}
			else
			{
				LOGINFO("Removed file_attributes link (file_id=%d, attribute_id=%d)", nFileId, nAttrId);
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

bool CSqliteTagStore::RemoveFileEntity(PFile pFile, PEntity pEntity)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (NULL == pFile)
	{
		LOGERR("Incoming file is NULL!");
	}
	else if (NULL == pEntity)
	{
		LOGERR("Incoming entity is NULL!");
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

		static const char szDeleteFileEntitySpans[] =
			"DELETE FROM file_entity_spans WHERE file_id = ? AND entity_id = ?;";
		static const char szDeleteFileEntity[] =
			"DELETE FROM file_entities WHERE file_id = ? AND entity_id = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			LOGERR(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szDeleteFileEntitySpans, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare file_entity_spans delete: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
		{
			LOGERR("Failed to bind file_id for entity spans: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nEntityId)) != SQLITE_OK)
		{
			LOGERR("Failed to bind entity_id for entity spans: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
		{
			LOGERR("file_entity_spans delete failed, error code = %d", nSqlRet);
		}
		else
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szDeleteFileEntity, -1, &pSqlStmt, NULL)) != SQLITE_OK)
			{
				LOGERR("Failed to prepare file_entities delete: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
			{
				LOGERR("Failed to bind file_id: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nEntityId)) != SQLITE_OK)
			{
				LOGERR("Failed to bind entity_id: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
			{
				LOGERR("file_entities delete failed, error code = %d", nSqlRet);
			}
			else
			{
				LOGINFO("Removed file_entities link (file_id=%d, entity_id=%d)", nFileId, nEntityId);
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

bool CSqliteTagStore::DeleteAll()
{
	int      nSqlRet            = SQLITE_ERROR;
	sqlite3* pTagsDatabase      = NULL;
	const char* szDatabaseFilePath = DatabasePath();

	if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR(
			"Failed to open database (%s): %d",
			szDatabaseFilePath,
			nSqlRet
		);
		return false;
	}

	nSqlRet = sqlite3_exec(pTagsDatabase, "BEGIN IMMEDIATE;", NULL, NULL, NULL);
	if (nSqlRet != SQLITE_OK)
	{
		LOGERR("DeleteAll: BEGIN TRANSACTION failed: %d", nSqlRet);
		sqlite3_close(pTagsDatabase);
		return false;
	}

	static const char* const aDeleteSql[] = {
		"DELETE FROM file_tag_spans;",
		"DELETE FROM file_entity_spans;",
		"DELETE FROM file_media_meta;",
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
			LOGERR(
				"DeleteAll: statement failed (%s): %s",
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
			LOGERR("DeleteAll: COMMIT failed: %d", nSqlRet);
			bOk = false;
		}
	}
	else
	{
		sqlite3_exec(pTagsDatabase, "ROLLBACK;", NULL, NULL, NULL);
	}

	sqlite3_close(pTagsDatabase);

	return bOk;
}


bool CSqliteTagStore::SaveEntity(PEntity pEntity)
{
	bool          bRet                    = false;
	sqlite3*      pDatabase               = NULL;
	sqlite3_stmt* pSqlStmt                = NULL;
	int           nSqlite3Ret             = SQLITE_ERROR;

	if (NULL == pEntity)
	{
		LOGERR("Incoming entity is NULL!");
	}
	else if (sqlite3_open(DatabasePath(), &pDatabase) != SQLITE_OK)
	{
		LOGERR("Failed to open database file (%s)", DatabasePath());
	}
	else
	{
		static const char szInsert[] = "INSERT INTO entities DEFAULT VALUES;";

		if ((nSqlite3Ret = sqlite3_prepare_v2(pDatabase, szInsert, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare entity insert: %d", nSqlite3Ret);
		}
		else if ((nSqlite3Ret = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
		{
			LOGERR("Failed to execute entity insert: %d", nSqlite3Ret);
		}
		else
		{
			pEntity->SetId(static_cast<ENTITY_ID_T>(sqlite3_last_insert_rowid(pDatabase)));
			bRet = true;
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

	return bRet;
}

bool CSqliteTagStore::DoesEntityExist(PEntity pEntity)
{
	sqlite3*      pDatabase         = NULL;
	sqlite3_stmt* pSelectStatement  = NULL;
	bool          bEntityExists     = false;
	int           nSqlRet           = SQLITE_ERROR;

	if (NULL == pEntity)
	{
		LOGERR("Entity is NULL");
	}
	else
	{
		/* The entity id is bound rather than concatenated so the query text
		   stays constant regardless of the id value (parameterized like the
		   other lookups in this file). */
		static const char szSelectEntity[] = "SELECT id FROM entities WHERE id = ?;";
		const int nEntityId = static_cast<int>(pEntity->GetId());
		if (sqlite3_open(DatabasePath(), &pDatabase) != SQLITE_OK)
		{
			LOGERR(
				"Failed to open main database file (%s)",
				DatabasePath()
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pDatabase,
			szSelectEntity, -1, &pSelectStatement, NULL)) != SQLITE_OK)
		{
			LOGERR("Failed to prepare sql statement: [%s] | Error code = %d", szSelectEntity, nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSelectStatement, 1, nEntityId)) != SQLITE_OK)
		{
			LOGERR("Failed to bind entity id: %d", nSqlRet);
		}
		else if (((nSqlRet = sqlite3_step(pSelectStatement)) != SQLITE_DONE) && (nSqlRet != SQLITE_ROW))
		{
			LOGERR("Invalid SQL return code: [%d]", nSqlRet);
		}
		else
		{
			bEntityExists = (nSqlRet == SQLITE_ROW);
		}
	}

	if (NULL != pSelectStatement)
	{
		sqlite3_finalize(pSelectStatement);
	}
	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}

	return bEntityExists;
}

bool CSqliteTagStore::LoadFileTagSpans(
	PFile                      pFile,
	std::vector<CFileTagSpan>& rOut)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	rOut.clear();

	if (NULL == pFile)
	{
		LOGERR("LoadFileTagSpans: file is NULL");
	}
	else if (static_cast<int>(pFile->GetId()) <= INVALID_ID)
	{
		bRet = true;
	}
	else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR("LoadFileTagSpans: open failed (%s): %d", szDatabaseFilePath, nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pTagsDatabase,
			"SELECT id, tag_id, start_ms, end_ms FROM file_tag_spans "
			"WHERE file_id = ? ORDER BY start_ms, id;",
			-1,
			&pSqlStmt,
			NULL)) != SQLITE_OK)
	{
		LOGERR("LoadFileTagSpans: prepare failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, static_cast<int>(pFile->GetId()))) != SQLITE_OK)
	{
		LOGERR("LoadFileTagSpans: bind failed: %d", nSqlRet);
	}
	else
	{
		bRet = true;
		while (SQLITE_ROW == (nSqlRet = sqlite3_step(pSqlStmt)))
		{
			CFileTagSpan row;
			row.pFile         = pFile;
			row.pTag          = NULL;
			row.nTagId        = sqlite3_column_int(pSqlStmt, 1);
			row.Span.nId      = sqlite3_column_int64(pSqlStmt, 0);
			row.Span.nStartMs = sqlite3_column_int64(pSqlStmt, 2);
			row.Span.nEndMs   = sqlite3_column_int64(pSqlStmt, 3);
			rOut.push_back(row);
		}
		if ((SQLITE_DONE != nSqlRet) && (SQLITE_ROW != nSqlRet))
		{
			LOGERR("LoadFileTagSpans: step failed: %d", nSqlRet);
			bRet = false;
			rOut.clear();
		}
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}
	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
	return bRet;
}

bool CSqliteTagStore::InsertFileTagSpan(
	PFile    pFile,
	PTag     pTag,
	int64_t  nStartMs,
	int64_t  nEndMs,
	int64_t* pnOutId)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (NULL != pnOutId)
	{
		*pnOutId = TemporalAnnotation::kInvalidSpanId;
	}

	if (NULL == pFile)
	{
		LOGERR("InsertFileTagSpan: file is NULL");
	}
	else if (NULL == pTag)
	{
		LOGERR("InsertFileTagSpan: tag is NULL");
	}
	else if (!TemporalAnnotation::IsValidRange(nStartMs, nEndMs))
	{
		LOGERR("InsertFileTagSpan: invalid range");
	}
	else if (
		(static_cast<int>(pFile->GetId()) <= INVALID_ID)
		|| (static_cast<int>(pTag->GetId()) <= INVALID_ID))
	{
		LOGERR("InsertFileTagSpan: missing persisted ids");
	}
	else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR("InsertFileTagSpan: open failed: %d", nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pTagsDatabase,
			"INSERT INTO file_tag_spans (file_id, tag_id, start_ms, end_ms) "
			"VALUES (?, ?, ?, ?);",
			-1,
			&pSqlStmt,
			NULL)) != SQLITE_OK)
	{
		LOGERR("InsertFileTagSpan: prepare failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, static_cast<int>(pFile->GetId()))) != SQLITE_OK)
	{
		LOGERR("InsertFileTagSpan: bind file_id failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, static_cast<int>(pTag->GetId()))) != SQLITE_OK)
	{
		LOGERR("InsertFileTagSpan: bind tag_id failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 3, nStartMs)) != SQLITE_OK)
	{
		LOGERR("InsertFileTagSpan: bind start_ms failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 4, nEndMs)) != SQLITE_OK)
	{
		LOGERR("InsertFileTagSpan: bind end_ms failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
	{
		LOGERR("InsertFileTagSpan: step failed: %d", nSqlRet);
	}
	else
	{
		if (NULL != pnOutId)
		{
			*pnOutId = static_cast<int64_t>(sqlite3_last_insert_rowid(pTagsDatabase));
		}
		bRet = true;
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}
	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
	return bRet;
}

bool CSqliteTagStore::UpdateFileTagSpan(
	int64_t nSpanId,
	int64_t nStartMs,
	int64_t nEndMs)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (nSpanId <= TemporalAnnotation::kInvalidSpanId)
	{
		LOGERR("UpdateFileTagSpan: invalid span id");
	}
	else if (!TemporalAnnotation::IsValidRange(nStartMs, nEndMs))
	{
		LOGERR("UpdateFileTagSpan: invalid range");
	}
	else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR("UpdateFileTagSpan: open failed: %d", nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pTagsDatabase,
			"UPDATE file_tag_spans SET start_ms = ?, end_ms = ? WHERE id = ?;",
			-1,
			&pSqlStmt,
			NULL)) != SQLITE_OK)
	{
		LOGERR("UpdateFileTagSpan: prepare failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 1, nStartMs)) != SQLITE_OK)
	{
		LOGERR("UpdateFileTagSpan: bind start_ms failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 2, nEndMs)) != SQLITE_OK)
	{
		LOGERR("UpdateFileTagSpan: bind end_ms failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 3, nSpanId)) != SQLITE_OK)
	{
		LOGERR("UpdateFileTagSpan: bind id failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
	{
		LOGERR("UpdateFileTagSpan: step failed: %d", nSqlRet);
	}
	else
	{
		bRet = true;
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}
	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
	return bRet;
}

bool CSqliteTagStore::DeleteFileTagSpan(int64_t nSpanId)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (nSpanId <= TemporalAnnotation::kInvalidSpanId)
	{
		LOGERR("DeleteFileTagSpan: invalid span id");
	}
	else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR("DeleteFileTagSpan: open failed: %d", nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pTagsDatabase,
			"DELETE FROM file_tag_spans WHERE id = ?;",
			-1,
			&pSqlStmt,
			NULL)) != SQLITE_OK)
	{
		LOGERR("DeleteFileTagSpan: prepare failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 1, nSpanId)) != SQLITE_OK)
	{
		LOGERR("DeleteFileTagSpan: bind failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
	{
		LOGERR("DeleteFileTagSpan: step failed: %d", nSqlRet);
	}
	else
	{
		bRet = true;
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}
	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
	return bRet;
}

bool CSqliteTagStore::LoadFileEntitySpans(
	PFile                         pFile,
	std::vector<CFileEntitySpan>& rOut)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	rOut.clear();

	if (NULL == pFile)
	{
		LOGERR("LoadFileEntitySpans: file is NULL");
	}
	else if (static_cast<int>(pFile->GetId()) <= INVALID_ID)
	{
		bRet = true;
	}
	else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR("LoadFileEntitySpans: open failed (%s): %d", szDatabaseFilePath, nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pTagsDatabase,
			"SELECT id, entity_id, start_ms, end_ms FROM file_entity_spans "
			"WHERE file_id = ? ORDER BY start_ms, id;",
			-1,
			&pSqlStmt,
			NULL)) != SQLITE_OK)
	{
		LOGERR("LoadFileEntitySpans: prepare failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, static_cast<int>(pFile->GetId()))) != SQLITE_OK)
	{
		LOGERR("LoadFileEntitySpans: bind failed: %d", nSqlRet);
	}
	else
	{
		bRet = true;
		while (SQLITE_ROW == (nSqlRet = sqlite3_step(pSqlStmt)))
		{
			CFileEntitySpan row;
			row.pFile          = pFile;
			row.pEntity        = NULL;
			row.nEntityId      = sqlite3_column_int(pSqlStmt, 1);
			row.Span.nId       = sqlite3_column_int64(pSqlStmt, 0);
			row.Span.nStartMs  = sqlite3_column_int64(pSqlStmt, 2);
			row.Span.nEndMs    = sqlite3_column_int64(pSqlStmt, 3);
			rOut.push_back(row);
		}
		if ((SQLITE_DONE != nSqlRet) && (SQLITE_ROW != nSqlRet))
		{
			LOGERR("LoadFileEntitySpans: step failed: %d", nSqlRet);
			bRet = false;
			rOut.clear();
		}
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}
	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
	return bRet;
}

bool CSqliteTagStore::InsertFileEntitySpan(
	PFile    pFile,
	PEntity  pEntity,
	int64_t  nStartMs,
	int64_t  nEndMs,
	int64_t* pnOutId)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (NULL != pnOutId)
	{
		*pnOutId = TemporalAnnotation::kInvalidSpanId;
	}

	if (NULL == pFile)
	{
		LOGERR("InsertFileEntitySpan: file is NULL");
	}
	else if (NULL == pEntity)
	{
		LOGERR("InsertFileEntitySpan: entity is NULL");
	}
	else if (!TemporalAnnotation::IsValidRange(nStartMs, nEndMs))
	{
		LOGERR("InsertFileEntitySpan: invalid range");
	}
	else if (
		(static_cast<int>(pFile->GetId()) <= INVALID_ID)
		|| (static_cast<int>(pEntity->GetId()) <= INVALID_ID))
	{
		LOGERR("InsertFileEntitySpan: missing persisted ids");
	}
	else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR("InsertFileEntitySpan: open failed: %d", nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pTagsDatabase,
			"INSERT INTO file_entity_spans (file_id, entity_id, start_ms, end_ms) "
			"VALUES (?, ?, ?, ?);",
			-1,
			&pSqlStmt,
			NULL)) != SQLITE_OK)
	{
		LOGERR("InsertFileEntitySpan: prepare failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, static_cast<int>(pFile->GetId()))) != SQLITE_OK)
	{
		LOGERR("InsertFileEntitySpan: bind file_id failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, static_cast<int>(pEntity->GetId()))) != SQLITE_OK)
	{
		LOGERR("InsertFileEntitySpan: bind entity_id failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 3, nStartMs)) != SQLITE_OK)
	{
		LOGERR("InsertFileEntitySpan: bind start_ms failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 4, nEndMs)) != SQLITE_OK)
	{
		LOGERR("InsertFileEntitySpan: bind end_ms failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
	{
		LOGERR("InsertFileEntitySpan: step failed: %d", nSqlRet);
	}
	else
	{
		if (NULL != pnOutId)
		{
			*pnOutId = static_cast<int64_t>(sqlite3_last_insert_rowid(pTagsDatabase));
		}
		bRet = true;
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}
	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
	return bRet;
}

bool CSqliteTagStore::UpdateFileEntitySpan(
	int64_t nSpanId,
	int64_t nStartMs,
	int64_t nEndMs)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (nSpanId <= TemporalAnnotation::kInvalidSpanId)
	{
		LOGERR("UpdateFileEntitySpan: invalid span id");
	}
	else if (!TemporalAnnotation::IsValidRange(nStartMs, nEndMs))
	{
		LOGERR("UpdateFileEntitySpan: invalid range");
	}
	else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR("UpdateFileEntitySpan: open failed: %d", nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pTagsDatabase,
			"UPDATE file_entity_spans SET start_ms = ?, end_ms = ? WHERE id = ?;",
			-1,
			&pSqlStmt,
			NULL)) != SQLITE_OK)
	{
		LOGERR("UpdateFileEntitySpan: prepare failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 1, nStartMs)) != SQLITE_OK)
	{
		LOGERR("UpdateFileEntitySpan: bind start_ms failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 2, nEndMs)) != SQLITE_OK)
	{
		LOGERR("UpdateFileEntitySpan: bind end_ms failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 3, nSpanId)) != SQLITE_OK)
	{
		LOGERR("UpdateFileEntitySpan: bind id failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
	{
		LOGERR("UpdateFileEntitySpan: step failed: %d", nSqlRet);
	}
	else
	{
		bRet = true;
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}
	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
	return bRet;
}

bool CSqliteTagStore::DeleteFileEntitySpan(int64_t nSpanId)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (nSpanId <= TemporalAnnotation::kInvalidSpanId)
	{
		LOGERR("DeleteFileEntitySpan: invalid span id");
	}
	else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR("DeleteFileEntitySpan: open failed: %d", nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pTagsDatabase,
			"DELETE FROM file_entity_spans WHERE id = ?;",
			-1,
			&pSqlStmt,
			NULL)) != SQLITE_OK)
	{
		LOGERR("DeleteFileEntitySpan: prepare failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 1, nSpanId)) != SQLITE_OK)
	{
		LOGERR("DeleteFileEntitySpan: bind failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
	{
		LOGERR("DeleteFileEntitySpan: step failed: %d", nSqlRet);
	}
	else
	{
		bRet = true;
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}
	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
	return bRet;
}

bool CSqliteTagStore::LoadFileDurationMs(PFile pFile, int64_t* pnOutMs)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (NULL != pnOutMs)
	{
		*pnOutMs = 0;
	}

	if (NULL == pFile)
	{
		LOGERR("LoadFileDurationMs: file is NULL");
	}
	else if (NULL == pnOutMs)
	{
		LOGERR("LoadFileDurationMs: out pointer is NULL");
	}
	else if (static_cast<int>(pFile->GetId()) <= INVALID_ID)
	{
	}
	else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR("LoadFileDurationMs: open failed: %d", nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pTagsDatabase,
			"SELECT duration_ms FROM file_media_meta WHERE file_id = ?;",
			-1,
			&pSqlStmt,
			NULL)) != SQLITE_OK)
	{
		LOGERR("LoadFileDurationMs: prepare failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, static_cast<int>(pFile->GetId()))) != SQLITE_OK)
	{
		LOGERR("LoadFileDurationMs: bind failed: %d", nSqlRet);
	}
	else if (SQLITE_ROW == (nSqlRet = sqlite3_step(pSqlStmt)))
	{
		if (SQLITE_NULL != sqlite3_column_type(pSqlStmt, 0))
		{
			*pnOutMs = sqlite3_column_int64(pSqlStmt, 0);
			bRet = true;
		}
	}
	else if (SQLITE_DONE != nSqlRet)
	{
		LOGERR("LoadFileDurationMs: step failed: %d", nSqlRet);
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}
	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
	return bRet;
}

bool CSqliteTagStore::SaveFileDurationMs(PFile pFile, int64_t nDurationMs)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = DatabasePath();
	bool          bRet               = false;

	if (NULL == pFile)
	{
		LOGERR("SaveFileDurationMs: file is NULL");
	}
	else if (nDurationMs < 0)
	{
		LOGERR("SaveFileDurationMs: negative duration");
	}
	else if (static_cast<int>(pFile->GetId()) <= INVALID_ID)
	{
		LOGERR("SaveFileDurationMs: missing persisted file id");
	}
	else if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		LOGERR("SaveFileDurationMs: open failed: %d", nSqlRet);
	}
	else if (
		(nSqlRet = sqlite3_prepare_v2(
			pTagsDatabase,
			"INSERT INTO file_media_meta (file_id, duration_ms) VALUES (?, ?) "
			"ON CONFLICT(file_id) DO UPDATE SET duration_ms = excluded.duration_ms;",
			-1,
			&pSqlStmt,
			NULL)) != SQLITE_OK)
	{
		LOGERR("SaveFileDurationMs: prepare failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, static_cast<int>(pFile->GetId()))) != SQLITE_OK)
	{
		LOGERR("SaveFileDurationMs: bind file_id failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_bind_int64(pSqlStmt, 2, nDurationMs)) != SQLITE_OK)
	{
		LOGERR("SaveFileDurationMs: bind duration_ms failed: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
	{
		LOGERR("SaveFileDurationMs: step failed: %d", nSqlRet);
	}
	else
	{
		bRet = true;
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}
	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}
	return bRet;
}
