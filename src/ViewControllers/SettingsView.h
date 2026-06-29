#ifndef SETTINGS_VIEW_H
#define SETTINGS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h"

#include <functional>
#include <string>

class wxButton;
class wxCheckBox;
class wxChoice;
class wxListBox;
class wxSimplebook;
class wxSpinCtrl;
class wxSpinCtrlDouble;
class wxStaticText;
class wxTextCtrl;
class SettingsViewController;
class IModelProvider;

class SettingsView : public TypedView<SettingsViewController>
{
public:
	using Base = TypedView<SettingsViewController>;

	enum CategoryIndex
	{
		CATEGORY_INDEX_LANGUAGE = 0,
		CATEGORY_INDEX_AI_MODEL = 1
	};

	using IndexCb = std::function<void(int /*choiceOrdinal*/)>;

	explicit SettingsView(wxWindow* pParent);

	void SetOnCategoryChanged(IndexCb fn) { m_fnOnCategoryChanged = std::move(fn); }
	void SetOnLanguageChanged(IndexCb fn) { m_fnOnLanguageChanged = std::move(fn); }
	void SetOnAiModelChanged(std::function<void()> fn) { m_fnOnAiModelChanged = std::move(fn); }

	void SetSelectedLanguageIndex(int nIndex);

	void SetDeepDanbooruRoot(const std::string& s);
	void SetDeepDanbooruProject(const std::string& s);
	void SetDeepDanbooruPython(const std::string& s);
	void SetDeepDanbooruDatabase(const std::string& s);
	void SetDeepDanbooruImagesDir(const std::string& s);
	void SetDeepDanbooruThreshold(float f);
	void SetDeepDanbooruExpandedThreshold(float f);
	void SetDeepDanbooruAutoAdd(bool b);
	void SetAiModelStatusReport(const wxString& sReport);
	void SetInterrogateBackendIndex(int nIndex);
	void SetClipThreshold(float f);
	void SetClipScriptsDir(const std::string& s);
	void SetClipPromoteAcceptCount(int n);
	void SetClipAutoPromote(bool b);
	void SetClipInterrogateDebug(bool b);

	std::string GetDeepDanbooruRoot() const;
	std::string GetDeepDanbooruProject() const;
	std::string GetDeepDanbooruPython() const;
	std::string GetDeepDanbooruDatabase() const;
	std::string GetDeepDanbooruImagesDir() const;
	float       GetDeepDanbooruThreshold() const;
	float       GetDeepDanbooruExpandedThreshold() const;
	bool        GetDeepDanbooruAutoAdd() const;
	int         GetInterrogateBackendIndex() const;
	float       GetClipThreshold() const;
	std::string GetClipScriptsDir() const;
	int         GetClipPromoteAcceptCount() const;
	bool        GetClipAutoPromote() const;
	bool        GetClipInterrogateDebug() const;

	void BindTrainClipLoraHandler(const std::function<void()>& fn);
	void BindRefreshAiModelStatusHandler(const std::function<void()>& fn);
	void BindResetAiModelHandler(const std::function<void()>& fn);

protected:
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	void BuildLanguagePage();
	void BuildAiModelPage();
	void OnCategorySelected(wxCommandEvent& rEvent);
	void OnLanguageChoice(wxCommandEvent& rEvent);
	void OnAiModelFieldChanged(wxCommandEvent& rEvent);

	wxListBox*          m_pCategoryList;
	wxSimplebook*       m_pBook;
	wxChoice*           m_pLanguageChoice;
	wxStaticText*       m_pRestartNote;
	wxTextCtrl*         m_pDdRoot;
	wxTextCtrl*         m_pDdProject;
	wxTextCtrl*         m_pDdPython;
	wxTextCtrl*         m_pDdDatabase;
	wxTextCtrl*         m_pDdImages;
	wxSpinCtrlDouble*   m_pDdThreshold;
	wxSpinCtrlDouble*   m_pDdExpandedThreshold;
	wxCheckBox*         m_pDdAutoAdd;
	wxChoice*           m_pInterrogateBackend;
	wxSpinCtrlDouble*   m_pClipThreshold;
	wxTextCtrl*         m_pClipScripts;
	wxSpinCtrl*         m_pClipPromoteCount;
	wxCheckBox*         m_pClipAutoPromote;
	wxCheckBox*         m_pClipInterrogateDebug;
	wxButton*           m_pClipTrainLora;
	wxTextCtrl*         m_pAiModelStatus;
	wxButton*           m_pRefreshAiModelStatus;
	wxButton*           m_pResetAiModel;

	IndexCb m_fnOnCategoryChanged;
	IndexCb m_fnOnLanguageChanged;
	std::function<void()> m_fnOnAiModelChanged;
	std::function<void()> m_fnTrainClipLora;
	std::function<void()> m_fnRefreshAiModelStatus;
	std::function<void()> m_fnResetAiModel;
};

#endif
