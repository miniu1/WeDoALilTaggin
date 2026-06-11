#ifndef SETTINGS_VIEW_CONTROLLER_H
#define SETTINGS_VIEW_CONTROLLER_H

#include "ViewController.h"

class SettingsView;
class IModelProvider;

/* ========================================================================= */
/* ========================= SettingsViewController ======================== */
/* ========================================================================= */
/* Controller for SettingsView. Wires category navigation and persists the
   user's language choice through Localization (applied on next launch). */
/* ========================================================================= */
class SettingsViewController : public TypedController<SettingsView>
{
public:
	using Base = TypedController<SettingsView>;

	explicit SettingsViewController(SettingsView* pView, IModelProvider* pModels);

	void Init() override;

private:
	void OnCategoryChanged(int nCategoryIndex);
	void OnLanguageChanged(int nLanguageOrdinal);
};

#endif
