#ifndef ENTITY_VIEWER_VIEW_CONTROLLER_H
#define ENTITY_VIEWER_VIEW_CONTROLLER_H

#include "ViewController.h"

class EntityViewerView;

/* ========================================================================= */
/* ======================= EntityViewerViewController ====================== */
/* ========================================================================= */
/* Controller for EntityViewerView. The view's dismiss intent (OK button) is
   handled by the inherited ViewController::Init, which pops the view off the
   ViewManager stack, so this controller needs no behaviour of its own.
   Mirrors TagViewerViewController. */
/* ========================================================================= */
class EntityViewerViewController : public TypedController<EntityViewerView>
{
public:
	using Base = TypedController<EntityViewerView>;

	explicit EntityViewerViewController(EntityViewerView* pView);
};

#endif
