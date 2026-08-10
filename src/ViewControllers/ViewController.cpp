#include "ViewController.h"

#include "BaseView.h"
#include "LocalizationModel.h"
#include "Theme.h"
#include "ViewManager.h"

ViewController::~ViewController()
{
	if (0 != m_languageListenerId)
	{
		/* Listeners live on the Localization singleton (all adapters delegate
		   there). Do not call Loc() here: TagginFrame deletes m_pModels before
		   wx destroys child views, so m_pModels may already be freed. */
		LocalizationModel::Default().RemoveLanguageChangedListener(m_languageListenerId);
		m_languageListenerId = 0;
	}
	if (0 != m_themeListenerId)
	{
		Theme::instance().RemoveThemeChangedListener(m_themeListenerId);
		m_themeListenerId = 0;
	}
}

ILocalizationModel& ViewController::Loc() const
{
	if (NULL != m_pModels)
	{
		return m_pModels->Localization();
	}
	return LocalizationModel::Default();
}

wxString ViewController::Tr(STRING_ID kStringId) const
{
	return Loc().GetString(kStringId);
}

wxString ViewController::TrDefault(STRING_ID kStringId) const
{
	return Loc().GetDefaultString(kStringId);
}

void ViewController::LocalizeView()
{
	BaseView* const pView = GetView();
	if (NULL != pView)
	{
		pView->UpdateLabels();
	}
}

void ViewController::OnLanguageChanged()
{
	LocalizeView();
}

void ViewController::ThemeView()
{
	BaseView* const pView = GetView();
	if (NULL != pView)
	{
		pView->ApplyTheme();
	}
}

void ViewController::OnThemeChanged()
{
	ThemeView();
}

void ViewController::HandleDismiss()
{
	BaseView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	ViewManager::instance().DeactivateView(pView->GetAppViewId());
}

void ViewController::Init()
{
	if (NULL == GetView())
	{
		return;
	}

	m_languageListenerId = Loc().AddLanguageChangedListener(
		[this]() { OnLanguageChanged(); });

	m_themeListenerId = Theme::instance().AddThemeChangedListener(
		[this]() { OnThemeChanged(); });
}
