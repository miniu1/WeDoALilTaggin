#include "Ai/CAiManager.h"

#include "Ai/AiInterrogationService.h"
#include "Ai/AiTrainingService.h"
#include "Ai/AiTypeAdapters.h"
#include "Ai/ClipSuggestionModel.h"
#include "Ai/DeepDanbooruConfigStore.h"
#include "Ai/DeepDanbooruSuggestionModel.h"
#include "ClipManualTags.h"
#include "DeepDanbooru.h"
#include "Models/DeepDanbooruModel.h"
#include "TagFeedbackStore.h"
#include "TagManager.h"

#include <mutex>

#include <wx/app.h>

namespace {

class InterrogateWorker : public wxThread
{
public:
	InterrogateWorker(PFile pFile, CAiInterrogateCallback fnCallback)
		: wxThread(wxTHREAD_DETACHED),
		  m_pFile(pFile),
		  m_fnCallback(std::move(fnCallback))
	{
	}

	virtual ExitCode Entry() override
	{
		const CInterrogateImageResult result = CAiManager::instance().Interrogate(m_pFile);
		if (m_fnCallback)
		{
			wxTheApp->CallAfter(
				[cb = m_fnCallback, result]() mutable
				{
					cb(result);
				});
		}
		return static_cast<ExitCode>(0);
	}

private:
	PFile                  m_pFile;
	CAiInterrogateCallback m_fnCallback;
};

CAiInterrogationService& InterrogationService()
{
	static CAiInterrogationService s_service(CAiManager::instance().Config());
	return s_service;
}

CAiTrainingService& TrainingService()
{
	static CAiTrainingService s_service;
	return s_service;
}

} /* anonymous namespace */

CAiManager& CAiManager::instance()
{
	static CAiManager s_instance;
	return s_instance;
}

CAiManager::CAiManager()
	: m_bDefaultsRegistered(false)
{
}

void CAiManager::RegisterSuggestionModel(ITagSuggestionAiModel* pModel)
{
	if (NULL != pModel)
	{
		m_suggestionModels.push_back(pModel);
	}
}

void CAiManager::EnsureDefaultSuggestionModels()
{
	static std::mutex s_defaultsMutex;
	std::lock_guard<std::mutex> Lock(s_defaultsMutex);
	if (m_bDefaultsRegistered)
	{
		return;
	}

	static CDeepDanbooruSuggestionModel s_dd;
	static CClipSuggestionModel         s_clip;
	RegisterSuggestionModel(&s_dd);
	RegisterSuggestionModel(&s_clip);
	m_bDefaultsRegistered = true;
}

void CAiManager::SetSuggestionModelsForTest(
	const std::vector<ITagSuggestionAiModel*>& rModels)
{
	m_suggestionModels = rModels;
	m_bDefaultsRegistered = true;
}

IAiFeedbackStore& CAiManager::Feedback()
{
	return TagFeedbackStore::instance();
}

IAiConfigStore& CAiManager::Config()
{
	/* TODO(TAG-78): Config() is hard-wired to CDeepDanbooruConfigStore.
	   Register an IAiConfigStore (same pattern as RegisterSuggestionModel). */
	return CDeepDanbooruConfigStore::instance();
}

CInterrogateImageResult CAiManager::Interrogate(PFile pFile)
{
	EnsureDefaultSuggestionModels();
	return InterrogationService().Interrogate(m_suggestionModels, pFile);
}

void CAiManager::InterrogateAsync(PFile pFile, CAiInterrogateCallback fnCallback)
{
	InterrogateWorker* const pWorker = new InterrogateWorker(pFile, std::move(fnCallback));
	if (wxTHREAD_NO_ERROR != pWorker->Create() || wxTHREAD_NO_ERROR != pWorker->Run())
	{
		delete pWorker;
		if (fnCallback)
		{
			fnCallback(CInterrogateImageResult());
		}
	}
}

void CAiManager::PromoteAcceptedSecondaryTags(
	const std::vector<CTagSuggestion>& rAccepted)
{
	if (!Config().ClipAutoPromote())
	{
		return;
	}

	const int nRequired = Config().ClipPromoteAcceptCount();
	IAiFeedbackStore& store = Feedback();

	for (size_t i = 0; i < rAccepted.size(); ++i)
	{
		const CTagSuggestion& item = rAccepted[i];
		if (EInterrogationSource::Secondary != item.eSource)
		{
			continue;
		}
		if (store.CountAccepted(item.sTag, AiTypeAdapters::SourceToString(item.eSource))
			< nRequired)
		{
			continue;
		}

		PTag pTag = NULL;
		const std::vector<PTag>& rTags = TagManager::instance().tags();
		for (size_t t = 0; t < rTags.size(); ++t)
		{
			if (NULL != rTags[t] && rTags[t]->getName() == item.sTag)
			{
				pTag = rTags[t];
				break;
			}
		}
		if (NULL != pTag && !DoesTagExistInVocabulary(pTag))
		{
			AddNewTag(pTag);
		}
	}
}

void CAiManager::OnManualTagAddedToFile(PFile pFile, PTag pTag)
{
	LogManualClipTagIfCandidate(pFile, pTag);
}

void CAiManager::MarkFileDirty(PFile pFile)
{
	CDeepDanbooruManager::instance().MarkFileDirty(pFile);
}

void CAiManager::AddNewFile(PFile pFile)
{
	CDeepDanbooruManager::instance().AddNewFile(pFile);
}

void CAiManager::AddNewTag(PTag pTag)
{
	CDeepDanbooruManager::instance().AddNewTag(pTag);
}

void CAiManager::RemoveNewFile(PFile pFile)
{
	CDeepDanbooruManager::instance().RemoveNewFile(pFile);
}

void CAiManager::RemoveNewTagIfUnused(PTag pTag)
{
	CDeepDanbooruManager::instance().RemoveNewTagIfUnused(pTag);
}

void CAiManager::RefreshPending()
{
	CDeepDanbooruManager::instance().RefreshPending();
}

void CAiManager::ClearPendingQueue()
{
	CDeepDanbooruManager::instance().ClearPendingQueue();
}

void CAiManager::RestorePendingQueue(
	const std::vector<std::string>& filePaths,
	const std::vector<std::string>& tagNames)
{
	CDeepDanbooruManager::instance().RestorePendingQueue(filePaths, tagNames);
}

void CAiManager::LoadPendingFromDisk()
{
	CDeepDanbooruManager::instance().LoadPendingFromDisk();
}

int CAiManager::PendingFileCount() const
{
	return CDeepDanbooruManager::instance().PendingFileCount();
}

int CAiManager::PendingTagCount() const
{
	return CDeepDanbooruManager::instance().PendingTagCount();
}

const std::vector<PFile>& CAiManager::GetPendingFiles() const
{
	return *CDeepDanbooruManager::instance().GetNewFiles();
}

const std::vector<PTag>& CAiManager::GetPendingTags() const
{
	return *CDeepDanbooruManager::instance().GetNewTags();
}

bool CAiManager::DoesTagExistInVocabulary(PTag pTag) const
{
	return CDeepDanbooruManager::instance().DoesTagExist(pTag);
}

CAiTrainPreview CAiManager::BuildPrimaryTrainPreview() const
{
	return TrainingService().BuildPrimaryTrainPreview();
}

CAiSecondaryTrainPreview CAiManager::BuildSecondaryTrainPreview() const
{
	return TrainingService().BuildSecondaryTrainPreview();
}

bool CAiManager::SyncAndTrainPrimary(const CAiTrainParams& params)
{
	const bool bOk = TrainingService().SyncAndTrainPrimary(params);
	if (bOk)
	{
		InvalidateVocabularyCache();
	}
	return bOk;
}

bool CAiManager::TrainSecondaryFromFeedback(std::string* psError)
{
	return TrainingService().TrainSecondaryFromFeedback(psError);
}

bool CAiManager::ApplyTrainSnapshot(const CAiTrainSnapshot& snapshot)
{
	return TrainingService().ApplyTrainSnapshot(snapshot);
}

void CAiManager::InvalidateVocabularyCache()
{
	CDeepDanbooruModel::instance().Invalidate();
}

void CAiManager::BuildPendingTagCoverage(
	const std::vector<PFile>&           rPendingFiles,
	const std::vector<std::string>&     rPendingNewTags,
	std::vector<CAiPendingTagCoverage>& rOutCoverage)
{
	TrainingService().BuildPendingTagCoverage(
		rPendingFiles, rPendingNewTags, rOutCoverage);
}

CAiTrainReadiness CAiManager::AssessReadiness(
	const CAiTrainPreview&    rPreview,
	const std::vector<PFile>& rSelectedFiles,
	bool                      bUserWantsFullFinetune)
{
	return TrainingService().AssessReadiness(
		rPreview, rSelectedFiles, bUserWantsFullFinetune);
}

CAiTrainSupervision CAiManager::AssessSupervision(
	const std::vector<PFile>& rSelectedFiles)
{
	return TrainingService().AssessSupervision(rSelectedFiles);
}

bool CAiManager::IsFileEligibleForTraining(
	PFile                                     pFile,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut)
{
	return TrainingService().IsFileEligibleForTraining(
		pFile, rCoverage, rPendingNewTags, pStatusNoteOut);
}

EAiPendingFileTrainStatus CAiManager::ComputeFileTrainStatus(
	PFile                                     pFile,
	bool                                      bSelected,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut)
{
	return TrainingService().ComputeFileTrainStatus(
		pFile, bSelected, rCoverage, rPendingNewTags, pStatusNoteOut);
}

void CAiManager::UpdateFileTrainEntries(
	std::vector<CAiPendingFileTrainEntry>&    rEntries,
	const std::set<std::string>&              rSelectedPaths,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags)
{
	TrainingService().UpdateFileTrainEntries(
		rEntries, rSelectedPaths, rCoverage, rPendingNewTags);
}

std::vector<std::string> CAiManager::CollectNewTagsOnFiles(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags)
{
	return TrainingService().CollectNewTagsOnFiles(rSelectedFiles, rPendingNewTags);
}

void CAiManager::BuildTrainOutcome(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags,
	CAiTrainOutcome&                rOut)
{
	TrainingService().BuildTrainOutcome(rSelectedFiles, rPendingNewTags, rOut);
}

CAiTrainParams CAiManager::ComputeRecommendedTrainParams(
	const CAiTrainPreview& rPreview)
{
	return TrainingService().ComputeRecommendedTrainParams(rPreview);
}

CAiTrainParams CAiManager::ComputeRecommendedTrainParams(
	int nPendingFiles,
	int nPendingTags)
{
	return TrainingService().ComputeRecommendedTrainParams(nPendingFiles, nPendingTags);
}
