#include "ViewController.h"

#include "BaseView.h"
#include "ViewManager.h"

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
}
