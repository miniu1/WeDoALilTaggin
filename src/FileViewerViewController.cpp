#include "FileViewerViewController.h"

#include "FileViewerView.h"
#include "ViewManager.h"

FileViewerViewController::FileViewerViewController(FileViewerView* pView)
	: Base(pView)
{
}

void FileViewerViewController::Init()
{
	FileViewerView* const pView = GetView();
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
