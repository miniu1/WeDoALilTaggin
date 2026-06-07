#ifndef ENTITY_VIEWER_VIEW_CONTROLLER_H
#define ENTITY_VIEWER_VIEW_CONTROLLER_H

#include "ViewController.h"

class EntityViewerView;

/* ========================================================================= */
/* ======================= EntityViewerViewController ====================== */
/* ========================================================================= */
/* Controller for EntityViewerView. Routes the view's dismiss intent (OK
   button) to ViewManager::DeactivateView so the stack pops back to the
   previous view without the frame tracking navigation state. Mirrors
   TagViewerViewController. */
/* ========================================================================= */
class EntityViewerViewController : public TypedController<EntityViewerView>
{
public:
	using Base = TypedController<EntityViewerView>;

	explicit EntityViewerViewController(EntityViewerView* pView);

	void Init() override;
};

#endif
