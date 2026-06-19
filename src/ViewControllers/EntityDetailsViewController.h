#ifndef ENTITY_DETAILS_VIEW_CONTROLLER_H
#define ENTITY_DETAILS_VIEW_CONTROLLER_H

#include "ViewController.h"

class EntityDetailsView;
class IModelProvider;

/* ========================================================================= */
/* ======================= EntityDetailsViewController ====================== */
/* ========================================================================= */
/* Controller for EntityDetailsView. The view's dismiss intent (OK button) is
   handled by the inherited ViewController::Init, which pops the view off the
   ViewManager stack, so this controller needs no behaviour of its own.
   Mirrors TagDetailsViewController. */
/* ========================================================================= */
class EntityDetailsViewController : public TypedController<EntityDetailsView>
{
public:
	using Base = TypedController<EntityDetailsView>;

	explicit EntityDetailsViewController(EntityDetailsView* pView, IModelProvider* pModels);

	void Init() override;

	void HandleAddTag();
	void HandleAddAttribute();
	void HandleAddEntity();
};

#endif
