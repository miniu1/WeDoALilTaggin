#ifndef SETTINGS_VIEW_CONTROLLER_H
#define SETTINGS_VIEW_CONTROLLER_H

#include "ViewController.h"

class SettingsView;
class IModelProvider;

class SettingsViewController : public TypedController<SettingsView>
{
public:
	using Base = TypedController<SettingsView>;

	explicit SettingsViewController(SettingsView* pView, IModelProvider* pModels);

	void Init() override;

protected:
	void OnLanguageChanged() override;

private:
	void OnCategoryChanged(int nCategoryIndex);
	void OnLanguageChanged(int nLanguageOrdinal);
	void OnAiModelChanged();
	void LoadAiModelSettingsIntoView();
	void SaveAiModelSettingsFromView();
	void RefreshInterrogationModelSummary();
	void RefreshAiModelStatus();
	void OnRefreshAiModelStatus();
	void OnResetAiModel();
	void OnTrainClipLora();

	bool m_bLoadingAiModelSettings = false;
};

#endif
