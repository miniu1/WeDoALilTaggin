#ifndef ATTRIBUTE_DETAILS_VIEW_CONTROLLER_H
#define ATTRIBUTE_DETAILS_VIEW_CONTROLLER_H

#include "ViewController.h"
#include "UniqueGenericEntity.h"

class AttributeDetailsView;
class IModelProvider;

/* ========================================================================= */
/* ===================== AttributeDetailsViewController ===================== */
/* ========================================================================= */
/* Controller for AttributeDetailsView. Dismissal goes through
   ViewController::HandleDismiss. Detail chips/actions call Handle* methods. */
/* ========================================================================= */
class AttributeDetailsViewController : public TypedController<AttributeDetailsView>
{
public:
	using Base = TypedController<AttributeDetailsView>;

	explicit AttributeDetailsViewController(AttributeDetailsView* pView, IModelProvider* pModels);

	void Init() override;

	void HandleNavigate(ENTITY_TYPE_T kind, PGenEntity pObj);
	void HandleAddTagValue();
};

#endif
