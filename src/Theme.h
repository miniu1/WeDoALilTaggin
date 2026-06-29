#ifndef THEME_H
#define THEME_H

#include <map>

#include <wx/colour.h>
#include <wx/window.h>

/* ========================================================================= */
/* ================================= Theme ================================= */
/* ========================================================================= */
/* Singleton that owns light/dark UI palettes keyed by semantic ColorRole.
   Call Load() once at application startup (before the main frame is built),
   then Apply() on the frame to recolor the widget tree. Custom-drawn widgets
   read Get() inside their paint handlers. */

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
	void Apply(wxWindow* pRoot);

private:
	Theme();

	void InitPalettes();

	ThemeMode                        m_mode;
	std::map<ColorRole, wxColour>     m_lightPalette;
	std::map<ColorRole, wxColour>     m_darkPalette;
};

#endif
