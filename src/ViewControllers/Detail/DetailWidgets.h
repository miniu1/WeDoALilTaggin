#ifndef DETAIL_WIDGETS_H
#define DETAIL_WIDGETS_H

#include <functional>
#include <vector>

#include <wx/wx.h>
#include <wx/treectrl.h>
#include <wx/wrapsizer.h>

#include "Attribute.h"
#include "BaseView.h"
#include "DependencyMapper.h"
#include "Entity.h"
#include "File.h"
#include "Tag.h"
#include "Top.h"
#include "UniqueGenericEntity.h"

/* All detail-view widgets and helpers live in this namespace so call sites
   read e.g. DetailWidgets::PopulateAttributeRows(...) and it is clear where
   they are defined. */
namespace DetailWidgets {

/* Fired when the user activates a navigable item (chip click, tree dbl-click). */
using DetailNav = std::function<void(ENTITY_TYPE_T kind, PGenEntity pObj)>;

/* Returns the standard ViewManager drill-in callback used by detail views. */
DetailNav StandardDetailNavigation();

/* Clears and destroys all windows owned by a sizer. */
void ClearSizerChildren(wxSizer* pSizer);

/* ========================================================================= */
/* ============================== NavChip ================================== */
/* ========================================================================= */
/* Themed rounded pill; click navigates via DetailNav. */
class NavChip : public BaseView
{
public:
	NavChip(wxWindow* pParent,
	        const wxString& sLabel,
	        ENTITY_TYPE_T   kind,
	        PGenEntity      pObj,
	        DetailNav       fnNavigate);

private:
	void OnPaint(wxPaintEvent& rEvent);
	void OnLeftDown(wxMouseEvent& rEvent);
	void OnClick(wxMouseEvent& rEvent);

	wxString      m_sLabel;
	ENTITY_TYPE_T m_kind;
	PGenEntity    m_pObj;
	DetailNav     m_fnNavigate;
	wxStaticText* m_pLabel;
	bool          m_bLeftDown;
};

/* ========================================================================= */
/* ============================== TagChip ================================== */
/* ========================================================================= */
class TagChip : public BaseView
{
public:
	TagChip(wxWindow* pParent, PTag pTag, DetailNav fnNavigate);

private:
	NavChip* m_pInner;
};

/* ========================================================================= */
/* ============================ AttributeRow =============================== */
/* ========================================================================= */
class AttributeRow : public BaseView
{
public:
	AttributeRow(wxWindow* pParent, PAttr pAttr, DetailNav fnNavigate);
};

/* ========================================================================= */
/* ============================ DetailSection ============================== */
/* ========================================================================= */
class DetailSection : public BaseView
{
public:
	DetailSection(wxWindow* pParent, const wxString& sTitle);

	wxSizer* GetContentSizer() const { return m_pContentSizer; }

private:
	wxSizer* m_pContentSizer;
};

/* ========================================================================= */
/* ============================= PropertyRow ============================= */
/* ========================================================================= */
wxBoxSizer* CreatePropertyRow(wxWindow* pParent,
                              const wxString& sLabel,
                              const wxString& sValue);

/* ========================================================================= */
/* ============================== EntityTree =============================== */
/* ========================================================================= */
class EntityTree : public wxTreeCtrl
{
public:
	EntityTree(wxWindow* pParent, DetailNav fnNavigate);

	void Load(PEntity pEntity);
	void LoadMany(const std::vector<PEntity>& rEntities);
	void ClearTree();

private:
	class ItemData;

	void AppendEntityNode(const wxTreeItemId& parentId, PEntity pEntity);
	void OnItemActivated(wxTreeEvent& rEvent);

	DetailNav m_fnNavigate;
};

/* ========================================================================= */
/* ========================= Detail widget helpers ========================= */
/* ========================================================================= */
void PopulateTagChips(wxWindow*      pParent,
                      wxSizer*       pSizer,
                      const std::vector<PTag>& rTags,
                      DetailNav      fnNavigate,
                      const wxString& sEmptyLabel);

void PopulateAttributeRows(wxWindow*      pParent,
                           wxSizer*       pSizer,
                           const std::vector<PAttr>& rAttrs,
                           DetailNav      fnNavigate,
                           const wxString& sEmptyLabel);

void PopulateUsageChips(wxWindow*      pParent,
                        wxSizer*       pSizer,
                        const DependencyMapper::DependencyReport& rReport,
                        DetailNav      fnNavigate,
                        const wxString& sEmptyLabel);

wxString DependencyLabel(const DependencyMapper::Dependency& rDep);

} /* namespace DetailWidgets */

#endif
