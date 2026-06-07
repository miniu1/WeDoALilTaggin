#include "EntityViewerViewController.h"

#include "EntityViewerView.h"
#include "ViewManager.h"

EntityViewerViewController::EntityViewerViewController(EntityViewerView* pView)
	: Base(pView)
{
}

void EntityViewerViewController::Init()
{
	EntityViewerView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	pView->SetOnDismiss(
		[this]() {
			ViewManager::instance().DeactivateView(GetView()->GetAppViewId());
		}
	);
}
