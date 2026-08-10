#ifndef TAG_DETAILS_VIEW_CONTROLLER_H
#define TAG_DETAILS_VIEW_CONTROLLER_H

#include "ViewController.h"
#include "UniqueGenericEntity.h"

class TagDetailsView;
class IModelProvider;

/* ========================================================================= */
/* ======================== TagDetailsViewController ======================== */
/* ========================================================================= */
/* Controller for TagDetailsView. Dismissal goes through
   ViewController::HandleDismiss. Usage chips call HandleNavigate. */
/* ========================================================================= */
class TagDetailsViewController : public TypedController<TagDetailsView>
{
public:
	using Base = TypedController<TagDetailsView>;

	explicit TagDetailsViewController(TagDetailsView* pTagDetailsView, IModelProvider* pModels);

	void Init() override;

	void HandleNavigate(ENTITY_TYPE_T kind, PGenEntity pObj);

protected:
	void OnLanguageChanged() override;
};

#endif
