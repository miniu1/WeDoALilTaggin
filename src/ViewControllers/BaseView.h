#ifndef BASE_VIEW_H
#define BASE_VIEW_H

#include <wx/wx.h>

#include <functional>

#include "ViewManager.h" /* AppView, ViewArgs */

class ViewController;  /* forward decl - owned controller (ViewController.h) */

/* ========================================================================= */
/* ================================ BaseView =============================== */
/* ========================================================================= */
/* Common base for every wxPanel-derived view/panel in the application.
   Centralizes two concerns that previously lived in individual views:

     1. Activation: the ViewManager calls Activate() when a view is requested
        to be shown (and Deactivate() on the view being switched away from).
        The default implementation shows / hides this window; override
        Activate() to add view-specific refresh behaviour (call the base).

     2. Controller ownership (MVC): a view may own a ViewController that holds
        its behavioural wiring (mediating notifications between sub-views,
        talking to the data layer, ...). SetController() transfers ownership;
        the view deletes the controller in its destructor. Views that need no
        behaviour leave the controller NULL.

   BaseView deliberately does NOT expose a GetController() accessor. Views that
   own a controller derive from TypedView<TController> instead, which supplies
   a typed GetController() without each pair hand-writing the down-cast.
   m_pController is protected so TypedView can reach it. */
/* ========================================================================= */
class BaseView : public wxPanel
{
public:
	/* Fired when the view dismisses itself (e.g. an OK button). Installed by
	   the controller (see ViewController::Init), which by default routes it
	   through the ViewManager to pop the view off the stack. */
	using OnDismissCb = std::function<void()>;

	BaseView() : wxPanel(), m_pController(NULL), m_appView(AppView::None) {}

	BaseView(wxWindow*      pParent,
	         AppView        appView = AppView::None,
	         wxWindowID     id      = wxID_ANY,
	         const wxPoint& pos     = wxDefaultPosition,
	         const wxSize&  size    = wxDefaultSize,
	         long           nStyle  = wxTAB_TRAVERSAL)
		: wxPanel(pParent, id, pos, size, nStyle),
		  m_pController(NULL),
		  m_appView(appView)
	{
	}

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

	/* Attach a controller to this view. Takes ownership: any previously held
	   controller is deleted first, and the new one is deleted with the view.
	   Does NOT call Init() on the controller - the caller drives that once
	   the view's sub-widgets exist. */
	void SetController(ViewController* pController);

	/* Register the handler invoked by Dismiss(). The controller installs this
	   in its Init(); a derived view's "close" action (e.g. an OK button) just
	   calls Dismiss() and stays agnostic about what dismissal actually does. */
	void SetOnDismiss(OnDismissCb fn) { m_fnOnDismiss = std::move(fn); }

	/* Invoke the dismiss handler. When none was installed, falls back to
	   hiding this view so a standalone view still behaves sensibly. */
	void Dismiss();

protected:
	ViewController* m_pController; /* owned; deleted in the destructor */
	OnDismissCb     m_fnOnDismiss; /* installed by the controller        */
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
