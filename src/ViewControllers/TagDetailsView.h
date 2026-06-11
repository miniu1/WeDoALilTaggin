#ifndef TAG_DETAILS_VIEW_H
#define TAG_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of TagDetailsArgs) */
#include "Tag.h"         /* PTag */

#include <functional>

/** Forward Declarations */
class wxButton;
class wxStaticText;
class TagDetailsViewController; /* owned controller; GetController() in .cpp */
class IModelProvider;

// TODO: i wonder if there's a better way to pass arugments to views during activation, this way requires the activator to 
//       include the view's header in the activator, which is not ideal
/* Activation payload for this view: the tag to display. Passed through
   ViewManager::RequestView and consumed in Activate(). */
struct TagDetailsArgs : public ViewArgs
{
	PTag pTag = NULL;
};

/* ========================================================================= */
/* ============================= TagDetailsView ============================= */
/* ========================================================================= */
/* Small read-only view onto a single Tag. Shows the tag's value and offers
   three actions:

        +--------------------------------------------------+
        |  Tag: 1girl                                      |
        |                                                  |
        |  [ Modify ]  [ Delete ]                          |
        |                                       [   OK   ] |
        +--------------------------------------------------+

   The view itself stays passive (consistent with SearchResultsView): the
   Modify and Delete buttons forward the user's intent through callbacks so
   the embedder/controller owns the actual data-layer mutation. The OK button
   dismisses the view via BaseView::Dismiss (the controller installs what that
   does - by default popping the view off the ViewManager stack). */
/* ========================================================================= */
class TagDetailsView : public TypedView<TagDetailsViewController>
{
public:
	using Base = TypedView<TagDetailsViewController>;

	using OnModifyRequestedCb = std::function<void(PTag)>;
	using OnDeleteRequestedCb = std::function<void(PTag)>;

	TagDetailsView(wxWindow* pParent, IModelProvider* pModels, PTag pTag = NULL);

	/* Shown via ViewManager. Reads the tag from a TagDetailsArgs payload (if
	   supplied) before making the view visible. */
	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	/* Point the view at a different tag and refresh the displayed value.
	   Safe to pass NULL (the value label is cleared). */
	void SetTag(PTag pTag);
	PTag GetTag() const { return m_pTag; }

	/* Fired when the user clicks Modify / Delete. The tag currently being
	   viewed is passed through so the handler does not need to query it. */
	void SetOnModifyRequested(OnModifyRequestedCb fn) { m_fnOnModify = std::move(fn); }
	void SetOnDeleteRequested(OnDeleteRequestedCb fn) { m_fnOnDelete = std::move(fn); }

private:
	void UpdateTagLabel();

	void OnModifyClicked(wxCommandEvent& rEvent);
	void OnDeleteClicked(wxCommandEvent& rEvent);
	void OnOkClicked(wxCommandEvent& rEvent);

	PTag          m_pTag; /* non-owning; the tag is owned by TagManager */

	wxStaticText* m_pTagLabel;
	wxButton*     m_pModifyBtn;
	wxButton*     m_pDeleteBtn;
	wxButton*     m_pOkBtn;

	OnModifyRequestedCb m_fnOnModify;
	OnDeleteRequestedCb m_fnOnDelete;
};

#endif
