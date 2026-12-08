#include "SettingsViewController.h"

#include "Ai/AiTrainReviewDialog.h"
#include "Ai/ClipLoraTrainReviewPresenter.h"
#include "AiModelStatus.h"
#include "Localization.h"
#include "Models/IAiConfigModel.h"
#include "Models/IModelProvider.h"
#include "SettingsView.h"

#include <functional>
#include <memory>
#include <string>

#include <wx/app.h>
#include <wx/busyinfo.h>
#include <wx/filename.h>
#include <wx/msgdlg.h>
#include <wx/stdpaths.h>
#include <wx/thread.h>
#include "logging/Logging.h"

namespace {

class AiModelStatusWorker : public wxThread
{
public:
	using FinishedCb = std::function<void(unsigned /*unGeneration*/, std::string /*sReport*/)>;

	AiModelStatusWorker(unsigned unGeneration, FinishedCb fnFinished)
		: wxThread(wxTHREAD_DETACHED),
		  m_unGeneration(unGeneration),
		  m_fnFinished(std::move(fnFinished))
	{
	}

	virtual ExitCode Entry() override
	{
		// TODO: an object dump occurs here if the application is closed during this call.
		/* BuildAiModelStatusSnapshot holds ManagersMutex; Format and CallAfter run unlocked. */
		const AiModelStatusSnapshot snapshot = BuildAiModelStatusSnapshot();
		const std::string sReport = FormatAiModelStatusReport(snapshot);
		if (m_fnFinished && NULL != wxTheApp)
		{
			wxTheApp->CallAfter(
				[fn = m_fnFinished, unGeneration = m_unGeneration, sReport]() mutable
				{
					fn(unGeneration, sReport);
				});
		}
		/* If CallAfter cannot be posted (shutdown), the controller destructor
		   clears in-flight flags; the weak alive-token drops late callbacks. */

		return static_cast<ExitCode>(0);
	}

private:
	unsigned   m_unGeneration;
	FinishedCb m_fnFinished;
};

} // namespace

SettingsViewController::SettingsViewController(SettingsView* pView, IModelProvider* pModels)
	: Base(pView, pModels),
	  m_pAsyncAliveToken(std::make_shared<char>())
{
}

SettingsViewController::~SettingsViewController()
{
	++m_unAiModelStatusGeneration;
	m_bAiModelStatusRefreshInFlight = false;
	m_bAiModelStatusRefreshQueued = false;
	m_pAsyncAliveToken.reset();
}

void SettingsViewController::Init()
{
	ViewController::Init();

	SettingsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	/* TODO(TAG-87 follow-up): seed language selection and AI model fields from
	   the view itself so Init does not reach into widgets. */
	const std::vector<Language> langs =
		Localization::instance().AvailableLanguages();
	const Language current = Localization::instance().CurrentLanguage();
	for (size_t i = 0; i < langs.size(); ++i)
	{
		if (langs[i] == current)
		{
			pView->SetSelectedLanguageIndex(static_cast<int>(i));
			break;
		}
	}

	LoadAiModelSettingsIntoView();
}

void SettingsViewController::OnLanguageChanged()
{
	ViewController::OnLanguageChanged();
}

void SettingsViewController::HandleCategoryChanged(int nCategoryIndex)
{
	if (nCategoryIndex == SettingsView::CATEGORY_INDEX_AI_MODEL)
	{
		RefreshAiModelStatus();
	}
}

void SettingsViewController::HandleLanguageChoice(int nLanguageOrdinal)
{
	const std::vector<Language> langs =
		Localization::instance().AvailableLanguages();
	if (nLanguageOrdinal < 0
		|| nLanguageOrdinal >= static_cast<int>(langs.size()))
	{
		return;
	}

	Localization::instance().SetLanguage(langs[static_cast<size_t>(nLanguageOrdinal)]);
	Localization::instance().Save();
}

void SettingsViewController::HandleAiModelChanged()
{
	if (m_bLoadingAiModelSettings)
	{
		return;
	}
	SaveAiModelSettingsFromView();
	RefreshAiModelStatus();
}

void SettingsViewController::LoadAiModelSettingsIntoView()
{
	SettingsView* const pView = GetView();
	if (NULL == pView || NULL == Models())
	{
		return;
	}

	IAiConfigModel& rConfig = Models()->AiConfig();
	m_bLoadingAiModelSettings = true;
	pView->SetDeepDanbooruRoot(rConfig.RootDir());
	pView->SetDeepDanbooruProject(rConfig.ProjectName());
	pView->SetDeepDanbooruPython(rConfig.PythonPath());
	pView->SetDeepDanbooruDatabase(rConfig.DatabasePath());
	pView->SetDeepDanbooruImagesDir(rConfig.ImagesDir());
	pView->SetDeepDanbooruThreshold(rConfig.PrimaryThreshold());
	pView->SetDeepDanbooruExpandedThreshold(rConfig.ExpandedTagThreshold());
	pView->SetDeepDanbooruAutoAdd(rConfig.AutoAddInterrogationEnabled());
	pView->SetInterrogateBackendIndex(static_cast<int>(rConfig.InterrogateBackendMode()));
	pView->SetPrimaryImageBackendIndex(static_cast<int>(rConfig.PrimaryImageBackendMode()));
	pView->SetClipThreshold(rConfig.SecondaryThreshold());
	pView->SetClipScriptsDir(rConfig.ClipScriptsDir());
	pView->SetClipPromoteAcceptCount(rConfig.ClipPromoteAcceptCount());
	pView->SetClipAutoPromote(rConfig.ClipAutoPromote());
	pView->SetClipInterrogateDebug(rConfig.ClipInterrogateDebug());
	m_bLoadingAiModelSettings = false;

	/* Defer the heavy snapshot until the AI Model category is selected so
	   app startup / Settings init stay responsive. */
	ShowAiModelStatusLoadingPlaceholder();
}

void SettingsViewController::ShowAiModelStatusLoadingPlaceholder()
{
	SettingsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	pView->SetAiModelStatusReport(
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_AI_MODEL_STATUS_LOADING));
}

void SettingsViewController::RefreshAiModelStatus()
{
	SettingsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	++m_unAiModelStatusGeneration;
	const unsigned unGeneration = m_unAiModelStatusGeneration;

	ShowAiModelStatusLoadingPlaceholder();

	if (m_bAiModelStatusRefreshInFlight)
	{
		m_bAiModelStatusRefreshQueued = true;
		return;
	}

	StartAiModelStatusWorker(unGeneration);
}

void SettingsViewController::StartAiModelStatusWorker(unsigned unGeneration)
{
	m_bAiModelStatusRefreshInFlight = true;
	m_bAiModelStatusRefreshQueued = false;

	const std::weak_ptr<char> pAlive = m_pAsyncAliveToken;
	AiModelStatusWorker* const pWorker = new AiModelStatusWorker(
		unGeneration,
		[this, pAlive](unsigned unResultGeneration, std::string sReport)
		{
			if (pAlive.expired())
			{
				return;
			}
			OnAiModelStatusWorkerFinished(unResultGeneration, sReport);
		});

	if (wxTHREAD_NO_ERROR != pWorker->Create() || wxTHREAD_NO_ERROR != pWorker->Run())
	{
		delete pWorker;
		m_bAiModelStatusRefreshInFlight = false;

		const AiModelStatusSnapshot snapshot = BuildAiModelStatusSnapshot();
		OnAiModelStatusWorkerFinished(
			unGeneration,
			FormatAiModelStatusReport(snapshot));
	}
}

void SettingsViewController::OnAiModelStatusWorkerFinished(
	unsigned unGeneration,
	const std::string& sReport)
{
	m_bAiModelStatusRefreshInFlight = false;

	const EAiModelStatusApplyAction eAction = DecideAiModelStatusApply(
		unGeneration,
		m_unAiModelStatusGeneration,
		m_bAiModelStatusRefreshQueued);

	if (EAiModelStatusApplyAction::RefreshAgain == eAction)
	{
		m_bAiModelStatusRefreshQueued = false;
		RefreshAiModelStatus();
	}
	else if (EAiModelStatusApplyAction::ApplyReport == eAction)
	{
		ApplyAiModelStatusReport(sReport);
	}
	else
	{
		/* Ignore stale result. */
	}
}

void SettingsViewController::ApplyAiModelStatusReport(const std::string& sReport)
{
	SettingsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	pView->SetAiModelStatusReport(wxString(sReport.c_str(), wxConvUTF8));
}

void SettingsViewController::RefreshInterrogationModelSummary()
{
	RefreshAiModelStatus();
}

void SettingsViewController::SaveAiModelSettingsFromView()
{
	SettingsView* const pView = GetView();
	if (NULL == pView || NULL == Models())
	{
		return;
	}

	IAiConfigModel& rConfig = Models()->AiConfig();
	rConfig.SetRootDir(pView->GetDeepDanbooruRoot());
	rConfig.SetProjectName(pView->GetDeepDanbooruProject());
	rConfig.SetPythonPath(pView->GetDeepDanbooruPython());
	rConfig.SetDatabasePath(pView->GetDeepDanbooruDatabase());
	rConfig.SetImagesDir(pView->GetDeepDanbooruImagesDir());
	rConfig.SetPrimaryThreshold(pView->GetDeepDanbooruThreshold());
	rConfig.SetExpandedTagThreshold(pView->GetDeepDanbooruExpandedThreshold());
	rConfig.SetAutoAddInterrogationEnabled(pView->GetDeepDanbooruAutoAdd());
	const int nBackend = pView->GetInterrogateBackendIndex();
	if (nBackend >= static_cast<int>(InterrogateBackend::Both)
		&& nBackend <= static_cast<int>(InterrogateBackend::ClipOnly))
	{
		rConfig.SetInterrogateBackendMode(static_cast<InterrogateBackend>(nBackend));
	}
	const int nPrimary = pView->GetPrimaryImageBackendIndex();
	if (nPrimary >= static_cast<int>(PrimaryImageBackend::DeepDanbooru)
		&& nPrimary <= static_cast<int>(PrimaryImageBackend::WdV3))
	{
		rConfig.SetPrimaryImageBackendMode(static_cast<PrimaryImageBackend>(nPrimary));
	}
	rConfig.SetSecondaryThreshold(pView->GetClipThreshold());
	rConfig.SetClipScriptsDir(pView->GetClipScriptsDir());
	rConfig.SetClipPromoteAcceptCount(pView->GetClipPromoteAcceptCount());
	rConfig.SetClipAutoPromote(pView->GetClipAutoPromote());
	rConfig.SetClipInterrogateDebug(pView->GetClipInterrogateDebug());
	rConfig.Save();
}

void SettingsViewController::HandleRefreshAiModelStatus()
{
	SaveAiModelSettingsFromView();
	RefreshAiModelStatus();
}

void SettingsViewController::HandleResetAiModel()
{
	SettingsView* const pView = GetView();
	if (NULL == pView || NULL == Models())
	{
		return;
	}

	SaveAiModelSettingsFromView();

	IAiConfigModel& rConfig = Models()->AiConfig();
	const wxString sConfirm = wxString::Format(
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_AI_MODEL_RESET_CONFIRM_FMT),
		wxString(rConfig.ProjectName().c_str(), wxConvUTF8),
		wxString(rConfig.BaselineProjectName().c_str(), wxConvUTF8));

	wxMessageDialog confirm(
		pView,
		sConfirm,
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_AI_MODEL_RESET_CONFIRM_TITLE),
		wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

	if (confirm.ShowModal() != wxID_YES)
	{
		return;
	}

	wxBusyInfo busy(
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_AI_MODEL_RESET_BTN),
		pView);

	std::string sError;
	if (rConfig.ResetAiModelToBaseline(&sError))
	{
		wxLogStatus("%s",
			Localization::instance().GetString(STRING_ID::STR_SETTINGS_AI_MODEL_RESET_OK));
		RefreshAiModelStatus();
	}
	else
	{
		const wxString sFail = wxString::Format(
			Localization::instance().GetString(STRING_ID::STR_SETTINGS_AI_MODEL_RESET_FAIL_FMT),
			wxString(sError.c_str(), wxConvUTF8));
		LOGERR("%s", sFail.ToStdString().c_str());
		wxLogStatus("%s", sFail);
	}
}

void SettingsViewController::HandleTrainClipLora()
{
	SettingsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	SaveAiModelSettingsFromView();

	CClipLoraTrainReviewPresenter Presenter(Models()->AiTraining());
	if (wxID_OK != AiTrainReviewDialog::ShowModal(pView, Presenter))
	{
		return;
	}

	if (Presenter.IsTrainingBlocked())
	{
		return;
	}

	wxBusyInfo busy(
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_BUSY),
		pView);

	std::string sError;
	if (Presenter.StartTraining(&sError))
	{
		LOGINFO("%s", Localization::instance().GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_OK).ToStdString().c_str());
		RefreshAiModelStatus();
	}
	else
	{
		if (!sError.empty())
		{
			LOGERR("%s: %s",
				Localization::instance().GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_FAIL).ToStdString().c_str(),
				sError.c_str());
		}
		else
		{
			LOGERR("%s", Localization::instance().GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_FAIL).ToStdString().c_str());
		}
	}
}
