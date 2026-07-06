#ifndef THEME_WIDGETS_H
#define THEME_WIDGETS_H

#include <wx/window.h>

#include "Theme.h"

/* ========================================================================= */
/* ============================= ThemeWidgets ============================== */
/* ========================================================================= */
/* View-owned helpers for applying the active palette to generic wx widgets.
   Used by BaseView::ApplyTheme() and ThemedDialog::ApplyTheme(). */

class wxCheckListBox;

namespace ThemeWidgets
{

/* True when the widget paints its own background (reads Theme in OnPaint). */
bool UsesCustomPaint(const wxWindow* pWin);

void ApplyToWidget(wxWindow* pWin, const Theme& theme,
                   ColorRole kContainerBg = ColorRole::PanelBg);
void ApplyToDescendants(wxWindow* pParent, const Theme& theme);
void ApplyCheckListBox(wxCheckListBox* pList, const Theme& theme);
void ApplyCheckListBoxesInTree(wxWindow* pRoot, const Theme& theme);

} /* ThemeWidgets */

#endif
