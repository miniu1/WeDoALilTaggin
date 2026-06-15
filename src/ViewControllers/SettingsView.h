#ifndef SETTINGS_VIEW_H
#define SETTINGS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h"

#include <functional>

class wxChoice;
class wxListBox;
class wxSimplebook;
class wxStaticText;
class SettingsViewController;
class IModelProvider;

/* ========================================================================= */
/* ============================== SettingsView ============================= */
/* ========================================================================= */
/* Top-level settings browser. Layout:

        +------------------+--------------------------------+
        | Language         |  Language:  [ English v ]      |
        |                  |  (restart note)                |
        +------------------+--------------------------------+

   Left sidebar lists categories; right pane is a wxSimplebook with one page
   per category. The view owns no application logic - gestures are surfaced to
   SettingsViewController through callbacks. */
/* ========================================================================= */
class SettingsView : public TypedView<SettingsViewController>
{
public:
	using Base = TypedView<SettingsViewController>;

	enum CategoryIndex
	{
		CATEGORY_INDEX_LANGUAGE = 0
	};

	using IndexCb = std::function<void(int /*choiceOrdinal*/)>;

	explicit SettingsView(wxWindow* pParent);

	void SetOnCategoryChanged(IndexCb fn)    { m_fnOnCategoryChanged = std::move(fn); }
	void SetOnLanguageChanged(IndexCb fn)    { m_fnOnLanguageChanged = std::move(fn); }

	/* Sync the language dropdown to the current persisted language. */
	void SetSelectedLanguageIndex(int nIndex);

protected:
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	void BuildLanguagePage();
	void OnCategorySelected(wxCommandEvent& rEvent);
	void OnLanguageChoice(wxCommandEvent& rEvent);

	wxListBox*    m_pCategoryList;
	wxSimplebook* m_pBook;
	wxChoice*     m_pLanguageChoice;
	wxStaticText* m_pRestartNote;

	IndexCb m_fnOnCategoryChanged;
	IndexCb m_fnOnLanguageChanged;
};

#endif
