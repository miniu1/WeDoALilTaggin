#ifndef TAG_VIEWER_VIEW_CONTROLLER_H
#define TAG_VIEWER_VIEW_CONTROLLER_H

#include "ViewController.h"

class TagViewerView;

/* ========================================================================= */
/* ======================== TagViewerViewController ======================== */
/* ========================================================================= */
/* Controller for TagViewerView. The view's dismiss intent (OK button) is
   handled by the inherited ViewController::Init, which pops the view off the
   ViewManager stack, so this controller needs no behaviour of its own. */
/* ========================================================================= */
class TagViewerViewController : public TypedController<TagViewerView>
{
public:
	using Base = TypedController<TagViewerView>;

	explicit TagViewerViewController(TagViewerView* pTagViewerView);
};

#endif
