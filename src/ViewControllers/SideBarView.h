#ifndef SIDE_BAR_VIEW_H
#define SIDE_BAR_VIEW_H

#include <memory>
#include <vector>

#include "BaseView.h"
#include "ViewNavLink.h"

class SideBarViewController;
class IModelProvider;

/* ========================================================================= */
/* ============================== SideBarView ============================== */
/* ========================================================================= */
/* Frame-owned left navigation chrome (AppView::None). Not registered with
   ViewLayout / ViewFactory. Hosts ViewNavLink buttons for Catalog, Library,
   and Settings. */
/* ========================================================================= */
class SideBarView : public TypedView<SideBarViewController>
{
public:
	using Base = TypedView<SideBarViewController>;

	SideBarView(wxWindow* pParent, const std::vector<NavLink>& rNavLinks);

	void UpdateLabels() override;
	void ApplyTheme() override;

protected:
	void BuildWidgets() override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	void OnViewNavLinkClick(const ViewNavLink& rViewLink);
	void EnsureDefaultNavLabels();
	int  ComputeFixedSideBarWidthPx();

	std::vector<NavLink>                      m_NavLinks;
	std::vector<std::unique_ptr<ViewNavLink>> m_ViewNavLinks;
	std::vector<wxString>                     m_DefaultNavLabels;
};

#endif
