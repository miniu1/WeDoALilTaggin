#include "ThemeWidgets.h"

#include "BaseView.h"
#include "Theme.h"
#include "ThemedDialog.h"
#include "ViewManager.h"

#include <wx/button.h>
#include <wx/checklst.h>
#include <wx/choice.h>
#include <wx/listbox.h>
#include <wx/sizer.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>

#include <wx/stc/stc.h>
#include <wx/ownerdrw.h>

#include <vector>

namespace {

void OnThemedButtonEnter(wxMouseEvent& rEvent)
{
	wxButton* const pBtn = wxDynamicCast(rEvent.GetEventObject(), wxButton);
	if (NULL != pBtn && Theme::instance().IsDark())
	{
		pBtn->SetForegroundColour(
			Theme::instance().Get(ColorRole::ButtonHoverText));
	}
	rEvent.Skip();
}

void OnThemedButtonLeave(wxMouseEvent& rEvent)
{
	wxButton* const pBtn = wxDynamicCast(rEvent.GetEventObject(), wxButton);
	if (NULL != pBtn)
	{
		pBtn->SetForegroundColour(
			Theme::instance().Get(ColorRole::ControlText));
	}
	rEvent.Skip();
}

void ApplyButtonTheme(wxButton* pBtn, const Theme& theme)
{
	if (NULL == pBtn)
	{
		return;
	}

	pBtn->Unbind(wxEVT_ENTER_WINDOW, OnThemedButtonEnter);
	pBtn->Unbind(wxEVT_LEAVE_WINDOW, OnThemedButtonLeave);
	pBtn->Bind(wxEVT_ENTER_WINDOW, OnThemedButtonEnter);
	pBtn->Bind(wxEVT_LEAVE_WINDOW, OnThemedButtonLeave);

	pBtn->SetBackgroundColour(theme.Get(ColorRole::ControlBg));
	pBtn->SetForegroundColour(theme.Get(ColorRole::ControlText));
}

void SyncCheckListBoxItemColours(wxCheckListBox* pList)
{
	if (NULL == pList)
	{
		return;
	}

#if wxUSE_OWNER_DRAWN
	const wxColour cBg = pList->GetBackgroundColour();
	const wxColour cFg = pList->GetForegroundColour();
	const unsigned int nCount = pList->GetCount();
	for (unsigned int i = 0; i < nCount; ++i)
	{
		wxOwnerDrawn* const pItem = pList->GetItem(i);
		if (NULL != pItem)
		{
			pItem->SetBackgroundColour(cBg);
			pItem->SetTextColour(cFg);
		}
	}
#endif
}

void RebuildCheckListBoxItems(wxCheckListBox* pList)
{
	if (NULL == pList)
	{
		return;
	}

	const unsigned int nCount = pList->GetCount();
	if (0 == nCount)
	{
		return;
	}

	struct SavedItem
	{
		wxString sLabel;
		bool     bChecked;
	};

	std::vector<SavedItem> saved;
	saved.reserve(nCount);
	for (unsigned int i = 0; i < nCount; ++i)
	{
		SavedItem item;
		item.sLabel = pList->GetString(i);
		item.bChecked = pList->IsChecked(i);
		saved.push_back(item);
	}

	pList->Clear();
	for (size_t i = 0; i < saved.size(); ++i)
	{
		pList->Append(saved[i].sLabel);
		pList->Check(static_cast<unsigned int>(i), saved[i].bChecked);
	}
	SyncCheckListBoxItemColours(pList);
}

bool IsControlWidget(wxWindow* pWin)
{
	return dynamic_cast<wxTextCtrl*>(pWin) != NULL
		|| dynamic_cast<wxListBox*>(pWin) != NULL
		|| dynamic_cast<wxChoice*>(pWin) != NULL;
}

ColorRole GetDescendantContainerBgRole(const wxWindow* pParent)
{
	/* Walk up from pParent; the nearest BaseView or ThemedDialog ancestor sets
	   container chrome. Managed views / dialogs use WindowBg; nested sub-panels
	   (AppView::None) use PanelBg. */
	for (const wxWindow* pWin = pParent; NULL != pWin; pWin = pWin->GetParent())
	{
		const BaseView* const pView = dynamic_cast<const BaseView*>(pWin);
		if (NULL != pView)
		{
			if (AppView::None != pView->GetAppViewId())
			{
				return ColorRole::WindowBg;
			}
			return ColorRole::PanelBg;
		}
		if (NULL != dynamic_cast<const ThemedDialog*>(pWin))
		{
			return ColorRole::WindowBg;
		}
	}
	return ColorRole::PanelBg;
}

void ApplyCheckListBoxesInTreeRecursive(wxWindow* pRoot, const Theme& theme)
{
	if (NULL == pRoot)
	{
		return;
	}

	if (wxCheckListBox* const pCheckList = dynamic_cast<wxCheckListBox*>(pRoot))
	{
		ThemeWidgets::ApplyCheckListBox(pCheckList, theme);
	}

	const wxWindowList& children = pRoot->GetChildren();
	for (wxWindowList::const_iterator it = children.begin();
		it != children.end();
		++it)
	{
		ApplyCheckListBoxesInTreeRecursive(*it, theme);
	}
}

} /* anonymous namespace */

namespace ThemeWidgets {

bool UsesCustomPaint(const wxWindow* pWin)
{
	if (NULL == pWin)
	{
		return false;
	}
	return wxBG_STYLE_PAINT == pWin->GetBackgroundStyle();
}

void ApplyToWidget(wxWindow* pWin, const Theme& theme, ColorRole kContainerBg)
{
	if (NULL == pWin)
	{
		return;
	}

	if (UsesCustomPaint(pWin))
	{
		return;
	}

	const wxColour cContainerBg = theme.Get(kContainerBg);
	const wxColour cText        = theme.Get(ColorRole::Text);
	const wxColour cControlBg   = theme.Get(ColorRole::ControlBg);
	const wxColour cControlTxt  = theme.Get(ColorRole::ControlText);

	if (IsControlWidget(pWin))
	{
		pWin->SetBackgroundColour(cControlBg);
		pWin->SetForegroundColour(cControlTxt);
	}
	else if (wxStyledTextCtrl* const pStc = dynamic_cast<wxStyledTextCtrl*>(pWin))
	{
		pStc->StyleSetBackground(wxSTC_STYLE_DEFAULT, cControlBg);
		pStc->StyleSetForeground(wxSTC_STYLE_DEFAULT, cControlTxt);
		pStc->SetBackgroundColour(cControlBg);
		pStc->SetForegroundColour(cControlTxt);
		pStc->StyleClearAll();
	}
	else if (wxButton* const pBtn = dynamic_cast<wxButton*>(pWin))
	{
		ApplyButtonTheme(pBtn, theme);
	}
	else if (wxStaticBox* const pBox = dynamic_cast<wxStaticBox*>(pWin))
	{
		/* Own colours so MSW does not fall back to the system accent for
		   string-labeled boxes; window-labeled boxes theme via the label
		   child (see CreateLabeledStaticBox). */
		pBox->SetOwnBackgroundColour(cContainerBg);
		pBox->SetOwnForegroundColour(cText);
	}
	else
	{
		pWin->SetBackgroundColour(cContainerBg);
		pWin->SetForegroundColour(cText);
	}

	if (wxStaticText* const pStatic = dynamic_cast<wxStaticText*>(pWin))
	{
		/* Own foreground so MSW static-box window labels do not keep the
		   system accent after keyboard cues / theme redraws. */
		pStatic->SetOwnForegroundColour(cText);
	}
}

void ApplyToDescendants(wxWindow* pParent, const Theme& theme)
{
	if (NULL == pParent)
	{
		return;
	}

	const ColorRole kContainerBg = GetDescendantContainerBgRole(pParent);

	const wxWindowList& children = pParent->GetChildren();
	for (wxWindowList::const_iterator it = children.begin();
		it != children.end();
		++it)
	{
		wxWindow* const pChild = *it;
		if (NULL == pChild)
		{
			continue;
		}

		BaseView* const pChildView = dynamic_cast<BaseView*>(pChild);
		if (NULL != pChildView)
		{
			pChildView->ApplyTheme();
		}
		else if (ThemeWidgets::UsesCustomPaint(pChild))
		{
			ApplyToDescendants(pChild, theme);
			pChild->Refresh(false);
		}
		else
		{
			ApplyToWidget(pChild, theme, kContainerBg);
			ApplyToDescendants(pChild, theme);
			pChild->Refresh(false);
		}
	}
}

void ApplyCheckListBox(wxCheckListBox* pList, const Theme& theme)
{
	if (NULL == pList)
	{
		return;
	}

	pList->SetBackgroundColour(theme.Get(ColorRole::ControlBg));
	pList->SetForegroundColour(theme.Get(ColorRole::ControlText));
	RebuildCheckListBoxItems(pList);
}

void ApplyCheckListBoxesInTree(wxWindow* pRoot, const Theme& theme)
{
	ApplyCheckListBoxesInTreeRecursive(pRoot, theme);
}

wxStaticBox* CreateLabeledStaticBox(wxWindow* pParent, const wxString& sLabel)
{
	wxStaticBox* pBox = NULL;
	if (NULL == pParent)
	{
		return pBox;
	}

#ifdef wxHAS_WINDOW_LABEL_IN_STATIC_BOX
	wxStaticText* const pLabel = new wxStaticText(pParent, wxID_ANY, sLabel);
	pBox = new wxStaticBox(pParent, wxID_ANY, pLabel);
#else
	pBox = new wxStaticBox(pParent, wxID_ANY, sLabel);
#endif
	return pBox;
}

wxStaticBoxSizer* CreateLabeledStaticBoxSizer(
	wxWindow*       pParent,
	int             nOrient,
	const wxString& sLabel)
{
	wxStaticBoxSizer* pSizer = NULL;
	wxStaticBox* const pBox = CreateLabeledStaticBox(pParent, sLabel);
	if (NULL != pBox)
	{
		pSizer = new wxStaticBoxSizer(pBox, nOrient);
	}
	return pSizer;
}

} /* ThemeWidgets */
