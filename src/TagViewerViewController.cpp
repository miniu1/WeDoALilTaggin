#include "TagViewerViewController.h"

#include "TagViewerView.h"
#include "ViewManager.h"

TagViewerViewController::TagViewerViewController(TagViewerView* pTagViewerView)
	: ViewController(pTagViewerView)
{
}

void TagViewerViewController::Init()
{
	TagViewerView* const pTagViewer = GetView();
	if (NULL == pTagViewer)
	{
		return;
	}

	pTagViewer->SetOnDismiss(
		[this]() {
			ViewManager::instance().DeactivateView(GetView()->GetAppViewId());
		}
	);
}
