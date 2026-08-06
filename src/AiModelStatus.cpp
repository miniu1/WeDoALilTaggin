#include "AiModelStatus.h"

#include "Ai/AiThreadSafety.h"
#include "ClipInterrogator.h"
#include "ClipManualTags.h"
#include "ClipProfiles.h"
#include "DeepDanbooruConfig.h"
#include "Localization.h"
#include "Models/DeepDanbooruModel.h"
#include "TagManager.h"

#include <fstream>
#include <map>
#include <set>
#include <sstream>

namespace {

std::string ToUtf8(const wxString& sText)
{
	return std::string(sText.utf8_str());
}

std::string LocUtf8(STRING_ID eId)
{
	return ToUtf8(Localization::instance().GetString(eId));
}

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
		oss << ToUtf8(wxString::Format(
			Localization::instance().GetString(STRING_ID::STR_SETTINGS_AI_STATUS_MORE_FMT),
			static_cast<int>(rTags.size()) - nLimit));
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

std::string PresenceSuffix(bool bExists)
{
	return LocUtf8(bExists
		? STRING_ID::STR_SETTINGS_AI_STATUS_FOUND
		: STRING_ID::STR_SETTINGS_AI_STATUS_MISSING);
}

} // namespace

AiModelStatusSnapshot BuildAiModelStatusSnapshot()
{
	/* Hold managers lock for the whole snapshot so reference-returning getters
	   (TagManager::tags, vocabulary Tags, etc.) stay valid for this thread.
	   Callers must Format / CallAfter only after this returns (lock released). */
	AiThreadSafety::Lock guard;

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
	Localization& Loc = Localization::instance();
	for (std::map<std::string, int>::const_iterator it = exemplarCounts.begin();
		it != exemplarCounts.end();
		++it)
	{
		snapshot.manualExemplarSummaries.push_back(ToUtf8(wxString::Format(
			Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_IMAGES_FMT),
			wxString::FromUTF8(it->first.c_str()),
			it->second)));
	}

	switch (cfg.InterrogateBackendMode())
	{
	case InterrogateBackend::DanbooruOnly:
		snapshot.sInterrogateBackend = LocUtf8(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_DD);
		break;
	case InterrogateBackend::ClipOnly:
		snapshot.sInterrogateBackend = LocUtf8(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_CLIP);
		break;
	default:
		snapshot.sInterrogateBackend = LocUtf8(STRING_ID::STR_SETTINGS_INTERROGATE_BACKEND_BOTH);
		break;
	}

	if (!snapshot.bModelExists)
	{
		snapshot.diagnosticLines.push_back(
			LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_MODEL_MISSING));
	}
	if (!snapshot.bModelBackupExists)
	{
		snapshot.diagnosticLines.push_back(
			LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_NO_BACKUP));
	}
	if (0 == snapshot.nClipCandidateCount)
	{
		snapshot.diagnosticLines.push_back(
			LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_CLIP_EMPTY));
		if (0 == snapshot.nExpandedTagCount && snapshot.catalogOnlyTags.empty())
		{
			snapshot.diagnosticLines.push_back(
				LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_ADD_CUSTOM));
		}
	}
	if (!snapshot.bClipScriptExists)
	{
		snapshot.diagnosticLines.push_back(
			LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_INTERROGATE_PY));
	}
	if (snapshot.nManualExemplarPairCount > 0)
	{
		snapshot.diagnosticLines.push_back(
			LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_MANUAL_ACTIVE));
	}
	else if (snapshot.nClipCandidateCount > 0)
	{
		snapshot.diagnosticLines.push_back(
			LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_NO_EXEMPLARS));
	}
	if (InterrogateBackend::DanbooruOnly == cfg.InterrogateBackendMode())
	{
		snapshot.diagnosticLines.push_back(
			LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_DD_ONLY));
	}

	return snapshot;
}

std::string FormatAiModelStatusReport(const AiModelStatusSnapshot& snapshot)
{
	Localization& Loc = Localization::instance();
	std::ostringstream oss;

	oss << LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_SECTION_DD) << '\n';
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_MODEL_FMT),
		wxString::FromUTF8(snapshot.sModelPath.c_str()),
		wxString::FromUTF8(PresenceSuffix(snapshot.bModelExists).c_str())));
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_TAGS_TXT_FMT),
		snapshot.nTagsTxtCount));
	oss << LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_BASELINE_LABEL);
	if (snapshot.bModelBackupExists)
	{
		oss << ToUtf8(wxString::Format(
			Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_BASE_TAGS_FMT),
			snapshot.nBaseTagCount));
	}
	else
	{
		oss << LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_BASELINE_MISSING);
	}
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_EXPANDED_COUNT_FMT),
		snapshot.nExpandedTagCount));
	if (!snapshot.expandedTags.empty())
	{
		oss << LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_EXPANDED_VOCAB);
		AppendTagList(oss, snapshot.expandedTags, 64);
	}
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_LAST_TRAIN_FMT),
		wxString::FromUTF8(snapshot.sLastTrainMode.c_str())));

	if (!snapshot.catalogOnlyTags.empty())
	{
		oss << ToUtf8(wxString::Format(
			Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_CATALOG_ONLY_FMT),
			snapshot.catalogOnlyTags.size()));
		AppendTagList(oss, snapshot.catalogOnlyTags, 32);
	}

	oss << '\n' << LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_SECTION_CLIP) << '\n';
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_BACKEND_FMT),
		wxString::FromUTF8(snapshot.sInterrogateBackend.c_str())));
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_CLIP_MODEL_FMT),
		wxString::FromUTF8(snapshot.sClipModel.c_str()),
		wxString::FromUTF8(snapshot.sClipPretrained.c_str())));
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_FILTER_PROFILE_FMT),
		wxString::FromUTF8(snapshot.sClipProfileName.c_str())));
	if (!snapshot.sClipProfileDescription.empty())
	{
		oss << ToUtf8(wxString::Format(
			Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_PROFILE_DESC_FMT),
			wxString::FromUTF8(snapshot.sClipProfileDescription.c_str())));
	}
	oss << '\n';
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_FILTER_PARAMS_FMT),
		static_cast<double>(snapshot.fClipPrototypeFloor),
		static_cast<double>(snapshot.fClipRelativeMargin),
		static_cast<double>(snapshot.fClipAmbiguitySpread)));
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_SCRIPT_FMT),
		wxString::FromUTF8(snapshot.sClipScriptPath.c_str()),
		wxString::FromUTF8(PresenceSuffix(snapshot.bClipScriptExists).c_str())));
	if (!snapshot.sClipLoraPath.empty())
	{
		const std::string sLoraSuffix = LocUtf8(snapshot.bClipLoraExists
			? STRING_ID::STR_SETTINGS_AI_STATUS_LORA_LOADED
			: STRING_ID::STR_SETTINGS_AI_STATUS_LORA_FILE_MISSING);
		oss << ToUtf8(wxString::Format(
			Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_LORA_PATH_FMT),
			wxString::FromUTF8(snapshot.sClipLoraPath.c_str()),
			wxString::FromUTF8(sLoraSuffix.c_str())));
	}
	else
	{
		oss << LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_LORA_NONE);
	}
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_CLIP_CANDIDATES_FMT),
		snapshot.nClipCandidateCount));
	oss << ToUtf8(wxString::Format(
		Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_MANUAL_PAIRS_FMT),
		snapshot.nManualExemplarPairCount));
	if (!snapshot.manualExemplarSummaries.empty())
	{
		oss << LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_EXEMPLARS_BY_TAG);
		AppendTagList(oss, snapshot.manualExemplarSummaries, 32);
	}
	if (!snapshot.clipCandidateTags.empty())
	{
		oss << LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_CLIP_VOCAB);
		AppendTagList(oss, snapshot.clipCandidateTags, 64);
	}

	if (!snapshot.diagnosticLines.empty())
	{
		oss << '\n' << LocUtf8(STRING_ID::STR_SETTINGS_AI_STATUS_SECTION_DIAG) << '\n';
		for (size_t i = 0; i < snapshot.diagnosticLines.size(); ++i)
		{
			oss << ToUtf8(wxString::Format(
				Loc.GetString(STRING_ID::STR_SETTINGS_AI_STATUS_DIAG_ITEM_FMT),
				wxString::FromUTF8(snapshot.diagnosticLines[i].c_str())));
		}
	}

	return oss.str();
}
