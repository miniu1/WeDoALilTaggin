#ifndef ATTRIBUTE_VIEWER_VIEW_CONTROLLER_H
#define ATTRIBUTE_VIEWER_VIEW_CONTROLLER_H

#include "ViewController.h"

class AttributeViewerView;

/* ========================================================================= */
/* ===================== AttributeViewerViewController ===================== */
/* ========================================================================= */
/* Controller for AttributeViewerView. The view's dismiss intent (OK button)
   is handled by the inherited ViewController::Init, which pops the view off
   the ViewManager stack, so this controller needs no behaviour of its own.
   Mirrors TagViewerViewController. */
/* ========================================================================= */
class AttributeViewerViewController : public TypedController<AttributeViewerView>
{
public:
	using Base = TypedController<AttributeViewerView>;

	explicit AttributeViewerViewController(AttributeViewerView* pView);
};

#endif
