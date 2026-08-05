#ifndef SIDE_BAR_VIEW_CONTROLLER_H
#define SIDE_BAR_VIEW_CONTROLLER_H

#include "ViewController.h"

class SideBarView;
class ViewNavLink;
class IModelProvider;

/* ========================================================================= */
/* ======================== SideBarViewController ========================== */
/* ========================================================================= */
/* Controller for the frame-owned navigation sidebar. Routes nav-link clicks
   through ViewManager and relies on the base language/theme listeners to
   refresh labels and colours. */
/* ========================================================================= */
class SideBarViewController : public TypedController<SideBarView>
{
public:
	using Base = TypedController<SideBarView>;

	explicit SideBarViewController(SideBarView* pView, IModelProvider* pModels);

	void HandleViewNavLinkClick(const ViewNavLink& rViewLink);
};

#endif
