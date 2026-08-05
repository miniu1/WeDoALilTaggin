#ifndef VIEW_CONTROLLER_H
#define VIEW_CONTROLLER_H

#include "../Models/IModelProvider.h"
#include "../Models/ILocalizationModel.h"
#include "../Theme.h"

class BaseView;

/* ========================================================================= */
/* ============================= ViewController ============================ */
/* ========================================================================= */
/* The "C" in MVC. A controller owns the behavioural wiring for a single view:
   it mediates notifications between the view's sub-views and (eventually)
   talks to the data layer, keeping the views themselves thin, passive
   widgets. Every BaseView can hold (and owns) one controller; a view that
   needs no behaviour simply leaves it NULL.

   Lifetime: the controlled BaseView owns its controller and deletes it. A
   controller therefore holds its view by a non-owning pointer. Construct the
   controller after the view's sub-widgets exist, then call Init() once to let
   it grab those sub-views and install its wiring. */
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

	/* Called once, after the view's widgets are built, so the controller can
	   resolve its sub-views and install its mediation wiring. The default
	   installs the standard dismiss handler on the view (Dismiss() pops the
	   view off the ViewManager stack), so simple read-only/detail views need
	   no controller of their own beyond this base. Controllers that override
	   Init() replace this behaviour; call ViewController::Init() to keep it. */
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
