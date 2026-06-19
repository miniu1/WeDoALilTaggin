#ifndef ATTRIBUTE_DETAILS_VIEW_CONTROLLER_H
#define ATTRIBUTE_DETAILS_VIEW_CONTROLLER_H

#include "ViewController.h"

class AttributeDetailsView;
class IModelProvider;

/* ========================================================================= */
/* ===================== AttributeDetailsViewController ===================== */
/* ========================================================================= */
/* Controller for AttributeDetailsView. The view's dismiss intent (OK button)
   is handled by the inherited ViewController::Init, which pops the view off
   the ViewManager stack, so this controller needs no behaviour of its own.
   Mirrors TagDetailsViewController. */
/* ========================================================================= */
class AttributeDetailsViewController : public TypedController<AttributeDetailsView>
{
public:
	using Base = TypedController<AttributeDetailsView>;

	explicit AttributeDetailsViewController(AttributeDetailsView* pView, IModelProvider* pModels);

	void Init() override;

	void HandleAddTagValue();
};

#endif
