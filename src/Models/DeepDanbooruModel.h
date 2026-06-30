#ifndef DEEPDANBOORU_MODEL_H
#define DEEPDANBOORU_MODEL_H

#include <map>
#include <set>
#include <string>
#include <vector>

#include <wx/datetime.h>

/* ========================================================================= */
/* =========================== CDeepDanbooruModel ========================== */
/* ========================================================================= */
/* Cached in-memory DeepDanbooru vocabulary and model metadata. Reloads from
   disk only when tags.txt, tags.txt.model_backup, or the model .h5 changes
   (or after explicit Invalidate / Reload). No wx UI — MVC Model layer. */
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

	const std::vector<std::string>& Tags() const { return m_tags; }
	const std::set<std::string>&    TagSet() const { return m_tagSet; }
	const std::set<std::string>&    BaselineTags() const { return m_baselineTags; }

	std::vector<std::string> ExpandedTags() const;
	std::vector<std::string> CatalogDiff(const std::set<std::string>& catalogTagNames) const;

	std::string TagsFilePath() const { return m_sTagsPath; }
	bool        TagsFileExists() const { return m_bTagsFileExists; }
	std::string ModelPath() const { return m_sModelPath; }
	bool        ModelFileExists() const { return m_bModelFileExists; }
	std::string ModelFingerprint() const;

private:
	CDeepDanbooruModel();

	bool NeedsReload() const;
	void LoadFromDisk();

	static std::string TrimTagLine(std::string sLine);
	static wxDateTime  FileModTime(const std::string& sPath);

	bool        m_bLoaded;
	bool        m_bInvalidated;
	std::string m_sCachedRoot;
	std::string m_sCachedProject;

	std::string m_sTagsPath;
	std::string m_sBackupPath;
	std::string m_sModelPath;
	wxDateTime  m_tagsMtime;
	wxDateTime  m_backupMtime;
	wxDateTime  m_modelMtime;

	bool m_bTagsFileExists;
	bool m_bBackupFileExists;
	bool m_bModelFileExists;

	std::vector<std::string>   m_tags;
	std::set<std::string>      m_tagSet;
	std::set<std::string>      m_baselineTags;
	std::map<std::string, int> m_tagToIndex;
};

#endif
