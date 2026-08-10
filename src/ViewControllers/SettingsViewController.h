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

	void HandleCategoryChanged(int nCategoryIndex);
	void HandleLanguageChoice(int nLanguageOrdinal);
	void HandleAiModelChanged();
	void HandleRefreshAiModelStatus();
	void HandleResetAiModel();
	void HandleTrainClipLora();

protected:
	void OnLanguageChanged() override;

private:
	void LoadAiModelSettingsIntoView();
	void SaveAiModelSettingsFromView();
	void RefreshInterrogationModelSummary();
	void RefreshAiModelStatus();
	void StartAiModelStatusWorker(unsigned unGeneration);
	void OnAiModelStatusWorkerFinished(unsigned unGeneration, const std::string& sReport);
	void ApplyAiModelStatusReport(const std::string& sReport);
	void ShowAiModelStatusLoadingPlaceholder();

	bool     m_bLoadingAiModelSettings = false;
	bool     m_bAiModelStatusRefreshInFlight = false;
	bool     m_bAiModelStatusRefreshQueued = false;
	unsigned m_unAiModelStatusGeneration = 0;

	/* Keeps async CallAfter completions from touching a destroyed controller. */
	std::shared_ptr<char> m_pAsyncAliveToken;
};

#endif
