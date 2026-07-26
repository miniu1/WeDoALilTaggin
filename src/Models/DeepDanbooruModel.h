#ifndef DEEPDANBOORU_MODEL_H
#define DEEPDANBOORU_MODEL_H

#include <set>
#include <string>
#include <vector>

/* ========================================================================= */
/* =========================== CDeepDanbooruModel ========================== */
/* ========================================================================= */
/* Thin facade over CDeepDanbooruManager vocabulary / model metadata.
   Does not store tags - all loading and caches live in the manager. */
/* ========================================================================= */
class CDeepDanbooruModel
{
public:
	static CDeepDanbooruModel& instance();

	CDeepDanbooruModel(const CDeepDanbooruModel&)            = delete;
	CDeepDanbooruModel& operator=(const CDeepDanbooruModel&) = delete;

	void EnsureFresh();
	void Invalidate();
	void Reload();

	int  TagCount() const;
	const std::string& TagAt(int nIndex) const;
	bool ContainsTag(const std::string& sTag) const;
	bool IsExpandedTag(const std::string& sTag) const;
	bool HasModelBackup() const;

	const std::vector<std::string>& Tags() const;
	const std::set<std::string>&    TagSet() const;
	const std::set<std::string>&    BaselineTags() const;

	/* Sorted ASCII case-insensitive view for autocomplete. */
	const std::vector<std::string>& VocabularyTags() const;

	std::vector<std::string> ExpandedTags() const;
	std::vector<std::string> CatalogDiff(const std::set<std::string>& catalogTagNames) const;

	std::string TagsFilePath() const;
	bool        TagsFileExists() const;
	std::string ModelPath() const;
	bool        ModelFileExists() const;
	std::string ModelFingerprint() const;
	std::string VocabularyCacheKey() const;

private:
	CDeepDanbooruModel() = default;
};

#endif
