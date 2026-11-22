#ifndef ENTITY_DETAILS_VIEW_H
#define ENTITY_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of EntityDetailsArgs) */
#include "Entity.h"      /* PEntity */
#include "Detail/DetailWidgets.h"

/** Forward Declarations */
class wxButton;
class wxCheckBox;
class wxScrolledWindow;
class wxStaticText;
class wxTextCtrl;
class EntityDetailsViewController;
class IModelProvider;

struct EntityDetailsArgs : public ViewArgs
{
	PEntity pEntity = NULL;
};

/* ========================================================================= */
/* =========================== EntityDetailsView ============================ */
/* ========================================================================= */
class EntityDetailsView : public TypedView<EntityDetailsViewController>
{
public:
	using Base = TypedView<EntityDetailsViewController>;

	EntityDetailsView(wxWindow* pParent, PEntity pEntity = NULL);

	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	void SetEntity(PEntity pEntity);
	PEntity GetEntity() const { return m_pEntity; }

	void Rebuild();

	void UpdateLabels() override;

protected:
	void BuildWidgets() override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	DetailWidgets::DetailNav MakeNavigateCb();
	DetailWidgets::DetailTextSubmit MakeAddTagCb();
	DetailWidgets::DetailTextSubmit MakeAddAttributeCb();
	DetailWidgets::DetailTextSubmit MakeAddEntityCb();
	DetailWidgets::DetailAutocompleteBind MakeTagAutocompleteBindCb();

	void UpdateJson();
	void OnRawToggled(wxCommandEvent& rEvent);
	void OnOkClicked(wxCommandEvent& rEvent);

	PEntity                       m_pEntity;

	wxScrolledWindow*             m_pScroll;
	wxStaticText*                 m_pTitleLabel;
	wxStaticText*                 m_pIdLabel;
	DetailWidgets::DetailSection* m_pTagsSection;
	DetailWidgets::DetailSection* m_pAttrsSection;
	DetailWidgets::DetailSection* m_pSubsSection;
	wxTextCtrl*       m_pJsonText;
	wxCheckBox*       m_pRawCheck;
	wxButton*         m_pOkBtn;
};

#endif
