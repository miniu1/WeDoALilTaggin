#include "DeepDanbooruModel.h"

#include "DeepDanbooru.h"

CDeepDanbooruModel& CDeepDanbooruModel::instance()
{
	static CDeepDanbooruModel sModel;
	return sModel;
}

void CDeepDanbooruModel::EnsureFresh()
{
	CDeepDanbooruManager::instance().EnsureVocabularyFresh();
}

void CDeepDanbooruModel::Invalidate()
{
	CDeepDanbooruManager::instance().InvalidateVocabularyCache();
}

void CDeepDanbooruModel::Reload()
{
	CDeepDanbooruManager::instance().ReloadVocabulary();
}

int CDeepDanbooruModel::TagCount() const
{
	return CDeepDanbooruManager::instance().TagCount();
}

const std::string& CDeepDanbooruModel::TagAt(int nIndex) const
{
	return CDeepDanbooruManager::instance().TagAt(nIndex);
}

bool CDeepDanbooruModel::ContainsTag(const std::string& sTag) const
{
	return CDeepDanbooruManager::instance().ContainsTag(sTag);
}

bool CDeepDanbooruModel::IsExpandedTag(const std::string& sTag) const
{
	return CDeepDanbooruManager::instance().IsExpandedTag(sTag);
}

bool CDeepDanbooruModel::HasModelBackup() const
{
	return CDeepDanbooruManager::instance().HasModelBackup();
}

const std::vector<std::string>& CDeepDanbooruModel::Tags() const
{
	return CDeepDanbooruManager::instance().Tags();
}

const std::set<std::string>& CDeepDanbooruModel::TagSet() const
{
	return CDeepDanbooruManager::instance().TagSet();
}

const std::set<std::string>& CDeepDanbooruModel::BaselineTags() const
{
	return CDeepDanbooruManager::instance().BaselineTags();
}

const std::vector<std::string>& CDeepDanbooruModel::VocabularyTags() const
{
	return CDeepDanbooruManager::instance().VocabularyTags();
}

std::vector<std::string> CDeepDanbooruModel::ExpandedTags() const
{
	return CDeepDanbooruManager::instance().ExpandedTags();
}

std::vector<std::string> CDeepDanbooruModel::CatalogDiff(
	const std::set<std::string>& catalogTagNames) const
{
	return CDeepDanbooruManager::instance().CatalogDiff(catalogTagNames);
}

std::string CDeepDanbooruModel::TagsFilePath() const
{
	return CDeepDanbooruManager::instance().TagsFilePath();
}

bool CDeepDanbooruModel::TagsFileExists() const
{
	return CDeepDanbooruManager::instance().TagsFileExists();
}

std::string CDeepDanbooruModel::ModelPath() const
{
	return CDeepDanbooruManager::instance().ModelPath();
}

bool CDeepDanbooruModel::ModelFileExists() const
{
	return CDeepDanbooruManager::instance().ModelFileExists();
}

std::string CDeepDanbooruModel::ModelFingerprint() const
{
	return CDeepDanbooruManager::instance().ModelFingerprint();
}

std::string CDeepDanbooruModel::VocabularyCacheKey() const
{
	return CDeepDanbooruManager::instance().VocabularyCacheKey();
}
