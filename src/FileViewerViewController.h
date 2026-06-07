#ifndef FILE_VIEWER_VIEW_CONTROLLER_H
#define FILE_VIEWER_VIEW_CONTROLLER_H

#include "ViewController.h"

class FileViewerView;

/* ========================================================================= */
/* ======================== FileViewerViewController ======================= */
/* ========================================================================= */
/* Controller for FileViewerView. Routes the view's dismiss intent (OK button)
   to ViewManager::DeactivateView so the stack pops back to the previous view
   without the frame tracking navigation state. Mirrors TagViewerViewController. */
/* ========================================================================= */
class FileViewerViewController : public TypedController<FileViewerView>
{
public:
	using Base = TypedController<FileViewerView>;

	explicit FileViewerViewController(FileViewerView* pView);

	void Init() override;
};

#endif
