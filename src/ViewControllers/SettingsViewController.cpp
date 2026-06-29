#include "SettingsViewController.h"

#include "AiModelReset.h"
#include "AiModelStatus.h"
#include "ClipInterrogator.h"
#include "ClipManualTags.h"
#include "ClipTrainLoraDialog.h"
#include "DeepDanbooruConfig.h"
#include "Localization.h"
#include "SettingsView.h"
#include "TagFeedbackStore.h"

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
	if (NULL == pView)
	{
		return;
	}

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	m_bLoadingAiModelSettings = true;
	pView->SetDeepDanbooruRoot(cfg.RootDir());
	pView->SetDeepDanbooruProject(cfg.ProjectName());
	pView->SetDeepDanbooruPython(cfg.PythonPath());
	pView->SetDeepDanbooruDatabase(cfg.DatabasePath());
	pView->SetDeepDanbooruImagesDir(cfg.ImagesDir());
	pView->SetDeepDanbooruThreshold(cfg.DefaultThreshold());
	pView->SetDeepDanbooruExpandedThreshold(cfg.ExpandedTagThreshold());
	pView->SetDeepDanbooruAutoAdd(cfg.AutoAddInterrogation());
	pView->SetInterrogateBackendIndex(static_cast<int>(cfg.InterrogateBackendMode()));
	pView->SetClipThreshold(cfg.ClipThreshold());
	pView->SetClipScriptsDir(cfg.ClipScriptsDir());
	pView->SetClipPromoteAcceptCount(cfg.ClipPromoteAcceptCount());
	pView->SetClipAutoPromote(cfg.ClipAutoPromote());
	pView->SetClipInterrogateDebug(cfg.ClipInterrogateDebug());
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
	if (NULL == pView)
	{
		return;
	}

	DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	cfg.SetRootDir(pView->GetDeepDanbooruRoot());
	cfg.SetProjectName(pView->GetDeepDanbooruProject());
	cfg.SetPythonPath(pView->GetDeepDanbooruPython());
	cfg.SetDatabasePath(pView->GetDeepDanbooruDatabase());
	cfg.SetImagesDir(pView->GetDeepDanbooruImagesDir());
	cfg.SetDefaultThreshold(pView->GetDeepDanbooruThreshold());
	cfg.SetExpandedTagThreshold(pView->GetDeepDanbooruExpandedThreshold());
	cfg.SetAutoAddInterrogation(pView->GetDeepDanbooruAutoAdd());
	const int nBackend = pView->GetInterrogateBackendIndex();
	if (nBackend >= static_cast<int>(InterrogateBackend::Both)
		&& nBackend <= static_cast<int>(InterrogateBackend::ClipOnly))
	{
		cfg.SetInterrogateBackendMode(static_cast<InterrogateBackend>(nBackend));
	}
	cfg.SetClipThreshold(pView->GetClipThreshold());
	cfg.SetClipScriptsDir(pView->GetClipScriptsDir());
	cfg.SetClipPromoteAcceptCount(pView->GetClipPromoteAcceptCount());
	cfg.SetClipAutoPromote(pView->GetClipAutoPromote());
	cfg.SetClipInterrogateDebug(pView->GetClipInterrogateDebug());
	cfg.Save();
}

void SettingsViewController::OnRefreshAiModelStatus()
{
	SaveAiModelSettingsFromView();
	RefreshAiModelStatus();
}

void SettingsViewController::OnResetAiModel()
{
	SettingsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	SaveAiModelSettingsFromView();

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	const wxString sConfirm = wxString::Format(
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_AI_MODEL_RESET_CONFIRM_FMT),
		wxString(cfg.ProjectName().c_str(), wxConvUTF8),
		wxString(DeepDanbooruConfig::BaselineProjectName(), wxConvUTF8));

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

	const AiModelResetResult result = ResetAiModelToBaseline(cfg);
	if (result.bSuccess)
	{
		wxLogStatus("%s",
			Localization::instance().GetString(STRING_ID::STR_SETTINGS_AI_MODEL_RESET_OK));
		RefreshAiModelStatus();
	}
	else
	{
		const wxString sFail = wxString::Format(
			Localization::instance().GetString(STRING_ID::STR_SETTINGS_AI_MODEL_RESET_FAIL_FMT),
			wxString(result.sError.c_str(), wxConvUTF8));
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

	const ClipTrainLoraPreview preview = BuildClipTrainLoraPreview();
	ClipTrainLoraDialog dialog(pView, preview);
	if (wxID_OK != dialog.ShowModal())
	{
		return;
	}

	if (dialog.IsTrainingBlocked())
	{
		return;
	}

	if (!ExportMergedClipTrainCsv(preview.sTempCsvPath))
	{
		wxLogError("%s", Localization::instance().GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_FAIL));
		return;
	}

	wxBusyInfo busy(
		Localization::instance().GetString(STRING_ID::STR_SETTINGS_CLIP_TRAIN_LORA_BUSY),
		pView);

	std::string sError;
	if (ClipTrainLoraFromFeedback(preview.sTempCsvPath, &sError))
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
