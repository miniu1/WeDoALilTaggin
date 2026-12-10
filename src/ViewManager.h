#ifndef VIEW_MANAGER_H
#define VIEW_MANAGER_H

#include <cstddef> /* NULL */
#include <functional>
#include <vector>

/* Forward declarations - the manager only needs pointers. */
class ViewLayout;

/* ========================================================================= */
/* =============================== ViewManager ============================= */
/* ========================================================================= */
/* Mediator that owns switching between the application's top-level content
   views (catalog, search results, ...). Colleagues request a view change
   through RequestView instead of reaching into the frame or into each other.

   The manager tracks a stack of activated views (top = visible). RequestView
   pushes a new view onto the stack; DeactivateView pops the top after
   verifying the caller is the current top view. It delegates show/hide to a
   ViewLayout (which owns view creation and placement). It does NOT own any
   surrounding frame chrome (the global search bar, the outer sizer, the
   relayout) - those belong to the frame, which is notified of a switch
   through the OnViewChanged callback so it can update its own chrome.

   View-specific data is passed opaquely as ViewArgs so RequestView stays
   generic across present and future views; each view down-casts the payload
   it understands inside its Activate override. */
/* ========================================================================= */

enum class AppView
{
	Catalog,        /* FilesPanel + FileInfoPanel (the default view)      */
	Library,        /* LibraryView (browse-everything list, paged)        */
	SearchResults,  /* SearchResultsView                                  */
	TagDetails,     /* TagDetailsView (single-tag detail)                 */
	AttributeDetails,/* AttributeDetailsView (single-attribute detail, JSON)*/
	EntityDetails,  /* EntityDetailsView (single-entity detail, JSON)     */
	FileDetails,    /* FileDetailsView (single-file detail, image + JSON) */
	Settings,       /* SettingsView (application preferences)            */
	None            /* sentinel: a sub-panel/widget not tracked by the stack */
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

	/* Push (or re-activate) a view. pArgs carries optional view-specific data
	   and is forwarded verbatim to the target view's Activate (may be NULL).
	   When the requested view is already on top, only re-activates it (no
	   push) so e.g. a fresh search query does not flicker. When it sits
	   directly beneath the top, pops once instead of pushing a duplicate. */
	void RequestView(AppView view, const ViewArgs* pArgs = NULL);

	/* Pop the top view when it dismisses itself. view must match the current
	   stack top; otherwise the request is ignored. The root view (bottom of
	   stack) is never popped. */
	void DeactivateView(AppView view);

	/* Pop the current top view and return to the one beneath it, whatever it
	   is. No-op when only the root view remains. Use for a generic back/close
	   gesture (e.g. the global search bar) where the caller should not assume
	   which view is currently shown or which one it returns to. This is
	   introduced specifically for the global search bar which belongs to the
	   frame, not to any views, so it requires special handling. */
	void DismissCurrentView();

	AppView CurrentView() const;

	/* Non-owning layout used for frame-level overlays (mini player). */
	ViewLayout* GetLayout() const { return m_pLayout; }

private:
	ViewManager();
	~ViewManager() = default;

	ViewLayout*              m_pLayout;
	OnViewChangedCb          m_onViewChanged;
	std::vector<AppView>     m_stack;
};

#endif
