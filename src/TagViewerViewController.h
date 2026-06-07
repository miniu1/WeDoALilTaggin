#ifndef TAG_VIEWER_VIEW_CONTROLLER_H
#define TAG_VIEWER_VIEW_CONTROLLER_H

#include "ViewController.h"
#include "TagViewerView.h" /* complete type required for covariant GetView() */

/* ========================================================================= */
/* ======================== TagViewerViewController ======================== */
/* ========================================================================= */
/* Controller for TagViewerView. Routes the view's dismiss intent (OK button)
   to ViewManager::DeactivateView so the stack pops back to the previous
   view without the frame tracking navigation state. */
/* ========================================================================= */
class TagViewerViewController : public ViewController
{
public:
	explicit TagViewerViewController(TagViewerView* pTagViewerView);

	void Init() override;

	/* Covariant override of ViewController::GetView(): returns the concrete
	   view (down-cast of the base's m_pView), so we need no duplicate member. */
	TagViewerView* GetView() const override
	{
		return static_cast<TagViewerView*>(ViewController::GetView());
	}
};

#endif
