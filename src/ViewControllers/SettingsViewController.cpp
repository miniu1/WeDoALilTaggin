#include "SettingsViewController.h"

#include "Ai/AiTrainReviewDialog.h"
#include "Ai/ClipLoraTrainReviewPresenter.h"
#include "AiModelStatus.h"
#include "Localization.h"
#include "Models/IAiConfigModel.h"
#include "Models/IModelProvider.h"
#include "SettingsView.h"

#include <string>

#include <wx/busyinfo.h>
#include <wx/filename.h>
#include <wx/msgdlg.h>
#include <wx/stdpaths.h>

SettingsViewController::SettingsViewController(SettingsView* pView, IModelProvider* pModels)
	: Base(pView, pModels)
{
}

void SettingsViewController::Init()
{
	ViewController::Init();

	SettingsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	pView->SetOnCategoryChanged(
		[this](int nCategoryIndex) { OnCategoryChanged(nCategoryIndex); });
	pView->SetOnLanguageChanged(
		[this](int nLanguageOrdinal) { OnLanguageChanged(nLanguageOrdinal); });
	pView->SetOnAiModelChanged([this]() { OnAiModelChanged(); });
	pView->BindRefreshAiModelStatusHandler([this]() { OnRefreshAiModelStatus(); });
	pView->BindResetAiModelHandler([this]() { OnResetAiModel(); });
	pView->BindTrainClipLoraHandler([this]() { OnTrainClipLora(); });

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
	RefreshAiModelStatus();
}

void SettingsViewController::OnCategoryChanged(int nCategoryIndex)
{
	if (nCategoryIndex == SettingsView::CATEGORY_INDEX_AI_MODEL)
	{
		RefreshAiModelStatus();
	}
}

void SettingsViewController::OnLanguageChanged(int nLanguageOrdinal)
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

void SettingsViewController::OnAiModelChanged()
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
	pView->SetClipThreshold(rConfig.SecondaryThreshold());
	pView->SetClipScriptsDir(rConfig.ClipScriptsDir());
	pView->SetClipPromoteAcceptCount(rConfig.ClipPromoteAcceptCount());
	pView->SetClipAutoPromote(rConfig.ClipAutoPromote());
	pView->SetClipInterrogateDebug(rConfig.ClipInterrogateDebug());
	m_bLoadingAiModelSettings = false;
	RefreshAiModelStatus();
}

void SettingsViewController::RefreshAiModelStatus()
{
	SettingsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	const AiModelStatusSnapshot snapshot = BuildAiModelStatusSnapshot();
	pView->SetAiModelStatusReport(
		wxString(FormatAiModelStatusReport(snapshot).c_str(), wxConvUTF8));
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
	rConfig.SetSecondaryThreshold(pView->GetClipThreshold());
	rConfig.SetClipScriptsDir(pView->GetClipScriptsDir());
	rConfig.SetClipPromoteAcceptCount(pView->GetClipPromoteAcceptCount());
	rConfig.SetClipAutoPromote(pView->GetClipAutoPromote());
	rConfig.SetClipInterrogateDebug(pView->GetClipInterrogateDebug());
	rConfig.Save();
}

void SettingsViewController::OnRefreshAiModelStatus()
{
	SaveAiModelSettingsFromView();
	RefreshAiModelStatus();
}

void SettingsViewController::OnResetAiModel()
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
		wxLogError("%s", sFail);
		wxLogStatus("%s", sFail);
	}
}

void SettingsViewController::OnTrainClipLora()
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
		wxLogMessage("%s", Localization::instance().GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_OK));
		RefreshAiModelStatus();
	}
	else
	{
		if (!sError.empty())
		{
			wxLogError("%s: %s",
				Localization::instance().GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_FAIL),
				sError.c_str());
		}
		else
		{
			wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_FAIL));
		}
	}
}
