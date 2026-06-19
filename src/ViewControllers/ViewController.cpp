#include "ViewController.h"

#include "BaseView.h"
#include "ViewManager.h"

ViewController::~ViewController()
{
	if (0 != m_languageListenerId)
	{
		Localization::instance().RemoveLanguageChangedListener(m_languageListenerId);
		m_languageListenerId = 0;
	}
}

wxString ViewController::Tr(STRING_ID kStringId) const
{
	return Localization::instance().GetString(kStringId);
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

	m_languageListenerId = Localization::instance().AddLanguageChangedListener(
		[this]() { OnLanguageChanged(); });

	LocalizeView();
}
