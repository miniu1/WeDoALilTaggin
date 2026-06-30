#include "DeepDanbooruModel.h"

#include "DeepDanbooruConfig.h"

#include <wx/filename.h>

#include <fstream>
#include <sstream>

namespace {

const std::string& EmptyTagName()
{
	static const std::string sEmpty;
	return sEmpty;
}

} // namespace

CDeepDanbooruModel& CDeepDanbooruModel::instance()
{
	static CDeepDanbooruModel sModel;
	return sModel;
}

CDeepDanbooruModel::CDeepDanbooruModel()
	: m_bLoaded(false)
	, m_bInvalidated(true)
	, m_bTagsFileExists(false)
	, m_bBackupFileExists(false)
	, m_bModelFileExists(false)
{
}

std::string CDeepDanbooruModel::TrimTagLine(std::string sLine)
{
	while (!sLine.empty()
		&& ('\r' == sLine.back() || '\n' == sLine.back() || ' ' == sLine.back() || '\t' == sLine.back()))
	{
		sLine.pop_back();
	}
	return sLine;
}

wxDateTime CDeepDanbooruModel::FileModTime(const std::string& sPath)
{
	const wxString sWxPath(sPath.c_str(), wxConvUTF8);
	if (!wxFileExists(sWxPath))
	{
		return wxDateTime();
	}
	return wxFileModificationTime(sWxPath);
}

void CDeepDanbooruModel::Invalidate()
{
	m_bInvalidated = true;
}

void CDeepDanbooruModel::EnsureFresh()
{
	if (NeedsReload())
	{
		Reload();
	}
}

void CDeepDanbooruModel::Reload()
{
	LoadFromDisk();
	m_bLoaded      = true;
	m_bInvalidated = false;
}

bool CDeepDanbooruModel::NeedsReload() const
{
	if (m_bInvalidated || !m_bLoaded)
	{
		return true;
	}

	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	if (m_sCachedRoot != cfg.RootDir() || m_sCachedProject != cfg.ProjectName())
	{
		return true;
	}

	const std::string sTagsPath   = cfg.TagsFilePath();
	const std::string sBackupPath = sTagsPath + ".model_backup";
	const std::string sModelPath  = cfg.ModelPath();

	if (sTagsPath != m_sTagsPath || sBackupPath != m_sBackupPath || sModelPath != m_sModelPath)
	{
		return true;
	}

	return FileModTime(sTagsPath) != m_tagsMtime
		|| FileModTime(sBackupPath) != m_backupMtime
		|| FileModTime(sModelPath) != m_modelMtime;
}

void CDeepDanbooruModel::LoadFromDisk()
{
	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	m_sCachedRoot    = cfg.RootDir();
	m_sCachedProject = cfg.ProjectName();
	m_sTagsPath      = cfg.TagsFilePath();
	m_sBackupPath    = m_sTagsPath + ".model_backup";

	const DeepDanbooruProjectModelInfo modelInfo = cfg.ResolveProjectModel();
	m_sModelPath       = modelInfo.sModelPath;
	m_bModelFileExists = modelInfo.bModelFileExists;

	m_tags.clear();
	m_tagSet.clear();
	m_tagToIndex.clear();
	m_baselineTags.clear();

	m_tagsMtime   = FileModTime(m_sTagsPath);
	m_backupMtime = FileModTime(m_sBackupPath);
	m_modelMtime  = FileModTime(m_sModelPath);

	{
		std::ifstream in(m_sTagsPath.c_str());
		m_bTagsFileExists = in.good();
		if (in)
		{
			std::string sLine;
			while (std::getline(in, sLine))
			{
				sLine = TrimTagLine(sLine);
				if (!sLine.empty())
				{
					m_tagToIndex[sLine] = static_cast<int>(m_tags.size());
					m_tags.push_back(sLine);
					m_tagSet.insert(sLine);
				}
			}
		}
	}

	{
		std::ifstream backupIn(m_sBackupPath.c_str());
		m_bBackupFileExists = backupIn.good();
		if (backupIn)
		{
			std::string sLine;
			while (std::getline(backupIn, sLine))
			{
				sLine = TrimTagLine(sLine);
				if (!sLine.empty())
				{
					m_baselineTags.insert(sLine);
				}
			}
		}
	}
}

int CDeepDanbooruModel::TagCount() const
{
	return static_cast<int>(m_tags.size());
}

const std::string& CDeepDanbooruModel::TagAt(int nIndex) const
{
	if (nIndex < 0 || nIndex >= static_cast<int>(m_tags.size()))
	{
		return EmptyTagName();
	}
	return m_tags[static_cast<size_t>(nIndex)];
}

bool CDeepDanbooruModel::ContainsTag(const std::string& sTag) const
{
	return m_tagSet.find(sTag) != m_tagSet.end();
}

bool CDeepDanbooruModel::HasModelBackup() const
{
	return !m_baselineTags.empty();
}

bool CDeepDanbooruModel::IsExpandedTag(const std::string& sTag) const
{
	if (m_baselineTags.empty())
	{
		return false;
	}
	return m_baselineTags.find(sTag) == m_baselineTags.end();
}

std::vector<std::string> CDeepDanbooruModel::ExpandedTags() const
{
	std::vector<std::string> expanded;
	if (!HasModelBackup())
	{
		return expanded;
	}
	for (size_t i = 0; i < m_tags.size(); ++i)
	{
		if (IsExpandedTag(m_tags[i]))
		{
			expanded.push_back(m_tags[i]);
		}
	}
	return expanded;
}

std::vector<std::string> CDeepDanbooruModel::CatalogDiff(
	const std::set<std::string>& catalogTagNames) const
{
	std::vector<std::string> catalogOnly;
	for (std::set<std::string>::const_iterator it = catalogTagNames.begin();
		it != catalogTagNames.end();
		++it)
	{
		if (m_tagSet.find(*it) == m_tagSet.end())
		{
			catalogOnly.push_back(*it);
		}
	}
	return catalogOnly;
}

std::string CDeepDanbooruModel::ModelFingerprint() const
{
	std::ostringstream ss;
	ss << m_sModelPath;
	if (m_bModelFileExists && m_modelMtime.IsValid())
	{
		ss << '|' << m_modelMtime.FormatISOCombined().ToStdString();
	}
	else
	{
		ss << "|missing";
	}
	return ss.str();
}
