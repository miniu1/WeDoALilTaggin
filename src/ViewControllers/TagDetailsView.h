#ifndef TAG_DETAILS_VIEW_H
#define TAG_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of TagDetailsArgs) */
#include "Tag.h"         /* PTag */
#include "Detail/DetailWidgets.h"

#include <functional>

/** Forward Declarations */
class wxButton;
class wxCheckBox;
class wxStaticText;
class wxTextCtrl;
class TagDetailsViewController;
class IModelProvider;

struct TagDetailsArgs : public ViewArgs
{
	PTag pTag = NULL;
};

/* ========================================================================= */
/* ============================= TagDetailsView ============================= */
/* ========================================================================= */
class TagDetailsView : public TypedView<TagDetailsViewController>
{
public:
	using Base = TypedView<TagDetailsViewController>;

	using OnModifyRequestedCb = std::function<void(PTag)>;
	using OnDeleteRequestedCb = std::function<void(PTag)>;

	TagDetailsView(wxWindow* pParent, PTag pTag = NULL);

	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	void SetTag(PTag pTag);
	PTag GetTag() const { return m_pTag; }

	void SetOnNavigate(DetailWidgets::DetailNav fn) { m_fnNavigate = std::move(fn); }
	void RefreshUsage();

	void UpdateLabels() override;

	void SetOnModifyRequested(OnModifyRequestedCb fn) { m_fnOnModify = std::move(fn); }
	void SetOnDeleteRequested(OnDeleteRequestedCb fn) { m_fnOnDelete = std::move(fn); }

protected:
	void BuildWidgets() override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	void UpdateTagLabel();
	void UpdateJson();
	void OnRawToggled(wxCommandEvent& rEvent);
	void OnModifyClicked(wxCommandEvent& rEvent);
	void OnDeleteClicked(wxCommandEvent& rEvent);
	void OnOkClicked(wxCommandEvent& rEvent);

	PTag                          m_pTag;
	DetailWidgets::DetailNav      m_fnNavigate;

	wxStaticText*                 m_pTagLabel;
	DetailWidgets::DetailSection* m_pUsageSection;
	wxTextCtrl*     m_pJsonText;
	wxCheckBox*     m_pRawCheck;
	wxButton*       m_pModifyBtn;
	wxButton*       m_pDeleteBtn;
	wxButton*       m_pOkBtn;

	OnModifyRequestedCb m_fnOnModify;
	OnDeleteRequestedCb m_fnOnDelete;
};

#endif
