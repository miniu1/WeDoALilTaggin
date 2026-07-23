#ifndef SETTINGS_VIEW_CONTROLLER_H
#define SETTINGS_VIEW_CONTROLLER_H

#include "ViewController.h"

#include <memory>
#include <string>

class SettingsView;
class IModelProvider;

class SettingsViewController : public TypedController<SettingsView>
{
public:
	using Base = TypedController<SettingsView>;

	explicit SettingsViewController(SettingsView* pView, IModelProvider* pModels);
	~SettingsViewController() override;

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
	void StartAiModelStatusWorker(unsigned unGeneration);
	void OnAiModelStatusWorkerFinished(unsigned unGeneration, const std::string& sReport);
	void ApplyAiModelStatusReport(const std::string& sReport);
	void ShowAiModelStatusLoadingPlaceholder();
	void OnRefreshAiModelStatus();
	void OnResetAiModel();
	void OnTrainClipLora();

	bool     m_bLoadingAiModelSettings = false;
	bool     m_bAiModelStatusRefreshInFlight = false;
	bool     m_bAiModelStatusRefreshQueued = false;
	unsigned m_unAiModelStatusGeneration = 0;

	/* Keeps async CallAfter completions from touching a destroyed controller. */
	std::shared_ptr<char> m_pAsyncAliveToken;
};

#endif
