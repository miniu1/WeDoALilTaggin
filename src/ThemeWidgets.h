#ifndef THEME_WIDGETS_H
#define THEME_WIDGETS_H

#include <wx/string.h>
#include <wx/window.h>

#include "Theme.h"

/* ========================================================================= */
/* ============================= ThemeWidgets ============================== */
/* ========================================================================= */
/* View-owned helpers for applying the active palette to generic wx widgets.
   Used by BaseView::ApplyTheme() and ThemedDialog::ApplyTheme(). */

class wxCheckListBox;
class wxStaticBox;
class wxStaticBoxSizer;

namespace ThemeWidgets
{

/* True when the widget paints its own background (reads Theme in OnPaint). */
bool UsesCustomPaint(const wxWindow* pWin);

void ApplyToWidget(wxWindow* pWin, const Theme& theme,
                   ColorRole kContainerBg = ColorRole::PanelBg);
void ApplyToDescendants(wxWindow* pParent, const Theme& theme);
void ApplyCheckListBox(wxCheckListBox* pList, const Theme& theme);
void ApplyCheckListBoxesInTree(wxWindow* pRoot, const Theme& theme);

/* MSW paints string-labeled wxStaticBox titles with the system accent colour
   and ignores SetForegroundColour. Use a wxStaticText window label instead so
   ApplyToDescendants can theme the title like other static text. */
wxStaticBox* CreateLabeledStaticBox(wxWindow* pParent, const wxString& sLabel);
wxStaticBoxSizer* CreateLabeledStaticBoxSizer(
	wxWindow*      pParent,
	int            nOrient,
	const wxString& sLabel);

} /* ThemeWidgets */

#endif
