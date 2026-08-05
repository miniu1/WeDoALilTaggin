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

void ViewController::Init()
{
	BaseView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	/* Default dismissal: pop whatever view is currently on top. Detail/viewer
	   views that only need this behaviour can rely on the base controller and
	   skip writing an Init() of their own. */
	pView->SetOnDismiss(
		[this]() {
			ViewManager::instance().DeactivateView(GetView()->GetAppViewId());
		}
	);

	m_languageListenerId = Loc().AddLanguageChangedListener(
		[this]() { OnLanguageChanged(); });

	m_themeListenerId = Theme::instance().AddThemeChangedListener(
		[this]() { OnThemeChanged(); });

	LocalizeView();
}
