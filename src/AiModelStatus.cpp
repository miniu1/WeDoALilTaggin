#include "AiModelStatus.h"

#include "ClipInterrogator.h"
#include "ClipManualTags.h"
#include "ClipProfiles.h"
#include "DeepDanbooruConfig.h"
#include "Models/DeepDanbooruModel.h"
#include "TagManager.h"

#include <fstream>
#include <map>
#include <set>
#include <sstream>

namespace {

void AppendTagList(std::ostringstream& oss, const std::vector<std::string>& rTags, int nMaxLines)
{
	const int nLimit = (nMaxLines > 0 && static_cast<int>(rTags.size()) > nMaxLines)
		? nMaxLines
		: static_cast<int>(rTags.size());
	for (int i = 0; i < nLimit; ++i)
	{
		oss << "  - " << rTags[static_cast<size_t>(i)] << '\n';
	}
	if (static_cast<int>(rTags.size()) > nLimit)
	{
		oss << "  ... (" << (static_cast<int>(rTags.size()) - nLimit) << " more)\n";
	}
}

std::string ClipScriptPath(const DeepDanbooruConfig& cfg)
{
	std::string sDir = Clip::ResolveScriptsDirectory(cfg);
	if (sDir.empty())
	{
		return std::string();
	}
	if ('/' != sDir.back() && '\\' != sDir.back())
	{
		sDir += "/";
	}
	sDir += "interrogate.py";
	return sDir;
}

} // namespace

AiModelStatusSnapshot BuildAiModelStatusSnapshot()
{
	AiModelStatusSnapshot snapshot;
	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.EnsureDefaults();

	CDeepDanbooruModel& ddModel = CDeepDanbooruModel::instance();
	ddModel.EnsureFresh();

	snapshot.sModelPath     = ddModel.ModelPath();
	snapshot.bModelExists   = ddModel.ModelFileExists();
	snapshot.sLastTrainMode = cfg.LastTrainModeLabel();

	snapshot.bModelBackupExists = ddModel.HasModelBackup();
	snapshot.nTagsTxtCount      = ddModel.TagCount();
	snapshot.nBaseTagCount      = static_cast<int>(ddModel.BaselineTags().size());
	snapshot.expandedTags       = ddModel.ExpandedTags();
	snapshot.nExpandedTagCount  = static_cast<int>(snapshot.expandedTags.size());

	std::set<std::string> catalogTagNames;
	const std::vector<PTag>& rCatalogTags = TagManager::instance().tags();
	for (size_t i = 0; i < rCatalogTags.size(); ++i)
	{
		if (NULL != rCatalogTags[i])
		{
			catalogTagNames.insert(rCatalogTags[i]->getName());
		}
	}

	snapshot.catalogOnlyTags = ddModel.CatalogDiff(catalogTagNames);

	snapshot.sClipModel      = cfg.ClipModelName();
	snapshot.sClipPretrained = cfg.ClipPretrainedName();
	snapshot.sClipScriptPath = ClipScriptPath(cfg);
	{
		std::ifstream scriptCheck(snapshot.sClipScriptPath.c_str());
		snapshot.bClipScriptExists = scriptCheck.good();
	}
	snapshot.sClipLoraPath = cfg.ClipLoraPath();
	if (!snapshot.sClipLoraPath.empty())
	{
		std::ifstream loraCheck(snapshot.sClipLoraPath.c_str());
		snapshot.bClipLoraExists = loraCheck.good();
	}

	{
		const std::string sScriptsDir = Clip::ResolveScriptsDirectory(cfg);
		const ClipInterrogationProfile profile =
			ResolveClipProfile(sScriptsDir, cfg.ClipModelName());
		snapshot.sClipProfileName        = profile.sProfileName;
		snapshot.sClipProfileDescription = profile.sDescription;
		snapshot.fClipPrototypeFloor     = profile.fPrototypeFloor;
		snapshot.fClipRelativeMargin     = profile.fRelativeMargin;
		snapshot.fClipAmbiguitySpread    = profile.fAmbiguitySpread;
	}

	snapshot.clipCandidateTags   = Clip::BuildTagList(cfg);
	snapshot.nClipCandidateCount = static_cast<int>(snapshot.clipCandidateTags.size());

	const std::vector<ClipManualTagPair> manualPairs = CollectManualClipTagPairs(cfg);
	snapshot.nManualExemplarPairCount = static_cast<int>(manualPairs.size());
	std::map<std::string, int> exemplarCounts;
	for (size_t i = 0; i < manualPairs.size(); ++i)
	{
		++exemplarCounts[manualPairs[i].sTag];
	}
	for (std::map<std::string, int>::const_iterator it = exemplarCounts.begin();
		it != exemplarCounts.end();
		++it)
	{
		std::ostringstream line;
		line << it->first << " (" << it->second << " image(s))";
		snapshot.manualExemplarSummaries.push_back(line.str());
	}

	switch (cfg.InterrogateBackendMode())
	{
	case InterrogateBackend::DanbooruOnly:
		snapshot.sInterrogateBackend = "Danbooru only";
		break;
	case InterrogateBackend::ClipOnly:
		snapshot.sInterrogateBackend = "CLIP only";
		break;
	default:
		snapshot.sInterrogateBackend = "Hybrid (Danbooru + CLIP)";
		break;
	}

	if (!snapshot.bModelExists)
	{
		snapshot.diagnosticLines.push_back(
			"DeepDanbooru model file not found — Danbooru interrogation will fail.");
	}
	if (!snapshot.bModelBackupExists)
	{
		snapshot.diagnosticLines.push_back(
			"No tags.txt.model_backup snapshot — expanded/custom tags cannot be detected until the first custom tag is synced for training.");
	}
	if (0 == snapshot.nClipCandidateCount)
	{
		snapshot.diagnosticLines.push_back(
			"CLIP candidate tag list is empty — CLIP interrogation will return no suggestions.");
		if (0 == snapshot.nExpandedTagCount && snapshot.catalogOnlyTags.empty())
		{
			snapshot.diagnosticLines.push_back(
				"Add custom tags to your catalog or train DeepDanbooru with new tags to populate CLIP candidates.");
		}
	}
	if (!snapshot.bClipScriptExists)
	{
		snapshot.diagnosticLines.push_back(
			"interrogate.py not found — rebuild the app or set the CLIP scripts folder.");
	}
	if (snapshot.nManualExemplarPairCount > 0)
	{
		snapshot.diagnosticLines.push_back(
			"Manual-tag CLIP prototypes are active — interrogation compares against your tagged exemplar images.");
	}
	else if (snapshot.nClipCandidateCount > 0)
	{
		snapshot.diagnosticLines.push_back(
			"No manual exemplars yet — tag files with custom tags to teach CLIP from your examples.");
	}
	if (InterrogateBackend::DanbooruOnly == cfg.InterrogateBackendMode())
	{
		snapshot.diagnosticLines.push_back(
			"Interrogation backend is Danbooru only — CLIP is disabled.");
	}

	return snapshot;
}

std::string FormatAiModelStatusReport(const AiModelStatusSnapshot& snapshot)
{
	std::ostringstream oss;
	oss << "=== DeepDanbooru ===\n";
	oss << "Model: " << snapshot.sModelPath;
	oss << (snapshot.bModelExists ? " (found)\n" : " (missing)\n");
	oss << "tags.txt: " << snapshot.nTagsTxtCount << " tag(s)\n";
	oss << "Baseline snapshot (tags.txt.model_backup): ";
	oss << (snapshot.bModelBackupExists
		? std::to_string(snapshot.nBaseTagCount) + " base tag(s)\n"
		: "missing\n");
	oss << "Expanded/custom tags (in tags.txt, not in baseline): "
		<< snapshot.nExpandedTagCount << '\n';
	if (!snapshot.expandedTags.empty())
	{
		oss << "Expanded vocabulary:\n";
		AppendTagList(oss, snapshot.expandedTags, 64);
	}
	oss << "Last training mode: " << snapshot.sLastTrainMode << '\n';

	if (!snapshot.catalogOnlyTags.empty())
	{
		oss << "Catalog-only tags (Taggin DB, not yet in tags.txt): "
			<< snapshot.catalogOnlyTags.size() << '\n';
		AppendTagList(oss, snapshot.catalogOnlyTags, 32);
	}

	oss << "\n=== CLIP sidecar ===\n";
	oss << "Backend: " << snapshot.sInterrogateBackend << '\n';
	oss << "Model: " << snapshot.sClipModel << " / " << snapshot.sClipPretrained << '\n';
	oss << "Filter profile: " << snapshot.sClipProfileName;
	if (!snapshot.sClipProfileDescription.empty())
	{
		oss << " — " << snapshot.sClipProfileDescription;
	}
	oss << '\n';
	oss << "  prototype_floor=" << snapshot.fClipPrototypeFloor
		<< "  relative_margin=" << snapshot.fClipRelativeMargin
		<< "  ambiguity_spread=" << snapshot.fClipAmbiguitySpread << '\n';
	oss << "Script: " << snapshot.sClipScriptPath;
	oss << (snapshot.bClipScriptExists ? " (found)\n" : " (missing)\n");
	if (!snapshot.sClipLoraPath.empty())
	{
		oss << "LoRA adapter: " << snapshot.sClipLoraPath;
		oss << (snapshot.bClipLoraExists ? " (loaded on next CLIP run)\n" : " (path set, file missing)\n");
	}
	else
	{
		oss << "LoRA adapter: none (zero-shot OpenCLIP only)\n";
	}
	oss << "CLIP candidate tags (scored at interrogation): "
		<< snapshot.nClipCandidateCount << '\n';
	oss << "Manual-tag exemplar pairs (prototype matching): "
		<< snapshot.nManualExemplarPairCount << '\n';
	if (!snapshot.manualExemplarSummaries.empty())
	{
		oss << "Exemplars by tag:\n";
		AppendTagList(oss, snapshot.manualExemplarSummaries, 32);
	}
	if (!snapshot.clipCandidateTags.empty())
	{
		oss << "CLIP vocabulary:\n";
		AppendTagList(oss, snapshot.clipCandidateTags, 64);
	}

	if (!snapshot.diagnosticLines.empty())
	{
		oss << "\n=== Diagnostics ===\n";
		for (size_t i = 0; i < snapshot.diagnosticLines.size(); ++i)
		{
			oss << "- " << snapshot.diagnosticLines[i] << '\n';
		}
	}

	return oss.str();
}
