#ifndef FILE_VIEWER_VIEW_CONTROLLER_H
#define FILE_VIEWER_VIEW_CONTROLLER_H

#include "ViewController.h"

class FileViewerView;

/* ========================================================================= */
/* ======================== FileViewerViewController ======================= */
/* ========================================================================= */
/* Controller for FileViewerView. The view's dismiss intent (OK button) is
   handled by the inherited ViewController::Init, which pops the view off the
   ViewManager stack, so this controller needs no behaviour of its own.
   Mirrors TagViewerViewController. */
/* ========================================================================= */
class FileViewerViewController : public TypedController<FileViewerView>
{
public:
	using Base = TypedController<FileViewerView>;

	explicit FileViewerViewController(FileViewerView* pView);
};

#endif
