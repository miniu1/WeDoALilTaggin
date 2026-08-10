#ifndef VIEW_CONTROLLER_H
#define VIEW_CONTROLLER_H

#include "../Models/IModelProvider.h"
#include "../Models/ILocalizationModel.h"
#include "../Theme.h"

class BaseView;

/* ========================================================================= */
/* ============================= ViewController ============================ */
/* ========================================================================= */
/* The "C" in MVC. A controller owns decision-making for a single view: it
   mediates between the view and the data layer, keeping the views themselves
   thin widgets that capture input and call Handle* methods here. Every
   BaseView can hold (and owns) one controller; a view that needs no behaviour
   simply leaves the default base controller in place.

   Lifetime: the controlled BaseView owns its controller and deletes it. A
   controller therefore holds its view by a non-owning pointer. FinishInit
   installs the concrete controller before BuildWidgets, then calls Init()
   after widgets exist so the controller can sync model state into the view. */
/* ========================================================================= */
class ViewController
{
public:
	explicit ViewController(BaseView* pView, IModelProvider* pModels = nullptr)
		: m_pView(pView),
		  m_pModels(pModels),
		  m_languageListenerId(0),
		  m_themeListenerId(0)
	{
	}
	virtual ~ViewController();

	ViewController(const ViewController&)            = delete;
	ViewController& operator=(const ViewController&) = delete;

	/* Translate a string id through the localization model. Views should use
	   this (via their controller) rather than calling Localization directly. */
	wxString Tr(STRING_ID kStringId) const;

	/* Builtin English default for kStringId (ignores the active language). */
	wxString TrDefault(STRING_ID kStringId) const;

	/* Push localized labels into the controlled view. Controllers override
	   OnLanguageChanged() when they need extra refresh beyond UpdateLabels(). */
	void LocalizeView();

	/* Push the active theme palette into the controlled view. Controllers
	   override OnThemeChanged() when they need extra refresh beyond
	   ApplyTheme(). */
	void ThemeView();

	/* Default dismissal: pop this view off the ViewManager stack. Views call
	   this via BaseView::Dismiss(); override when a view needs different
	   close behaviour. */
	virtual void HandleDismiss();

	/* Called once after the view's widgets are built/themed/localized. The
	   default registers language and theme listeners. Controllers that override
	   Init() should call ViewController::Init() to keep those listeners.
	   Controllers must not install callbacks into their views; views capture
	   events and call Handle* methods instead. */
	virtual void Init();

	/* The canonical view pointer. Controllers that need a concrete view type
	   derive from TypedController<TView> instead, which supplies typed
	   GetView() without each pair hand-writing the down-cast. */
	BaseView* GetView() const { return m_pView; }

protected:
	/* Non-owning pointer to the application model mediator, injected from
	   TagginFrame through the view/controller tree. NULL only for the
	   default base controller installed on views built without a provider. */
	IModelProvider* Models() const { return m_pModels; }

	/* Localization model; falls back to a default adapter when no provider
	   is wired (e.g. the placeholder base controller). */
	ILocalizationModel& Loc() const;

	/* Hook for controllers that must refresh model-backed content (not just
	   static labels) when the language changes. The default only calls
	   LocalizeView(). */
	virtual void OnLanguageChanged();

	/* Hook for controllers that must refresh beyond ApplyTheme() when the
	   theme changes. The default only calls ThemeView(). */
	virtual void OnThemeChanged();

	BaseView*       m_pView;    /* non-owning; the view owns this controller */
	IModelProvider* m_pModels;  /* non-owning; owned by TagginFrame         */
	LanguageListenerId m_languageListenerId;
	ThemeListenerId    m_themeListenerId;
};

/* ========================================================================= */
/* ============================ TypedController ============================ */
/* ========================================================================= */
/* Intermediate base for controllers bound to a single view type. Supplies
   typed GetView() so concrete controllers need only forward-declare their
   view in the header; the static_cast is instantiated in the controller's
   .cpp. Mirrors TypedView on the view side. */
/* ========================================================================= */
template <typename TView>
class TypedController : public ViewController
{
public:
	explicit TypedController(TView* pView, IModelProvider* pModels = nullptr)
		: ViewController(pView, pModels)
	{
	}

	TView* GetView() const
	{
		return static_cast<TView*>(ViewController::GetView());
	}
};

#endif
