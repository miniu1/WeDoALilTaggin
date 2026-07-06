#ifndef THEME_H
#define THEME_H

#include <functional>
#include <map>

#include <wx/colour.h>

/* ========================================================================= */
/* ================================= Theme ================================= */
/* ========================================================================= */
/* Singleton that owns light/dark UI palettes keyed by semantic ColorRole.
   Call Load() once at application startup (before the main frame is built).
   Views subscribe to theme-change notifications and call ApplyTheme() on
   themselves; custom-drawn widgets read Get() inside their paint handlers. */

enum class ThemeMode
{
	Light,
	Dark
};

enum class ColorRole
{
	WindowBg,
	PanelBg,
	Text,
	ControlBg,
	ControlText,
	Border,
	ChipFill,
	ChipBorder,
	IconFill,
	IconStroke,
	Hover,
	Pressed,
	Highlight,
	ButtonHoverText
};

using ThemeChangedListener = std::function<void()>;
using ThemeListenerId      = size_t;

class Theme
{
public:
	static Theme& instance();

	Theme(const Theme&)            = delete;
	Theme& operator=(const Theme&)   = delete;
	Theme(Theme&&)                 = delete;
	Theme& operator=(Theme&&)      = delete;

	wxColour   Get(ColorRole role) const;
	ThemeMode  Mode() const;
	bool       IsDark() const;
	void       SetMode(ThemeMode mode);

	void Load();
	void Save();

	/* Register for notification when the active theme changes. Views pull
	   colours from Get() inside their ApplyTheme() handler — no palette
	   payload is passed through the notification. */
	ThemeListenerId AddThemeChangedListener(ThemeChangedListener fn);
	void            RemoveThemeChangedListener(ThemeListenerId id);
	void            NotifyThemeChanged();

private:
	Theme();

	void InitPalettes();

	ThemeMode                        m_mode;
	std::map<ColorRole, wxColour>     m_lightPalette;
	std::map<ColorRole, wxColour>     m_darkPalette;
	std::map<ThemeListenerId, ThemeChangedListener> m_Listeners;
	ThemeListenerId                                   m_nNextListenerId;
};

#endif
