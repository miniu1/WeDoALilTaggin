#include "AttributeViewerViewController.h"

#include "AttributeViewerView.h"
#include "ViewManager.h"

AttributeViewerViewController::AttributeViewerViewController(
	AttributeViewerView* pView)
	: Base(pView)
{
}

void AttributeViewerViewController::Init()
{
	AttributeViewerView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	// TODO: i'm not sure about having to do this every time, should see if this behaviour can be done by default in the base view.
	pView->SetOnDismiss(
		[this]() {
			ViewManager::instance().DeactivateView(GetView()->GetAppViewId());
		}
	);
}
