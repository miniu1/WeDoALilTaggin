#ifndef ENTITY_DETAILS_VIEW_H
#define ENTITY_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of EntityDetailsArgs) */
#include "Entity.h"      /* PEntity */
#include "Detail/DetailWidgets.h"

#include <functional>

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

	void SetOnNavigate(DetailWidgets::DetailNav fn) { m_fnNavigate = std::move(fn); }
	void SetOnAddTag(DetailWidgets::DetailAction fn) { m_fnOnAddTag = std::move(fn); }
	void SetOnAddAttribute(DetailWidgets::DetailAction fn) { m_fnOnAddAttr = std::move(fn); }
	void SetOnAddEntity(DetailWidgets::DetailAction fn) { m_fnOnAddEntity = std::move(fn); }

	void Rebuild();

	void UpdateLabels() override;

protected:
	void BuildWidgets() override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	void UpdateJson();
	void OnRawToggled(wxCommandEvent& rEvent);
	void OnOkClicked(wxCommandEvent& rEvent);

	PEntity                       m_pEntity;
	DetailWidgets::DetailNav      m_fnNavigate;
	DetailWidgets::DetailAction   m_fnOnAddTag;
	DetailWidgets::DetailAction   m_fnOnAddAttr;
	DetailWidgets::DetailAction   m_fnOnAddEntity;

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
