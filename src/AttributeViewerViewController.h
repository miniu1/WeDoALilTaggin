#ifndef ATTRIBUTE_VIEWER_VIEW_CONTROLLER_H
#define ATTRIBUTE_VIEWER_VIEW_CONTROLLER_H

#include "ViewController.h"

class AttributeViewerView;

/* ========================================================================= */
/* ===================== AttributeViewerViewController ===================== */
/* ========================================================================= */
/* Controller for AttributeViewerView. Routes the view's dismiss intent (OK
   button) to ViewManager::DeactivateView so the stack pops back to the
   previous view without the frame tracking navigation state. Mirrors
   TagViewerViewController. */
/* ========================================================================= */
class AttributeViewerViewController : public TypedController<AttributeViewerView>
{
public:
	using Base = TypedController<AttributeViewerView>;

	explicit AttributeViewerViewController(AttributeViewerView* pView);

	void Init() override;
};

#endif
