#ifndef ENTITY_DETAILS_VIEW_CONTROLLER_H
#define ENTITY_DETAILS_VIEW_CONTROLLER_H

#include "ViewController.h"
#include "UniqueGenericEntity.h"

#include <wx/string.h>

class EntityDetailsView;
class IModelProvider;
class wxTextCtrl;

/* ========================================================================= */
/* ======================= EntityDetailsViewController ====================== */
/* ========================================================================= */
/* Controller for EntityDetailsView. Dismissal goes through
   ViewController::HandleDismiss. Detail chips/actions call Handle* methods. */
/* ========================================================================= */
class EntityDetailsViewController : public TypedController<EntityDetailsView>
{
public:
	using Base = TypedController<EntityDetailsView>;

	explicit EntityDetailsViewController(EntityDetailsView* pView, IModelProvider* pModels);

	void Init() override;

	void HandleNavigate(ENTITY_TYPE_T kind, PGenEntity pObj);
	void HandleQuickAddTag(const wxString& sTagValue);
	void HandleQuickAddAttribute(const wxString& sAttrInput);
	void HandleQuickAddEntity(const wxString& sEntityName);
	void BindTagAutocomplete(wxTextCtrl* pInput);
};

#endif
