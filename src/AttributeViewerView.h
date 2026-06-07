#ifndef ATTRIBUTE_VIEWER_VIEW_H
#define ATTRIBUTE_VIEWER_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of AttributeViewerArgs) */
#include "Attribute.h"   /* PAttr */

#include <functional>

/** Forward Declarations */
class wxButton;
class wxTextCtrl;
class AttributeViewerViewController; /* owned controller; GetController() in .cpp */

/* Activation payload for this view: the attribute to display. Passed through
   ViewManager::RequestView and consumed in Activate(). */
struct AttributeViewerArgs : public ViewArgs
{
	PAttr pAttr = NULL;
};

/* ========================================================================= */
/* ========================== AttributeViewerView ========================== */
/* ========================================================================= */
/* Read-only detail view onto a single Attribute. Renders the attribute as
   pretty-printed JSON (see EntityJson) inside a read-only multiline text
   control, with an OK button that dismisses the view (pops the view stack via
   the controller). Mirrors TagViewerView's passive-view convention. */
/* ========================================================================= */
class AttributeViewerView : public TypedView<AttributeViewerViewController>
{
public:
	using Base = TypedView<AttributeViewerViewController>;

	using OnDismissCb = std::function<void()>;

	AttributeViewerView(wxWindow* pParent, PAttr pAttr = NULL);

	AppView GetAppViewId() const { return AppView::AttributeViewer; }

	/* Shown via ViewManager. Reads the attribute from an AttributeViewerArgs
	   payload (if supplied) before making the view visible. */
	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	/* Point the view at a different attribute and refresh the JSON. Safe to
	   pass NULL (the display is cleared to "null"). */
	void SetAttribute(PAttr pAttr);
	PAttr GetAttribute() const { return m_pAttr; }

	/* Fired when the user clicks OK. When left unset, OK simply hides the
	   view via BaseView::Deactivate. */
	void SetOnDismiss(OnDismissCb fn) { m_fnOnDismiss = std::move(fn); }

private:
	void UpdateJson();
	void OnOkClicked(wxCommandEvent& rEvent);

	PAttr       m_pAttr; /* non-owning; owned by the data layer */

	wxTextCtrl* m_pJsonText;
	wxButton*   m_pOkBtn;

	OnDismissCb m_fnOnDismiss;
};

#endif
