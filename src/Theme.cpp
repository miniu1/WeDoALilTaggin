#include "Theme.h"

#include <wx/config.h>
#include <wx/fileconf.h>
#include <wx/settings.h>

#include "logging/Logging.h"

namespace {

const wxChar* const THEME_CONFIG_PATH  = wxT("settings.ini");
const wxChar* const THEME_CONFIG_GROUP = wxT("ui");
const wxChar* const THEME_CONFIG_KEY   = wxT("theme");

} /* anonymous namespace */

Theme& Theme::instance()
{
	static Theme s;
	return s;
}

Theme::Theme()
	: m_mode(ThemeMode::Light),
	  m_nNextListenerId(0)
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
	if (m_mode == mode)
	{
		return;
	}
	m_mode = mode;
	Save();
	NotifyThemeChanged();
}

ThemeListenerId Theme::AddThemeChangedListener(ThemeChangedListener fn)
{
	const ThemeListenerId id = m_nNextListenerId++;
	m_Listeners[id] = std::move(fn);
	return id;
}

void Theme::RemoveThemeChangedListener(ThemeListenerId id)
{
	m_Listeners.erase(id);
}

void Theme::NotifyThemeChanged()
{
	/* Copy listeners so a callback that registers/unregisters cannot
	   invalidate the iterator mid-flight. */
	const std::map<ThemeListenerId, ThemeChangedListener> listeners = m_Listeners;
	for (std::map<ThemeListenerId, ThemeChangedListener>::const_iterator it =
		     listeners.begin();
	     it != listeners.end();
	     ++it)
	{
		if (it->second)
		{
			it->second();
		}
	}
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

	LOGDBG("Loaded theme %d", m_mode);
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
