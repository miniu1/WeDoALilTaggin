#ifndef VIEW_MANAGER_H
#define VIEW_MANAGER_H

#include <cstddef> /* NULL */
#include <functional>

/* Forward declarations - the manager only needs pointers. */
class ViewLayout;

/* ========================================================================= */
/* =============================== ViewManager ============================= */
/* ========================================================================= */
/* Mediator that owns switching between the application's top-level content
   views (catalog, search results, ...). Colleagues request a view change
   through RequestView instead of reaching into the frame or into each other.

   The manager is intentionally minimal: it tracks which view is current and
   delegates the actual show/hide to a ViewLayout (which owns view creation
   and placement). It does NOT own any surrounding frame chrome (the global
   search bar, the outer sizer, the relayout) - those belong to the frame,
   which is notified of a switch through the OnViewChanged callback so it can
   update its own chrome.

   View-specific data is passed opaquely as ViewArgs so RequestView stays
   generic across present and future views; each view down-casts the payload
   it understands inside its Activate override. */
/* ========================================================================= */

enum class AppView
{
	Catalog,       /* FilesPanel + FileInfoPanel (the default view) */
	SearchResults  /* SearchResultsView */
};

/* Base for per-view activation payloads. A view defines its own derived type
   (e.g. SearchResultsArgs) and down-casts it in its Activate override. The
   virtual destructor makes dynamic_cast available. */
struct ViewArgs
{
	virtual ~ViewArgs() {}
};

class ViewManager
{
public:
	static ViewManager& instance();

	ViewManager(const ViewManager&)            = delete;
	ViewManager& operator=(const ViewManager&) = delete;
	ViewManager(ViewManager&&)                 = delete;
	ViewManager& operator=(ViewManager&&)      = delete;

	/* Invoked AFTER a switch so the frame can update its own chrome (toggle
	   the global search bar, relayout, ...). Receives the now-current view. */
	using OnViewChangedCb = std::function<void(AppView)>;

	/* Register the layout that builds and shows the content views, plus an
	   optional callback for frame-owned chrome updates. The layout pointer is
	   non-owning and must outlive the manager (i.e. live for the frame's
	   lifetime). The layout must already be Init()'d. */
	void Init(ViewLayout*     pLayout,
	          OnViewChangedCb onViewChanged = OnViewChangedCb());

	/* Sole entry point: show the requested view. pArgs carries optional
	   view-specific data and is forwarded verbatim to the target view's
	   Activate (may be NULL when the view needs no data). */
	void RequestView(AppView view, const ViewArgs* pArgs = NULL);

	AppView CurrentView() const { return m_view; }

private:
	ViewManager();
	~ViewManager() = default;

	ViewLayout*     m_pLayout;
	OnViewChangedCb m_onViewChanged;
	AppView         m_view;
};

#endif
