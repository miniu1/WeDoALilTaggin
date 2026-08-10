#ifndef BASE_VIEW_H
#define BASE_VIEW_H

#include <wx/wx.h>

#include "ViewManager.h" /* AppView, ViewArgs */
#include "Localization.h"

class ViewController;  /* forward decl - owned controller (ViewController.h) */
class IModelProvider;  /* forward decl - injected model mediator */

/* ========================================================================= */
/* ================================ BaseView =============================== */
/* ========================================================================= */
/* Common base for every wxPanel-derived view/panel in the application.
   Centralizes two concerns that previously lived in individual views:

     1. Activation: the ViewManager calls Activate() when a view is requested
        to be shown (and Deactivate() on the view being switched away from).
        The default implementation shows / hides this window; override
        Activate() to add view-specific refresh behaviour (call the base).

     2. Controller ownership (MVC): every view owns a ViewController from
        construction onward. BaseView installs a default base controller in its
        constructor; ViewFactory-driven views override CreateViewController()
        and FinishInit(pModels) swaps in the concrete controller before
        BuildWidgets/ApplyTheme/UpdateLabels, then calls Init() after those so
        controllers can do first-paint / model sync against real widgets. The
        model provider is threaded into the controller (the view never stores
        it). The view deletes whichever controller it holds in its destructor.

   Views capture UI events and delegate to their controller's Handle* methods;
   controllers do not install callbacks into views.

   BaseView deliberately does NOT expose a typed GetController() accessor.
   Views that own a concrete controller derive from TypedView<TController>
   instead, which supplies a typed GetController() without each pair
   hand-writing the down-cast. Controller() returns the always-present base
   interface and is safe during construction before SetController() runs.
   m_pController is protected so TypedView can reach it. */
/* ========================================================================= */
class BaseView : public wxPanel
{
public:
	BaseView();

	BaseView(wxWindow*      pParent,
	         AppView        appView = AppView::None,
	         wxWindowID     id      = wxID_ANY,
	         const wxPoint& pos     = wxDefaultPosition,
	         const wxSize&  size    = wxDefaultSize,
	         long           nStyle  = wxTAB_TRAVERSAL);

	virtual ~BaseView();

	/* This view's identity in the ViewManager's stack (supplied at
	   construction), or AppView::None for sub-panels/widgets that the manager
	   does not track. */
	AppView GetAppViewId() const { return m_appView; }

	/* Make this view visible. Called by ViewManager when the view is
	   requested; pArgs carries optional view-specific data (may be NULL) that
	   a derived view down-casts to its own ViewArgs subtype. The default
	   ignores pArgs and just shows the panel - override to consume the
	   payload / add refresh logic (and call BaseView::Activate). */
	virtual void Activate(const ViewArgs* pArgs = NULL);

	/* Hide this view. Called by ViewManager on the outgoing view. */
	virtual void Deactivate();

	/* Refresh every user-facing label on this view from the current language.
	   Called from FinishInit() after ApplyTheme, and again via the controller
	   when the language changes. Override in concrete views; widgets are
	   constructed with blank placeholders until the first call. */
	virtual void UpdateLabels();

	/* Apply the active theme palette to this view's own widgets. Called from
	   FinishInit() and again via the controller when the theme changes.
	   Override in concrete views for view-specific colour handling. */
	virtual void ApplyTheme();

	/* Create child controls and sizers. Called from FinishInit() once the view
	   object is fully constructed. Override in views that defer widget
	   creation past the constructor (e.g. CatalogView). */
	virtual void BuildWidgets();

	/* Attach a controller to this view. Takes ownership: any previously held
	   controller is deleted first, and the new one is deleted with the view.
	   Does NOT call Init() on the controller - FinishInit drives that once
	   the view's sub-widgets exist. */
	void SetController(ViewController* pController);

	/* Ask the controller to dismiss this view (typically pop it from the
	   ViewManager stack). Falls back to Deactivate() when no controller is
	   present. */
	void Dismiss();

	/* Called once by ViewFactory after the concrete view is fully constructed.
	   Order: WireController (install concrete controller) → BuildWidgets →
	   ApplyTheme → UpdateLabels → Controller()->Init(). Init stays last so
	   controllers can sync model state into widgets created in BuildWidgets.
	   pModels is threaded into the controller; the view does not keep it.
	   Virtual so a view that needs the provider for child FinishInit (e.g.
	   CatalogView) can override, init children, then call
	   BaseView::FinishInit(pModels). */
	virtual void FinishInit(IModelProvider* pModels);

protected:
	/* The always-present base controller (never NULL after construction).
	   Returns the base interface so it is safe even before a concrete
	   controller is installed; views needing the concrete type use the typed
	   GetController() supplied by TypedView (valid only after SetController). */
	ViewController* Controller() const { return m_pController; }

	/* Localized string for this view's controller; empty if no controller. */
	wxString GetString(STRING_ID kStringId) const;

	/* Factory method: override in concrete views to return the typed
	   controller, wired to pModels. Default returns a base ViewController. */
	virtual ViewController* CreateViewController(IModelProvider* pModels);

	/* Install the concrete controller (CreateViewController + SetController).
	   Does not call Init(); FinishInit runs Init after BuildWidgets. */
	void WireController(IModelProvider* pModels);

	ViewController* m_pController; /* owned; deleted in the destructor */
	AppView         m_appView;     /* stack identity, or AppView::None    */
};

/* ========================================================================= */
/* ============================== TypedView ================================ */
/* ========================================================================= */
/* Intermediate base for views that own a controller. Supplies typed
   GetController() so concrete views need only forward-declare their controller
   in the header; the static_cast is instantiated in the view's .cpp. */
/* ========================================================================= */
template <typename TController>
class TypedView : public BaseView
{
public:
	using BaseView::BaseView;

	TController* GetController() const
	{
		return static_cast<TController*>(m_pController);
	}
};

#endif
