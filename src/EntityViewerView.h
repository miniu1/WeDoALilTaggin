#ifndef ENTITY_VIEWER_VIEW_H
#define ENTITY_VIEWER_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of EntityViewerArgs) */
#include "Entity.h"      /* PEntity */

#include <functional>

/** Forward Declarations */
class wxButton;
class wxTextCtrl;
class EntityViewerViewController; /* owned controller; GetController() in .cpp */

/* Activation payload for this view: the entity to display. Passed through
   ViewManager::RequestView and consumed in Activate(). */
struct EntityViewerArgs : public ViewArgs
{
	PEntity pEntity = NULL;
};

/* ========================================================================= */
/* =========================== EntityViewerView ============================ */
/* ========================================================================= */
/* Read-only detail view onto a single Entity. Renders the entity (its tags,
   attributes and sub-entities) as pretty-printed JSON (see EntityJson) inside
   a read-only multiline text control, with an OK button that dismisses the
   view (pops the view stack via the controller). */
/* ========================================================================= */
class EntityViewerView : public TypedView<EntityViewerViewController>
{
public:
	using Base = TypedView<EntityViewerViewController>;

	using OnDismissCb = std::function<void()>;

	EntityViewerView(wxWindow* pParent, PEntity pEntity = NULL);

	AppView GetAppViewId() const { return AppView::EntityViewer; }

	/* Shown via ViewManager. Reads the entity from an EntityViewerArgs payload
	   (if supplied) before making the view visible. */
	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	/* Point the view at a different entity and refresh the JSON. Safe to pass
	   NULL (the display is cleared to "null"). */
	void SetEntity(PEntity pEntity);
	PEntity GetEntity() const { return m_pEntity; }

	/* Fired when the user clicks OK. When left unset, OK simply hides the
	   view via BaseView::Deactivate. */
	void SetOnDismiss(OnDismissCb fn) { m_fnOnDismiss = std::move(fn); }

private:
	void UpdateJson();
	void OnOkClicked(wxCommandEvent& rEvent);

	PEntity     m_pEntity; /* non-owning; owned by the data layer */

	wxTextCtrl* m_pJsonText;
	wxButton*   m_pOkBtn;

	OnDismissCb m_fnOnDismiss;
};

#endif
