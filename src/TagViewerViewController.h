#ifndef TAG_VIEWER_VIEW_CONTROLLER_H
#define TAG_VIEWER_VIEW_CONTROLLER_H

#include "ViewController.h"

class TagViewerView;

/* ========================================================================= */
/* ======================== TagViewerViewController ======================== */
/* ========================================================================= */
/* Controller for TagViewerView. Routes the view's dismiss intent (OK button)
   to ViewManager::DeactivateView so the stack pops back to the previous
   view without the frame tracking navigation state. */
/* ========================================================================= */
class TagViewerViewController : public TypedController<TagViewerView>
{
public:
	using Base = TypedController<TagViewerView>;

	explicit TagViewerViewController(TagViewerView* pTagViewerView);

	void Init() override;
};

#endif
