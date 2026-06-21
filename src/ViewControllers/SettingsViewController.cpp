#include "SettingsViewController.h"

#include "DeepDanbooruConfig.h"
#include "Localization.h"
#include "SettingsView.h"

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

void SettingsViewController::OnCategoryChanged(int nCategoryIndex)
{
	(void)nCategoryIndex;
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
	SaveAiModelSettingsFromView();
}

void SettingsViewController::LoadAiModelSettingsIntoView()
{
	SettingsView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	const DeepDanbooruConfig& cfg = DeepDanbooruConfig::instance();
	pView->SetDeepDanbooruRoot(cfg.RootDir());
	pView->SetDeepDanbooruProject(cfg.ProjectName());
	pView->SetDeepDanbooruPython(cfg.PythonPath());
	pView->SetDeepDanbooruDatabase(cfg.DatabasePath());
	pView->SetDeepDanbooruImagesDir(cfg.ImagesDir());
	pView->SetDeepDanbooruThreshold(cfg.DefaultThreshold());
	pView->SetDeepDanbooruAutoAdd(cfg.AutoAddInterrogation());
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
	cfg.SetAutoAddInterrogation(pView->GetDeepDanbooruAutoAdd());
	cfg.Save();
}
