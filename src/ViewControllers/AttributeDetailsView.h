#ifndef ATTRIBUTE_DETAILS_VIEW_H
#define ATTRIBUTE_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of AttributeDetailsArgs) */
#include "Attribute.h"   /* PAttr */

#include <functional>

/** Forward Declarations */
class wxButton;
class wxTextCtrl;
class AttributeDetailsViewController; /* owned controller; GetController() in .cpp */
class IModelProvider;

/* Activation payload for this view: the attribute to display. Passed through
   ViewManager::RequestView and consumed in Activate(). */
struct AttributeDetailsArgs : public ViewArgs
{
	PAttr pAttr = NULL;
};

/* ========================================================================= */
/* ========================== AttributeDetailsView ========================== */
/* ========================================================================= */
/* Read-only detail view onto a single Attribute. Renders the attribute as
   pretty-printed JSON (see EntityJson) inside a read-only multiline text
   control, with an OK button that dismisses the view (pops the view stack via
   the controller). Mirrors TagDetailsView's passive-view convention. */
/* ========================================================================= */
class AttributeDetailsView : public TypedView<AttributeDetailsViewController>
{
public:
	using Base = TypedView<AttributeDetailsViewController>;

	AttributeDetailsView(wxWindow* pParent, IModelProvider* pModels, PAttr pAttr = NULL);

	/* Shown via ViewManager. Reads the attribute from an AttributeDetailsArgs
	   payload (if supplied) before making the view visible. */
	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	/* Point the view at a different attribute and refresh the JSON. Safe to
	   pass NULL (the display is cleared to "null"). */
	void SetAttribute(PAttr pAttr);
	PAttr GetAttribute() const { return m_pAttr; }

private:
	void UpdateJson();
	void OnOkClicked(wxCommandEvent& rEvent);

	PAttr       m_pAttr; /* non-owning; owned by the data layer */

	wxTextCtrl* m_pJsonText;
	wxButton*   m_pOkBtn;
};

#endif
