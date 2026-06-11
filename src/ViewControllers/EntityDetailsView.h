#ifndef ENTITY_DETAILS_VIEW_H
#define ENTITY_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of EntityDetailsArgs) */
#include "Entity.h"      /* PEntity */

#include <functional>

/** Forward Declarations */
class wxButton;
class wxTextCtrl;
class EntityDetailsViewController; /* owned controller; GetController() in .cpp */
class IModelProvider;

/* Activation payload for this view: the entity to display. Passed through
   ViewManager::RequestView and consumed in Activate(). */
struct EntityDetailsArgs : public ViewArgs
{
	PEntity pEntity = NULL;
};

/* ========================================================================= */
/* =========================== EntityDetailsView ============================ */
/* ========================================================================= */
/* Read-only detail view onto a single Entity. Renders the entity (its tags,
   attributes and sub-entities) as pretty-printed JSON (see EntityJson) inside
   a read-only multiline text control, with an OK button that dismisses the
   view (pops the view stack via the controller). */
/* ========================================================================= */
class EntityDetailsView : public TypedView<EntityDetailsViewController>
{
public:
	using Base = TypedView<EntityDetailsViewController>;

	EntityDetailsView(wxWindow* pParent, IModelProvider* pModels, PEntity pEntity = NULL);

	/* Shown via ViewManager. Reads the entity from an EntityDetailsArgs payload
	   (if supplied) before making the view visible. */
	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	/* Point the view at a different entity and refresh the JSON. Safe to pass
	   NULL (the display is cleared to "null"). */
	void SetEntity(PEntity pEntity);
	PEntity GetEntity() const { return m_pEntity; }

private:
	void UpdateJson();
	void OnOkClicked(wxCommandEvent& rEvent);

	PEntity     m_pEntity; /* non-owning; owned by the data layer */

	wxTextCtrl* m_pJsonText;
	wxButton*   m_pOkBtn;
};

#endif
