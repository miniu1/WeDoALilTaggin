#ifndef SQLITE_TAG_STORE_H
#define SQLITE_TAG_STORE_H

#include "ITagStore.h"

#include <string>

class CSqliteTagStore : public ITagStore
{
public:
	CSqliteTagStore();
	explicit CSqliteTagStore(const char* pszDatabasePath);

	CSqliteTagStore(const CSqliteTagStore&)            = delete;
	CSqliteTagStore& operator=(const CSqliteTagStore&) = delete;

	void LoadAll(CTagStoreData& rData) override;
	void LoadAllTags(std::vector<PTag>& rTags) override;
	void LoadAllAttributes(
		std::vector<PAttr>&      rAttributes,
		const std::vector<PTag>& rTags) override;
	void LoadAllEntities(
		std::vector<PEntity>&     rEntities,
		const std::vector<PTag>&  rTags,
		const std::vector<PAttr>& rAttributes) override;
	void LoadAllFiles(
		std::vector<PFile>&         rFiles,
		const std::vector<PTag>&    rTags,
		const std::vector<PAttr>&   rAttributes,
		const std::vector<PEntity>& rEntities) override;

	void SaveTag(PTag pTag) override;
	bool SaveAttribute(PAttr pAttribute) override;
	bool DoesAttributeExist(PAttr pAttribute) override;

	bool SaveEntity(PEntity pEntity) override;
	bool DoesEntityExist(PEntity pEntity) override;

	bool SaveFile(PFile pFile) override;
	bool SaveFileTags(PFile pFile) override;
	bool SaveFileAttributes(PFile pFile) override;
	bool SaveFileEntities(PFile pFile) override;

	bool SaveEntityTags(PEntity pEntity) override;
	bool SaveEntityAttributes(PEntity pEntity) override;
	bool SaveEntitySubEntity(PEntity pParent, PEntity pSubEntity) override;

	bool RemoveFileTag(PFile pFile, PTag pTag) override;
	bool RemoveFileAttribute(PFile pFile, PAttr pAttr) override;
	bool RemoveFileEntity(PFile pFile, PEntity pEntity) override;

	bool DeleteFile(PFile pFile) override;
	bool DeleteAll() override;

	const char* DatabasePath() const override;
	void SetDatabasePath(const char* pszPath) override;

private:
	void PersistDatabasePathToSettings() const;

	std::string m_sDatabasePath;
};

#endif
