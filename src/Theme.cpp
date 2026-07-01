#include "Theme.h"

#include <wx/button.h>
#include <wx/checklst.h>
#include <wx/config.h>
#include <wx/listbox.h>
#include <wx/settings.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/fileconf.h>

#include <wx/stc/stc.h>
#include <wx/ownerdrw.h>

#include <vector>

namespace {

const wxChar* const THEME_CONFIG_PATH  = wxT("settings.ini");
const wxChar* const THEME_CONFIG_GROUP = wxT("ui");
const wxChar* const THEME_CONFIG_KEY   = wxT("theme");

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

void ApplyToWindow(wxWindow* pWin, const Theme& theme)
{
	if (NULL == pWin)
	{
		return;
	}

	const wxColour cPanelBg    = theme.Get(ColorRole::PanelBg);
	const wxColour cText       = theme.Get(ColorRole::Text);
	const wxColour cControlBg  = theme.Get(ColorRole::ControlBg);
	const wxColour cControlTxt = theme.Get(ColorRole::ControlText);

	if (wxCheckListBox* const pCheckList = dynamic_cast<wxCheckListBox*>(pWin))
	{
		pCheckList->SetBackgroundColour(cControlBg);
		pCheckList->SetForegroundColour(cControlTxt);
		RebuildCheckListBoxItems(pCheckList);
	}
	else if (dynamic_cast<wxTextCtrl*>(pWin) != NULL ||
		dynamic_cast<wxListBox*>(pWin) != NULL)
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
	else
	{
		pWin->SetBackgroundColour(cPanelBg);
		pWin->SetForegroundColour(cText);
	}

	if (wxStaticText* const pStatic = dynamic_cast<wxStaticText*>(pWin))
	{
		pStatic->SetForegroundColour(cText);
	}

	const wxWindowList& children = pWin->GetChildren();
	for (wxWindowList::const_iterator it = children.begin();
		it != children.end();
		++it)
	{
		ApplyToWindow(*it, theme);
	}

	pWin->Refresh(false);
}

} /* anonymous namespace */

Theme& Theme::instance()
{
	static Theme s;
	return s;
}

Theme::Theme()
	: m_mode(ThemeMode::Light)
{
	InitPalettes();
}

void Theme::InitPalettes()
{
	const wxColour cWindow     = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW);
	const wxColour cWindowText = wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOWTEXT);
	const wxColour cPanel      = wxSystemSettings::GetColour(wxSYS_COLOUR_3DFACE);
	const wxColour cControl    = wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOX);
	const wxColour cControlTxt = wxSystemSettings::GetColour(wxSYS_COLOUR_LISTBOXTEXT);
	const wxColour cHighlight  = wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT);

	m_lightPalette[ColorRole::WindowBg]     = cWindow;
	m_lightPalette[ColorRole::PanelBg]      = cPanel;
	m_lightPalette[ColorRole::Text]         = cWindowText;
	m_lightPalette[ColorRole::ControlBg]     = cControl;
	m_lightPalette[ColorRole::ControlText]   = cControlTxt;
	m_lightPalette[ColorRole::Border]        = wxColour(180, 180, 180);
	m_lightPalette[ColorRole::ChipFill]      = wxColour(220, 235, 252);
	m_lightPalette[ColorRole::ChipBorder]     = wxColour(120, 170, 220);
	m_lightPalette[ColorRole::IconFill]       = wxColour(90, 110, 160);
	m_lightPalette[ColorRole::IconStroke]     = wxColour(60, 60, 60);
	m_lightPalette[ColorRole::Hover]          = wxColour(220, 220, 235);
	m_lightPalette[ColorRole::Pressed]         = wxColour(180, 180, 200);
	m_lightPalette[ColorRole::Highlight]      = cHighlight;
	m_lightPalette[ColorRole::ButtonHoverText] = cControlTxt;

	m_darkPalette[ColorRole::WindowBg]     = wxColour(30, 30, 30);
	m_darkPalette[ColorRole::PanelBg]      = wxColour(40, 40, 40);
	m_darkPalette[ColorRole::Text]         = wxColour(230, 230, 230);
	m_darkPalette[ColorRole::ControlBg]     = wxColour(55, 55, 55);
	m_darkPalette[ColorRole::ControlText]   = wxColour(230, 230, 230);
	m_darkPalette[ColorRole::Border]        = wxColour(80, 80, 80);
	m_darkPalette[ColorRole::ChipFill]      = wxColour(50, 65, 90);
	m_darkPalette[ColorRole::ChipBorder]     = wxColour(90, 130, 180);
	m_darkPalette[ColorRole::IconFill]       = wxColour(120, 150, 210);
	m_darkPalette[ColorRole::IconStroke]     = wxColour(200, 200, 200);
	m_darkPalette[ColorRole::Hover]          = wxColour(70, 70, 85);
	m_darkPalette[ColorRole::Pressed]         = wxColour(55, 55, 70);
	m_darkPalette[ColorRole::Highlight]      = wxColour(70, 130, 210);
	m_darkPalette[ColorRole::ButtonHoverText] = wxColour(25, 25, 25);
}

wxColour Theme::Get(ColorRole role) const
{
	const std::map<ColorRole, wxColour>& palette =
		(ThemeMode::Dark == m_mode) ? m_darkPalette : m_lightPalette;

	const std::map<ColorRole, wxColour>::const_iterator it = palette.find(role);
	if (it != palette.end())
	{
		return it->second;
	}
	return wxColour(0, 0, 0);
}

ThemeMode Theme::Mode() const
{
	return m_mode;
}

bool Theme::IsDark() const
{
	return ThemeMode::Dark == m_mode;
}

void Theme::SetMode(ThemeMode mode)
{
	m_mode = mode;
}

void Theme::Load()
{
	wxFileConfig config(wxEmptyString, wxEmptyString,
		THEME_CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);

	config.SetPath(THEME_CONFIG_GROUP);
	wxString sTheme;
	if (config.Read(THEME_CONFIG_KEY, &sTheme, wxT("light")))
	{
		if (sTheme.CmpNoCase(wxT("dark")) == 0)
		{
			m_mode = ThemeMode::Dark;
		}
		else
		{
			m_mode = ThemeMode::Light;
		}
	}
}

void Theme::Save()
{
	wxFileConfig config(wxEmptyString, wxEmptyString,
		THEME_CONFIG_PATH, wxEmptyString, wxCONFIG_USE_LOCAL_FILE);

	config.SetPath(THEME_CONFIG_GROUP);
	config.Write(THEME_CONFIG_KEY,
		(ThemeMode::Dark == m_mode) ? wxT("dark") : wxT("light"));
	config.Flush();
}

void Theme::Apply(wxWindow* pRoot)
{
	if (NULL == pRoot)
	{
		return;
	}

	pRoot->SetBackgroundColour(Get(ColorRole::WindowBg));
	pRoot->SetForegroundColour(Get(ColorRole::Text));

	const wxWindowList& children = pRoot->GetChildren();
	for (wxWindowList::const_iterator it = children.begin();
		it != children.end();
		++it)
	{
		ApplyToWindow(*it, *this);
	}

	pRoot->Refresh(false);
}
