#include "SideBarViewController.h"

#include "SideBarView.h"
#include "ViewManager.h"
#include "ViewNavLink.h"

SideBarViewController::SideBarViewController(SideBarView* pView, IModelProvider* pModels)
	: Base(pView, pModels)
{
}

void SideBarViewController::HandleViewNavLinkClick(const ViewNavLink& rViewLink)
{
	ViewManager::instance().RequestView(rViewLink.GetAppView());
}
