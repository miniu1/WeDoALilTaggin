#ifndef ATTRIBUTE_DETAILS_VIEW_H
#define ATTRIBUTE_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of AttributeDetailsArgs) */
#include "Attribute.h"   /* PAttr */
#include "Detail/DetailWidgets.h"

#include <functional>

/** Forward Declarations */
class wxButton;
class wxCheckBox;
class wxScrolledWindow;
class wxStaticText;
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
/* Read-only detail view onto a single Attribute. Shows the attribute name
   and its values as themed chips, with optional raw JSON behind a toggle. */
/* ========================================================================= */
class AttributeDetailsView : public TypedView<AttributeDetailsViewController>
{
public:
	using Base = TypedView<AttributeDetailsViewController>;

	AttributeDetailsView(wxWindow* pParent, PAttr pAttr = NULL);

	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	void SetAttribute(PAttr pAttr);
	PAttr GetAttribute() const { return m_pAttr; }

	void SetOnNavigate(DetailWidgets::DetailNav fn) { m_fnNavigate = std::move(fn); }
	void SetOnAddTag(DetailWidgets::DetailAction fn) { m_fnOnAddTag = std::move(fn); }

	void Rebuild();

	void UpdateLabels() override;

protected:
	void BuildWidgets() override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	void UpdateJson();
	void OnRawToggled(wxCommandEvent& rEvent);
	void OnOkClicked(wxCommandEvent& rEvent);

	PAttr                       m_pAttr;
	DetailWidgets::DetailNav    m_fnNavigate;
	DetailWidgets::DetailAction m_fnOnAddTag;

	wxStaticText*               m_pNameLabel;
	DetailWidgets::AttributeRow* m_pAttrRow;
	wxPanel*        m_pVisualPanel;
	wxTextCtrl*     m_pJsonText;
	wxCheckBox*     m_pRawCheck;
	wxButton*       m_pOkBtn;
};

#endif
