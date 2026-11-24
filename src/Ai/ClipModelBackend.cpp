#include "Ai/ClipModelBackend.h"

#include "Ai/AiTypeAdapters.h"
#include "ClipInterrogator.h"
#include "ClipManualTags.h"
#include "DeepDanbooruConfig.h"

namespace {

const std::vector<PFile> s_emptyFiles;
const std::vector<PTag>  s_emptyTags;

} /* anonymous namespace */

std::string CClipModelBackend::Id() const
{
	return "clip";
}

EAiBackendRole CClipModelBackend::Role() const
{
	return EAiBackendRole::Secondary;
}

bool CClipModelBackend::SupportsMediaKind(EMediaKind eKind) const
{
	return SupportsMediaKindStatic(eKind);
}

bool CClipModelBackend::SupportsMediaKindStatic(EMediaKind eKind)
{
	return EMediaKind::Image == eKind;
}

bool CClipModelBackend::SupportsPathStatic(const std::string& sPath)
{
	return SupportsMediaKindStatic(MediaFileType::ClassifyMediaPath(sPath));
}

IAiModelInterrogationBackend* CClipModelBackend::Interrogation()
{
	return this;
}

const IAiModelInterrogationBackend* CClipModelBackend::Interrogation() const
{
	return this;
}

IAiModelTrainingBackend* CClipModelBackend::Training()
{
	return this;
}

const IAiModelTrainingBackend* CClipModelBackend::Training() const
{
	return this;
}

IAiModelVocabularyBackend* CClipModelBackend::Vocabulary()
{
	return NULL;
}

const IAiModelVocabularyBackend* CClipModelBackend::Vocabulary() const
{
	return NULL;
}

CInterrogateImageResult CClipModelBackend::Interrogate(File* pFile)
{
	CInterrogateImageResult result;
	std::vector<DeepDanbooruTagSuggestion> below;
	const std::vector<DeepDanbooruTagSuggestion> raw =
		Clip::InterrogateImageEx(pFile, &below);
	result.suggestions = AiTypeAdapters::ToNeutral(raw);
	result.belowThresholdDebug = AiTypeAdapters::ToNeutral(below);

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	if (cfg.ClipInterrogateDebug() && !below.empty())
	{
		result.fDebugThreshold = cfg.ClipThreshold();
	}
	else
	{
		result.fDebugThreshold = 0.0f;
	}
	return result;
}

CLocalizeTagsResult CClipModelBackend::LocalizeTags(
	File* /*pFile*/,
	const std::vector<std::string>& /*rTagNames*/)
{
	/* Phase 1: CLIP has no spatial CAM path. */
	return CLocalizeTagsResult();
}

bool CClipModelBackend::OwnsTag(const std::string& sTag) const
{
	return DeepDanbooruConfig::instance().IsExpandedTag(sTag);
}

CAiTrainPreview CClipModelBackend::BuildCatalogTrainPreview() const
{
	return CAiTrainPreview();
}

CAiSecondaryTrainPreview CClipModelBackend::BuildFeedbackTrainPreview() const
{
	return Clip::BuildTrainLoraPreview();
}

bool CClipModelBackend::Train(CAiTrainParams& /*rParams*/, std::string* psError)
{
	/* CLIP LoRA training uses the feedback store, not catalog train params. */
	const CAiSecondaryTrainPreview preview = BuildFeedbackTrainPreview();
	bool bOk = false;

	if (preview.bBlocked)
	{
		if (NULL != psError)
		{
			*psError =
				"Secondary training is blocked (missing script or insufficient pairs).";
		}
	}
	else if (!ExportMergedClipTrainCsv(preview.sTempCsvPath))
	{
		if (NULL != psError)
		{
			*psError = "Failed to export merged training CSV.";
		}
	}
	else
	{
		bOk = Clip::TrainLoraFromFeedback(preview.sTempCsvPath, psError);
	}

	return bOk;
}

bool CClipModelBackend::ApplyTrainSnapshot(const CAiTrainSnapshot& /*snapshot*/)
{
	return false;
}

void CClipModelBackend::MarkFileDirty(PFile /*pFile*/)
{
}

void CClipModelBackend::AddNewFile(PFile /*pFile*/)
{
}

void CClipModelBackend::AddNewTag(PTag /*pTag*/)
{
}

void CClipModelBackend::RemoveNewFile(PFile /*pFile*/)
{
}

void CClipModelBackend::RemoveNewTagIfUnused(PTag /*pTag*/)
{
}

void CClipModelBackend::RefreshPending()
{
}

void CClipModelBackend::ClearPendingQueue()
{
}

void CClipModelBackend::RestorePendingQueue(
	const std::vector<std::string>& /*filePaths*/,
	const std::vector<std::string>& /*tagNames*/)
{
}

void CClipModelBackend::LoadPendingFromDisk()
{
}

int CClipModelBackend::PendingFileCount() const
{
	return 0;
}

int CClipModelBackend::PendingTagCount() const
{
	return 0;
}

const std::vector<PFile>& CClipModelBackend::GetPendingFiles() const
{
	return s_emptyFiles;
}

const std::vector<PTag>& CClipModelBackend::GetPendingTags() const
{
	return s_emptyTags;
}

bool CClipModelBackend::DoesTagExistInVocabulary(PTag /*pTag*/) const
{
	return false;
}

void CClipModelBackend::BuildPendingTagCoverage(
	const std::vector<PFile>& /*rPendingFiles*/,
	const std::vector<std::string>& /*rPendingNewTags*/,
	std::vector<CAiPendingTagCoverage>& rOutCoverage) const
{
	rOutCoverage.clear();
}

CAiTrainReadiness CClipModelBackend::AssessReadiness(
	const CAiTrainPreview& /*rPreview*/,
	const std::vector<PFile>& /*rSelectedFiles*/,
	bool /*bUserWantsFullFinetune*/) const
{
	return CAiTrainReadiness();
}

CAiTrainSupervision CClipModelBackend::AssessSupervision(
	const std::vector<PFile>& /*rSelectedFiles*/) const
{
	return CAiTrainSupervision();
}

bool CClipModelBackend::IsFileEligibleForTraining(
	PFile /*pFile*/,
	const std::vector<CAiPendingTagCoverage>& /*rCoverage*/,
	const std::vector<std::string>& /*rPendingNewTags*/,
	std::string* /*pStatusNoteOut*/) const
{
	return false;
}

EAiPendingFileTrainStatus CClipModelBackend::ComputeFileTrainStatus(
	PFile /*pFile*/,
	bool /*bSelected*/,
	const std::vector<CAiPendingTagCoverage>& /*rCoverage*/,
	const std::vector<std::string>& /*rPendingNewTags*/,
	std::string* /*pStatusNoteOut*/) const
{
	return EAiPendingFileTrainStatus::NoTrainingData;
}

void CClipModelBackend::UpdateFileTrainEntries(
	std::vector<CAiPendingFileTrainEntry>& /*rEntries*/,
	const std::set<std::string>& /*rSelectedPaths*/,
	const std::vector<CAiPendingTagCoverage>& /*rCoverage*/,
	const std::vector<std::string>& /*rPendingNewTags*/) const
{
}

std::vector<std::string> CClipModelBackend::CollectNewTagsOnFiles(
	const std::vector<PFile>& /*rSelectedFiles*/,
	const std::vector<std::string>& /*rPendingNewTags*/) const
{
	return std::vector<std::string>();
}

void CClipModelBackend::BuildTrainOutcome(
	const std::vector<PFile>& /*rSelectedFiles*/,
	const std::vector<std::string>& /*rPendingNewTags*/,
	CAiTrainOutcome& rOut) const
{
	rOut = CAiTrainOutcome();
}

CAiTrainParams CClipModelBackend::ComputeRecommendedTrainParams(
	const CAiTrainPreview& /*rPreview*/) const
{
	return CAiTrainParams();
}

CAiTrainParams CClipModelBackend::ComputeRecommendedTrainParams(
	int /*nPendingFiles*/,
	int /*nPendingTags*/) const
{
	return CAiTrainParams();
}
