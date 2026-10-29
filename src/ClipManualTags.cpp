#include "ClipManualTags.h"

#include "Ai/AiThreadSafety.h"
#include "Ai/ClipModelBackend.h"
#include "File.h"
#include "Models/DeepDanbooruModel.h"
#include "TagFeedbackStore.h"
#include "TagManager.h"
#include "Util.h"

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
	CDeepDanbooruModel& ddModel = CDeepDanbooruModel::instance();
	ddModel.EnsureFresh();
	return ddModel.ContainsTag(sTagName);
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

	/* Snapshot path/tag pairs under the managers lock, then filter by
	   filesystem presence after unlock so wxFileExists does not block writers. */
	std::vector<ClipManualTagPair> candidates;
	{
		AiThreadSafety::Lock guard;
		const std::vector<PFile>& rFiles = TagManager::instance().files();
		for (size_t f = 0; f < rFiles.size(); ++f)
		{
			PFile pFile = rFiles[f];
			if (NULL == pFile)
			{
				continue;
			}

			/* TODO: consolidate CLIP manual-tag / feedback collection behind
			   CAiManager so media-kind filtering (and other per-model policy) is
			   applied in one place instead of duplicated here. */
			if (!CClipModelBackend::SupportsMediaKindStatic(pFile->GetMediaKind()))
			{
				continue;
			}

			const std::string sPath = pFile->GetFilePath();
			if (sPath.empty())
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
				candidates.push_back(pair);
			}
		}
	}

	for (size_t i = 0; i < candidates.size(); ++i)
	{
		const wxString sWxPath(candidates[i].sImagePath.c_str(), wxConvUTF8);
		if (!wxFileExists(sWxPath))
		{
			continue;
		}
		pairs.push_back(candidates[i]);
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
		TagFeedbackStore::instance().CollectSecondaryTrainSamples();

	/* TODO: consolidate CLIP manual-tag / feedback collection behind
	   CAiManager so media-kind filtering (and other per-model policy) is
	   applied in one place instead of duplicated here. */
	std::vector<TagFeedbackTrainRow> supportedSamples;
	for (size_t i = 0; i < result.acceptedSamples.size(); ++i)
	{
		if (CClipModelBackend::SupportsPathStatic(result.acceptedSamples[i].sImagePath))
		{
			supportedSamples.push_back(result.acceptedSamples[i]);
		}
	}
	result.acceptedSamples.swap(supportedSamples);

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
		out << FormatCsvField(row.sImagePath) << ','
			<< FormatCsvField(row.sTag) << ','
			<< row.fScore << ','
			<< FormatCsvField(row.sSource) << ",1\n";
	}

	return true;
}

void LogManualClipTagIfCandidate(PFile pFile, PTag pTag)
{
	if (NULL == pFile || NULL == pTag)
	{
		return;
	}

	/* TODO: consolidate CLIP manual-tag / feedback collection behind
	   CAiManager so media-kind filtering (and other per-model policy) is
	   applied in one place instead of duplicated here. */
	if (!CClipModelBackend::SupportsMediaKindStatic(pFile->GetMediaKind()))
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
