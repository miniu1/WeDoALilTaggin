#ifndef TAG_DETAILS_VIEW_CONTROLLER_H
#define TAG_DETAILS_VIEW_CONTROLLER_H

#include "ViewController.h"

class TagDetailsView;
class IModelProvider;

/* ========================================================================= */
/* ======================== TagDetailsViewController ======================== */
/* ========================================================================= */
/* Controller for TagDetailsView. The view's dismiss intent (OK button) is
   handled by the inherited ViewController::Init, which pops the view off the
   ViewManager stack, so this controller needs no behaviour of its own. */
/* ========================================================================= */
class TagDetailsViewController : public TypedController<TagDetailsView>
{
public:
	using Base = TypedController<TagDetailsView>;

	explicit TagDetailsViewController(TagDetailsView* pTagDetailsView, IModelProvider* pModels);

	void Init() override;

protected:
	void OnLanguageChanged() override;
};

#endif
