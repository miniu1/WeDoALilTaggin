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

/* Fired when the user activates an action chip (e.g. interrogate). */
using DetailAction = std::function<void()>;

/* Fired when an inline add-chip commits typed text (Enter / non-empty blur). */
using DetailTextSubmit = std::function<void(const wxString& sValue)>;

/* Optional: wire autocomplete onto the inline chip's text control. */
using DetailAutocompleteBind = std::function<void(wxTextCtrl* pInput)>;

/* Tag chip hover for spatial overlay (enter=true on enter, false on leave). */
using TagHover = std::function<void(PTag pTag, bool bEnter)>;

/* Fired when the user clicks a tag chip's remove ("x") affordance. */
using TagRemove = std::function<void(PTag pTag)>;

/* Returns the standard ViewManager drill-in callback used by detail views. */
DetailNav StandardDetailNavigation();

/* Clears and destroys all windows owned by a sizer. */
void ClearSizerChildren(wxSizer* pSizer);

/* ========================================================================= */
/* ============================== NavChip ================================== */
/* ========================================================================= */
/* Themed rounded pill; click navigates via DetailNav. When fnOnRemove is
   set, a small "x" is drawn at the right end of the pill; clicking it fires
   fnOnRemove (deferred, so the handler may rebuild / destroy this chip)
   instead of navigating. */
class NavChip : public BaseView
{
public:
	NavChip(wxWindow* pParent,
	        const wxString& sLabel,
	        ENTITY_TYPE_T   kind,
	        PGenEntity      pObj,
	        DetailNav       fnNavigate,
	        DetailAction    fnOnRemove = nullptr,
	        const wxString& sRemoveTooltip = wxString());

	void ApplyTheme() override;

private:
	void OnPaint(wxPaintEvent& rEvent);
	void OnLeftDown(wxMouseEvent& rEvent);
	void OnClick(wxMouseEvent& rEvent);
	void OnMotion(wxMouseEvent& rEvent);
	void OnLeave(wxMouseEvent& rEvent);

	bool   HasRemove() const { return static_cast<bool>(m_fnOnRemove); }
	wxRect GetRemoveRect() const;
	void   SetRemoveHovered(bool bHovered);

	wxString      m_sLabel;
	ENTITY_TYPE_T m_kind;
	PGenEntity    m_pObj;
	DetailNav     m_fnNavigate;
	DetailAction  m_fnOnRemove;
	wxString      m_sRemoveTooltip;
	bool          m_bLeftDown;
	bool          m_bRemoveDown;
	bool          m_bRemoveHovered;
};

/* ========================================================================= */
/* ============================== TagChip ================================== */
/* ========================================================================= */
class TagChip : public BaseView
{
public:
	TagChip(wxWindow* pParent,
	        PTag      pTag,
	        DetailNav fnNavigate,
	        TagHover  fnHover = TagHover(),
	        TagRemove fnRemove = TagRemove());

	void ApplyTheme() override;
	void SetSpatialHighlight(bool bHighlight);
	PTag GetTag() const { return m_pTag; }

private:
	void OnEnter(wxMouseEvent& rEvent);
	void OnLeave(wxMouseEvent& rEvent);

	NavChip* m_pInner;
	PTag     m_pTag;
	TagHover m_fnHover;
	bool     m_bSpatialHighlight;
};

/* ========================================================================= */
/* ============================ AddTagChip ================================= */
/* ========================================================================= */
/* Themed "+" pill. Click enters inline edit: a chip-styled text field that
   grows/shrinks with input. Enter (or non-empty blur) submits via
   DetailTextSubmit; Escape / empty blur restores the "+" state. */
class AddTagChip : public BaseView
{
public:
	AddTagChip(wxWindow* pParent,
	           DetailTextSubmit fnOnSubmit,
	           DetailAutocompleteBind fnBindAutocomplete = DetailAutocompleteBind(),
	           const wxString& sTooltip = wxString());

	void ApplyTheme() override;

private:
	void OnPaint(wxPaintEvent& rEvent);
	void OnLeftDown(wxMouseEvent& rEvent);
	void OnClick(wxMouseEvent& rEvent);
	void OnInputText(wxCommandEvent& rEvent);
	void OnInputEnter(wxCommandEvent& rEvent);
	void OnInputKeyDown(wxKeyEvent& rEvent);
	void OnInputKillFocus(wxFocusEvent& rEvent);

	void BeginEdit();
	void EndEdit(bool bSubmit);
	void UpdateEditSize();
	void ApplyIdleSize();
	wxSize MeasureChipSize(const wxString& sText) const;

	DetailTextSubmit       m_fnOnSubmit;
	DetailAutocompleteBind m_fnBindAutocomplete;
	wxString               m_sTooltip;
	wxTextCtrl*            m_pInput;
	bool                   m_bEditing;
	bool                   m_bLeftDown;
	bool                   m_bSuppressKillFocus;
};

/* Themed "AI" pill; click invokes DetailAction (image interrogation). */
class InterrogateChip : public BaseView
{
public:
	InterrogateChip(wxWindow* pParent,
	                DetailAction fnOnInterrogate,
	                const wxString& sTooltip = wxString());

	void ApplyTheme() override;

private:
	void OnPaint(wxPaintEvent& rEvent);
	void OnLeftDown(wxMouseEvent& rEvent);
	void OnClick(wxMouseEvent& rEvent);

	DetailAction m_fnOnInterrogate;
	bool         m_bLeftDown;
};

/* ========================================================================= */
/* ============================ AttributeRow =============================== */
/* ========================================================================= */
class AttributeRow : public BaseView
{
public:
	AttributeRow(wxWindow* pParent,
	             PAttr pAttr,
	             DetailNav fnNavigate,
	             DetailTextSubmit fnOnAddTag = DetailTextSubmit(),
	             DetailAutocompleteBind fnBindAutocomplete = DetailAutocompleteBind());

	void ApplyTheme() override;

private:
	void OnPaint(wxPaintEvent& rEvent);
};

/* ========================================================================= */
/* ============================ DetailSection ============================== */
/* ========================================================================= */
class DetailSection : public BaseView
{
public:
	DetailSection(wxWindow* pParent, const wxString& sTitle);

	void SetTitle(const wxString& sTitle);

	void ApplyTheme() override;

	wxSizer* GetContentSizer() const { return m_pContentSizer; }

private:
	wxStaticText* m_pTitleLabel;
	wxSizer*      m_pContentSizer;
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
                      const wxString& sEmptyLabel,
                      DetailTextSubmit fnOnAddTag = DetailTextSubmit(),
                      DetailAction   fnOnInterrogate = nullptr,
                      TagHover       fnOnTagHover = nullptr,
                      TagRemove      fnOnTagRemove = nullptr,
                      DetailAutocompleteBind fnBindAutocomplete = DetailAutocompleteBind());

void PopulateAttributeRows(wxWindow*      pParent,
                           wxSizer*       pSizer,
                           const std::vector<PAttr>& rAttrs,
                           DetailNav      fnNavigate,
                           const wxString& sEmptyLabel,
                           DetailTextSubmit fnOnAddAttr = DetailTextSubmit(),
                           DetailAutocompleteBind fnBindAutocomplete = DetailAutocompleteBind());

void PopulateEntitySection(wxWindow*      pParent,
                           wxSizer*       pSizer,
                           const std::vector<PEntity>& rEntities,
                           DetailNav      fnNavigate,
                           const wxString& sEmptyLabel,
                           DetailTextSubmit fnOnAddEntity = DetailTextSubmit(),
                           DetailAutocompleteBind fnBindAutocomplete = DetailAutocompleteBind());

void PopulateUsageChips(wxWindow*      pParent,
                        wxSizer*       pSizer,
                        const DependencyMapper::DependencyReport& rReport,
                        DetailNav      fnNavigate,
                        const wxString& sEmptyLabel);

wxString DependencyLabel(const DependencyMapper::Dependency& rDep);

} /* namespace DetailWidgets */

#endif
