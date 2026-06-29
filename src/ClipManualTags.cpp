#include "ClipManualTags.h"

#include "File.h"
#include "TagFeedbackStore.h"
#include "TagManager.h"

#include <fstream>
#include <map>
#include <set>

#include <wx/filefn.h>

namespace {

std::string JsonEscape(const std::string& sText)
{
	std::string sOut;
	sOut.reserve(sText.size() + 8);
	for (size_t i = 0; i < sText.size(); ++i)
	{
		const char c = sText[i];
		if ('"' == c || '\\' == c)
		{
			sOut += '\\';
		}
		sOut += c;
	}
	return sOut;
}

bool TagNameExistsInProjectTagsFile(const std::string& sTagName)
{
	const std::string sTagsPath = DeepDanbooruConfig::instance().TagsFilePath();
	std::ifstream in(sTagsPath.c_str());
	if (!in)
	{
		return false;
	}
	std::string sLine;
	while (std::getline(in, sLine))
	{
		while (!sLine.empty()
			&& ('\r' == sLine.back() || ' ' == sLine.back() || '\t' == sLine.back()))
		{
			sLine.pop_back();
		}
		if (sLine == sTagName)
		{
			return true;
		}
	}
	return false;
}

bool IsClipCandidateTagImpl(const DeepDanbooruConfig& cfg, const std::string& sTag)
{
	if (sTag.empty())
	{
		return false;
	}
	return cfg.IsExpandedTag(sTag) || !TagNameExistsInProjectTagsFile(sTag);
}

std::string PairKey(const std::string& sImagePath, const std::string& sTag)
{
	return sImagePath + '\0' + sTag;
}

} // namespace

bool IsClipCandidateTag(const DeepDanbooruConfig& cfg, const std::string& sTag)
{
	return IsClipCandidateTagImpl(cfg, sTag);
}

std::vector<ClipManualTagPair> CollectManualClipTagPairs(const DeepDanbooruConfig& cfg)
{
	std::vector<ClipManualTagPair> pairs;
	std::set<std::string>          seen;

	const std::vector<PFile>& rFiles = TagManager::instance().files();
	for (size_t f = 0; f < rFiles.size(); ++f)
	{
		PFile pFile = rFiles[f];
		if (NULL == pFile)
		{
			continue;
		}

		const std::string sPath = pFile->GetFilePath();
		if (sPath.empty())
		{
			continue;
		}
		const wxString sWxPath(sPath.c_str(), wxConvUTF8);
		if (!wxFileExists(sWxPath))
		{
			continue;
		}

		const std::vector<PTag>& rTags = pFile->getTags();
		for (size_t t = 0; t < rTags.size(); ++t)
		{
			if (NULL == rTags[t])
			{
				continue;
			}
			const std::string sTag = rTags[t]->getName();
			if (!IsClipCandidateTagImpl(cfg, sTag))
			{
				continue;
			}

			const std::string sKey = PairKey(sPath, sTag);
			if (seen.find(sKey) != seen.end())
			{
				continue;
			}
			seen.insert(sKey);

			ClipManualTagPair pair;
			pair.sImagePath = sPath;
			pair.sTag       = sTag;
			pairs.push_back(pair);
		}
	}

	return pairs;
}

bool WriteClipExemplarManifest(
	const std::string&                    sPath,
	const std::vector<ClipManualTagPair>& rPairs)
{
	std::ofstream out(sPath.c_str());
	if (!out)
	{
		return false;
	}

	out << "{\"pairs\":[";
	for (size_t i = 0; i < rPairs.size(); ++i)
	{
		if (i > 0)
		{
			out << ',';
		}
		out << "{\"image\":\"" << JsonEscape(rPairs[i].sImagePath) << "\","
			<< "\"tag\":\"" << JsonEscape(rPairs[i].sTag) << "\"}";
	}
	out << "]}";
	return true;
}

TagFeedbackTrainCollection CollectMergedClipTrainSamples()
{
	TagFeedbackTrainCollection result =
		TagFeedbackStore::instance().CollectClipTrainSamples();

	std::set<std::string> seen;
	for (size_t i = 0; i < result.acceptedSamples.size(); ++i)
	{
		const TagFeedbackTrainRow& row = result.acceptedSamples[i];
		seen.insert(PairKey(row.sImagePath, row.sTag));
	}

	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	const std::vector<ClipManualTagPair> manualPairs = CollectManualClipTagPairs(cfg);
	for (size_t i = 0; i < manualPairs.size(); ++i)
	{
		const std::string sKey =
			PairKey(manualPairs[i].sImagePath, manualPairs[i].sTag);
		if (seen.find(sKey) != seen.end())
		{
			continue;
		}
		seen.insert(sKey);

		TagFeedbackTrainRow row;
		row.sImagePath = manualPairs[i].sImagePath;
		row.sTag       = manualPairs[i].sTag;
		row.fScore     = 1.0f;
		row.sSource    = "manual";
		result.acceptedSamples.push_back(row);
	}

	return result;
}

bool ExportMergedClipTrainCsv(const std::string& sOutputPath)
{
	const TagFeedbackTrainCollection collection = CollectMergedClipTrainSamples();

	std::ofstream out(sOutputPath.c_str());
	if (!out)
	{
		return false;
	}

	out << "image_path,tag,score,model_source,accepted\n";
	for (size_t i = 0; i < collection.acceptedSamples.size(); ++i)
	{
		const TagFeedbackTrainRow& row = collection.acceptedSamples[i];
		out << row.sImagePath << ','
			<< row.sTag << ','
			<< row.fScore << ','
			<< row.sSource << ",1\n";
	}

	return true;
}

void LogManualClipTagIfCandidate(PFile pFile, PTag pTag)
{
	if (NULL == pFile || NULL == pTag)
	{
		return;
	}

	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	const std::string sTag = pTag->getName();
	if (!IsClipCandidateTagImpl(cfg, sTag))
	{
		return;
	}

	const std::string sPath = pFile->GetFilePath();
	if (sPath.empty())
	{
		return;
	}

	const int nSession = TagFeedbackStore::instance().BeginFeedbackSession();
	TagFeedbackStore::instance().Log(sPath, sTag, 1.0f, "manual", true, nSession);
}
