#include "SettingsViewController.h"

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
