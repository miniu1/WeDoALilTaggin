#include "Ai/CAiManager.h"

#include "Ai/AiInterrogationService.h"
#include "Ai/AiMediaSupport.h"
#include "Ai/AiTrainingService.h"
#include "Ai/AiTypeAdapters.h"
#include "Ai/ClipModelBackend.h"
#include "Ai/DeepDanbooruConfigStore.h"
#include "Ai/DeepDanbooruModelBackend.h"
#include "Ai/WdTaggerModelBackend.h"
#include "ClipManualTags.h"
#include "TagFeedbackStore.h"
#include "TagManager.h"
#include "logging/Logging.h"

#include <mutex>
#include <string>

#include <wx/app.h>
#include <wx/filename.h>
#include <wx/stdpaths.h>

namespace {

const char* const kUnsupportedMediaTrainNote = "unsupported file type";

std::string ResolveHeatmapDatabasePath()
{
	wxFileName fn(wxStandardPaths::Get().GetExecutablePath());
	fn.SetFullName(wxT("heatmaps.sqlite"));
	return fn.GetFullPath().ToStdString();
}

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
		/* Interrogate takes AiThreadSafety locks only around manager access;
		   must not hold ManagersMutex across CallAfter. */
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

class LocalizeWorker : public wxThread
{
public:
	LocalizeWorker(
		PFile                           pFile,
		std::vector<std::string>        TagNames,
		CAiLocalizeTagsCallback         fnCallback)
		: wxThread(wxTHREAD_DETACHED),
		  m_pFile(pFile),
		  m_TagNames(std::move(TagNames)),
		  m_fnCallback(std::move(fnCallback))
	{
	}

	virtual ExitCode Entry() override
	{
		CLocalizeTagsResult result =
			CAiManager::instance().LocalizeTags(m_pFile, m_TagNames);
		if (NULL != m_pFile)
		{
			for (size_t i = 0; i < result.Localizations.size(); ++i)
			{
				const CTagLocalization& loc = result.Localizations[i];
				if (loc.Heatmap.HasData())
				{
					CAiManager::instance().StoreHeatmap(
						m_pFile->GetFilePath(),
						loc.sTag,
						loc.Heatmap);
				}
			}
		}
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
	PFile                    m_pFile;
	std::vector<std::string> m_TagNames;
	CAiLocalizeTagsCallback  m_fnCallback;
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
	: m_bDefaultsRegistered(false),
	  m_heatmapStore(ResolveHeatmapDatabasePath())
{
}

void CAiManager::RegisterModelBackend(IAiModelBackend* pBackend)
{
	if (NULL != pBackend)
	{
		m_modelBackends.push_back(pBackend);
		ClearSuggestionVocabularyCaches();
	}
}

void CAiManager::EnsureDefaultModelBackends()
{
	static std::mutex s_defaultsMutex;
	std::lock_guard<std::mutex> Lock(s_defaultsMutex);
	if (m_bDefaultsRegistered)
	{
		return;
	}

	static CWdTaggerModelBackend     s_wd;
	static CDeepDanbooruModelBackend s_dd;
	static CClipModelBackend         s_clip;
	/* WD + DD both registered; Role() picks the active Primary from config.
	   Inactive Primary stays available for catalog training fallback. */
	RegisterModelBackend(&s_wd);
	RegisterModelBackend(&s_dd);
	RegisterModelBackend(&s_clip);
	m_bDefaultsRegistered = true;
}

void CAiManager::SetModelBackendsForTest(
	const std::vector<IAiModelBackend*>& rBackends)
{
	m_modelBackends = rBackends;
	m_bDefaultsRegistered = true;
	ClearSuggestionVocabularyCaches();
}

void CAiManager::ClearSuggestionVocabularyCaches() const
{
	m_suggestionVocabularyCache.Clear();
}

IAiModelBackend* CAiManager::FindBackendByRole(EAiBackendRole eRole) const
{
	IAiModelBackend* pFound = NULL;
	for (size_t i = 0; i < m_modelBackends.size(); ++i)
	{
		IAiModelBackend* const pBackend = m_modelBackends[i];
		if (NULL != pBackend && pBackend->Role() == eRole)
		{
			pFound = pBackend;
			break;
		}
	}
	return pFound;
}

IAiModelTrainingBackend* CAiManager::TrainingBackend(EAiBackendRole eRole) const
{
	IAiModelTrainingBackend* pTraining = NULL;
	IAiModelBackend* const pBackend = FindBackendByRole(eRole);
	if (NULL != pBackend)
	{
		pTraining = pBackend->Training();
	}
	return pTraining;
}

IAiModelTrainingBackend* CAiManager::PrimaryTrainingBackend() const
{
	IAiModelTrainingBackend* pTraining = TrainingBackend(EAiBackendRole::Primary);
	if (NULL != pTraining)
	{
		return pTraining;
	}

	/* WD Primary has no train path yet — keep DD catalog training usable. */
	for (size_t i = 0; i < m_modelBackends.size(); ++i)
	{
		IAiModelBackend* const pBackend = m_modelBackends[i];
		if (NULL != pBackend && "deepdanbooru" == pBackend->Id())
		{
			pTraining = pBackend->Training();
			break;
		}
	}
	return pTraining;
}

bool CAiManager::RoleSupportsFile(EAiBackendRole eRole, PFile pFile) const
{
	return AiMediaSupport::BackendSupportsFile(FindBackendByRole(eRole), pFile);
}

bool CAiManager::PrimaryBackendSupports(PFile pFile) const
{
	return RoleSupportsFile(EAiBackendRole::Primary, pFile);
}

bool CAiManager::CanInterrogate(PFile pFile)
{
	EnsureDefaultModelBackends();
	return AiMediaSupport::AnyInterrogatorSupportsFile(m_modelBackends, pFile);
}

const std::vector<std::string>& CAiManager::SuggestionVocabularyTags() const
{
	const_cast<CAiManager*>(this)->EnsureDefaultModelBackends();
	return m_suggestionVocabularyCache.EnsureFresh(m_modelBackends);
}

IAiFeedbackStore& CAiManager::Feedback()
{
	return TagFeedbackStore::instance();
}

IAiConfigStore& CAiManager::Config()
{
	/* TODO(TAG-78): Config() is hard-wired to CDeepDanbooruConfigStore.
	   Register an IAiConfigStore (same pattern as RegisterModelBackend). */
	return CDeepDanbooruConfigStore::instance();
}

CInterrogateImageResult CAiManager::Interrogate(PFile pFile)
{
	EnsureDefaultModelBackends();
	return InterrogationService().Interrogate(m_modelBackends, pFile);
}

CLocalizeTagsResult CAiManager::LocalizeTags(
	PFile                           pFile,
	const std::vector<std::string>& rTagNames)
{
	EnsureDefaultModelBackends();
	return InterrogationService().LocalizeTags(m_modelBackends, pFile, rTagNames);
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

void CAiManager::LocalizeTagsAsync(
	PFile                           pFile,
	const std::vector<std::string>& rTagNames,
	CAiLocalizeTagsCallback         fnCallback)
{
	LocalizeWorker* const pWorker =
		new LocalizeWorker(pFile, rTagNames, std::move(fnCallback));
	if (wxTHREAD_NO_ERROR != pWorker->Create() || wxTHREAD_NO_ERROR != pWorker->Run())
	{
		delete pWorker;
		if (fnCallback)
		{
			fnCallback(CLocalizeTagsResult());
		}
	}
}

void CAiManager::StoreHeatmap(
	const std::string&     sFilepath,
	const std::string&     sTagName,
	const CSpatialHeatmap& rHeatmap)
{
	m_heatmapStore.StoreHeatmap(sFilepath, sTagName, rHeatmap);
}

bool CAiManager::RemoveHeatmap(
	const std::string& sFilepath,
	const std::string& sTagName)
{
	return m_heatmapStore.RemoveHeatmap(sFilepath, sTagName);
}

const CSpatialHeatmap* CAiManager::GetHeatmap(
	const std::string& sFilepath,
	const std::string& sTagName) const
{
	return m_heatmapStore.GetHeatmap(sFilepath, sTagName);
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

		PTag const pTag = TagManager::instance().GetTagByName(item.sTag);
		if (NULL != pTag && !DoesTagExistInVocabulary(pTag))
		{
			AddNewTag(pTag);
		}
	}
}

void CAiManager::OnManualTagAddedToFile(PFile pFile, PTag pTag)
{
	EnsureDefaultModelBackends();
	if (RoleSupportsFile(EAiBackendRole::Secondary, pFile))
	{
		LogManualClipTagIfCandidate(pFile, pTag);
	}
}

void CAiManager::MarkFileDirty(PFile pFile)
{
	EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	if ((NULL != pTraining) && PrimaryBackendSupports(pFile))
	{
		pTraining->MarkFileDirty(pFile);
	}
}

void CAiManager::AddNewFile(PFile pFile)
{
	EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	if ((NULL != pTraining) && PrimaryBackendSupports(pFile))
	{
		pTraining->AddNewFile(pFile);
	}
}

void CAiManager::AddNewTag(PTag pTag)
{
	EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	if (NULL != pTraining)
	{
		pTraining->AddNewTag(pTag);
	}
}

void CAiManager::RemoveNewFile(PFile pFile)
{
	EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	if (NULL != pTraining)
	{
		pTraining->RemoveNewFile(pFile);
	}
}

void CAiManager::RemoveNewTagIfUnused(PTag pTag)
{
	EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	if (NULL != pTraining)
	{
		pTraining->RemoveNewTagIfUnused(pTag);
	}
}

void CAiManager::RefreshPending()
{
	EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	if (NULL != pTraining)
	{
		pTraining->RefreshPending();
	}
}

void CAiManager::ClearPendingQueue()
{
	EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	if (NULL != pTraining)
	{
		pTraining->ClearPendingQueue();
	}
}

void CAiManager::RestorePendingQueue(
	const std::vector<std::string>& filePaths,
	const std::vector<std::string>& tagNames)
{
	EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	if (NULL != pTraining)
	{
		pTraining->RestorePendingQueue(
			AiMediaSupport::FilterSupportedPaths(
				FindBackendByRole(EAiBackendRole::Primary), filePaths),
			tagNames);
	}
}

void CAiManager::LoadPendingFromDisk()
{
	LOGDBG("Entry");
	EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	if (NULL != pTraining)
	{
		pTraining->LoadPendingFromDisk();
	}
}

int CAiManager::PendingFileCount() const
{
	const_cast<CAiManager*>(this)->EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	int nCount = 0;
	if (NULL != pTraining)
	{
		nCount = pTraining->PendingFileCount();
	}
	return nCount;
}

int CAiManager::PendingTagCount() const
{
	const_cast<CAiManager*>(this)->EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	int nCount = 0;
	if (NULL != pTraining)
	{
		nCount = pTraining->PendingTagCount();
	}
	return nCount;
}

const std::vector<PFile>& CAiManager::GetPendingFiles() const
{
	const_cast<CAiManager*>(this)->EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	static const std::vector<PFile> s_empty;
	if (NULL == pTraining)
	{
		return s_empty;
	}
	return pTraining->GetPendingFiles();
}

const std::vector<PTag>& CAiManager::GetPendingTags() const
{
	const_cast<CAiManager*>(this)->EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	static const std::vector<PTag> s_empty;
	if (NULL == pTraining)
	{
		return s_empty;
	}
	return pTraining->GetPendingTags();
}

bool CAiManager::DoesTagExistInVocabulary(PTag pTag) const
{
	const_cast<CAiManager*>(this)->EnsureDefaultModelBackends();
	IAiModelTrainingBackend* const pTraining = PrimaryTrainingBackend();
	bool bExists = false;
	if (NULL != pTraining)
	{
		bExists = pTraining->DoesTagExistInVocabulary(pTag);
	}
	return bExists;
}

CAiTrainPreview CAiManager::BuildTrainPreview(EAiBackendRole eRole) const
{
	const_cast<CAiManager*>(this)->EnsureDefaultModelBackends();
	return TrainingService().BuildCatalogTrainPreview(TrainingBackend(eRole));
}

CAiSecondaryTrainPreview CAiManager::BuildFeedbackTrainPreview(
	EAiBackendRole eRole) const
{
	const_cast<CAiManager*>(this)->EnsureDefaultModelBackends();
	return TrainingService().BuildFeedbackTrainPreview(TrainingBackend(eRole));
}

bool CAiManager::Train(
	EAiBackendRole  eRole,
	CAiTrainParams& rParams,
	std::string*    psError)
{
	EnsureDefaultModelBackends();

	IAiModelBackend* const pBackend = FindBackendByRole(eRole);
	IAiModelTrainingBackend* pTraining = NULL;
	if (NULL != pBackend)
	{
		pTraining = pBackend->Training();
	}

	const bool bOk = TrainingService().Train(pTraining, rParams, psError);
	if ((bOk) && (NULL != pBackend) && (NULL != pBackend->Vocabulary()))
	{
		pBackend->Vocabulary()->InvalidateVocabularyCache();
		ClearSuggestionVocabularyCaches();
	}
	return bOk;
}

CAiTrainPreview CAiManager::BuildPrimaryTrainPreview() const
{
	return BuildTrainPreview(EAiBackendRole::Primary);
}

CAiSecondaryTrainPreview CAiManager::BuildSecondaryTrainPreview() const
{
	return BuildFeedbackTrainPreview(EAiBackendRole::Secondary);
}

bool CAiManager::ApplyTrainSnapshot(const CAiTrainSnapshot& snapshot)
{
	EnsureDefaultModelBackends();
	const bool bOk = TrainingService().ApplyTrainSnapshot(
		PrimaryTrainingBackend(), snapshot);
	if (bOk)
	{
		InvalidateVocabularyCache(EAiVocabularyInvalidateTarget::Primary);
	}
	return bOk;
}

void CAiManager::InvalidateVocabularyCache(EAiVocabularyInvalidateTarget eTarget)
{
	EnsureDefaultModelBackends();

	for (size_t i = 0; i < m_modelBackends.size(); ++i)
	{
		IAiModelBackend* const pBackend = m_modelBackends[i];
		if (NULL == pBackend)
		{
			continue;
		}

		bool bInvalidate = false;
		if (EAiVocabularyInvalidateTarget::All == eTarget)
		{
			bInvalidate = true;
		}
		else if (EAiVocabularyInvalidateTarget::Primary == eTarget
			&& EAiBackendRole::Primary == pBackend->Role())
		{
			bInvalidate = true;
		}
		else if (EAiVocabularyInvalidateTarget::Secondary == eTarget
			&& EAiBackendRole::Secondary == pBackend->Role())
		{
			bInvalidate = true;
		}

		if (bInvalidate)
		{
			IAiModelVocabularyBackend* const pVocab = pBackend->Vocabulary();
			if (NULL != pVocab)
			{
				pVocab->InvalidateVocabularyCache();
			}
		}
	}

	ClearSuggestionVocabularyCaches();
}

void CAiManager::BuildPendingTagCoverage(
	const std::vector<PFile>&           rPendingFiles,
	const std::vector<std::string>&     rPendingNewTags,
	std::vector<CAiPendingTagCoverage>& rOutCoverage)
{
	EnsureDefaultModelBackends();
	TrainingService().BuildPendingTagCoverage(
		PrimaryTrainingBackend(),
		rPendingFiles,
		rPendingNewTags,
		rOutCoverage);
}

CAiTrainReadiness CAiManager::AssessReadiness(
	const CAiTrainPreview&    rPreview,
	const std::vector<PFile>& rSelectedFiles,
	bool                      bUserWantsFullFinetune)
{
	EnsureDefaultModelBackends();
	return TrainingService().AssessReadiness(
		PrimaryTrainingBackend(),
		rPreview,
		rSelectedFiles,
		bUserWantsFullFinetune);
}

CAiTrainSupervision CAiManager::AssessSupervision(
	const std::vector<PFile>& rSelectedFiles)
{
	EnsureDefaultModelBackends();
	return TrainingService().AssessSupervision(
		PrimaryTrainingBackend(), rSelectedFiles);
}

bool CAiManager::IsFileEligibleForTraining(
	PFile                                     pFile,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut)
{
	EnsureDefaultModelBackends();
	bool bEligible = false;
	if (!PrimaryBackendSupports(pFile))
	{
		if (NULL != pStatusNoteOut)
		{
			*pStatusNoteOut = kUnsupportedMediaTrainNote;
		}
	}
	else
	{
		bEligible = TrainingService().IsFileEligibleForTraining(
			PrimaryTrainingBackend(),
			pFile,
			rCoverage,
			rPendingNewTags,
			pStatusNoteOut);
	}
	return bEligible;
}

EAiPendingFileTrainStatus CAiManager::ComputeFileTrainStatus(
	PFile                                     pFile,
	bool                                      bSelected,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags,
	std::string*                              pStatusNoteOut)
{
	EnsureDefaultModelBackends();
	EAiPendingFileTrainStatus eStatus = EAiPendingFileTrainStatus::NoTrainingData;
	if (!PrimaryBackendSupports(pFile))
	{
		if (NULL != pStatusNoteOut)
		{
			*pStatusNoteOut = kUnsupportedMediaTrainNote;
		}
	}
	else
	{
		eStatus = TrainingService().ComputeFileTrainStatus(
			PrimaryTrainingBackend(),
			pFile,
			bSelected,
			rCoverage,
			rPendingNewTags,
			pStatusNoteOut);
	}
	return eStatus;
}

void CAiManager::UpdateFileTrainEntries(
	std::vector<CAiPendingFileTrainEntry>&    rEntries,
	const std::set<std::string>&              rSelectedPaths,
	const std::vector<CAiPendingTagCoverage>& rCoverage,
	const std::vector<std::string>&           rPendingNewTags)
{
	EnsureDefaultModelBackends();
	TrainingService().UpdateFileTrainEntries(
		PrimaryTrainingBackend(),
		rEntries,
		rSelectedPaths,
		rCoverage,
		rPendingNewTags);
}

std::vector<std::string> CAiManager::CollectNewTagsOnFiles(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags)
{
	EnsureDefaultModelBackends();
	return TrainingService().CollectNewTagsOnFiles(
		PrimaryTrainingBackend(), rSelectedFiles, rPendingNewTags);
}

void CAiManager::BuildTrainOutcome(
	const std::vector<PFile>&       rSelectedFiles,
	const std::vector<std::string>& rPendingNewTags,
	CAiTrainOutcome&                rOut)
{
	EnsureDefaultModelBackends();
	TrainingService().BuildTrainOutcome(
		PrimaryTrainingBackend(), rSelectedFiles, rPendingNewTags, rOut);
}

CAiTrainParams CAiManager::ComputeRecommendedTrainParams(
	const CAiTrainPreview& rPreview)
{
	EnsureDefaultModelBackends();
	return TrainingService().ComputeRecommendedTrainParams(
		PrimaryTrainingBackend(), rPreview);
}

CAiTrainParams CAiManager::ComputeRecommendedTrainParams(
	int nPendingFiles,
	int nPendingTags)
{
	EnsureDefaultModelBackends();
	return TrainingService().ComputeRecommendedTrainParams(
		PrimaryTrainingBackend(), nPendingFiles, nPendingTags);
}
