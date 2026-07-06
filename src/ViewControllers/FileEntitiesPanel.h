#ifndef FILE_ENTITIES_PANEL_H
#define FILE_ENTITIES_PANEL_H

#include <wx/wx.h>

#include <vector>

#include "BaseView.h"
#include "File.h"

class FileEntitiesPanelController; /* owned controller; GetController() in BaseView */
class IModelProvider;

/* ========================================================================= */
/* =========================== FileEntitiesPanel =========================== */
/* ========================================================================= */
/* The entity stripe of the FileInfoPanel. Passive view - the existence check,
   creation-dialog flow and persistence live in FileEntitiesPanelController;
   handlers here just forward intent. */
class FileEntitiesPanel : public TypedView<FileEntitiesPanelController>
{
	DECLARE_DYNAMIC_CLASS(FileEntitiesPanel);

public:
	using Base = TypedView<FileEntitiesPanelController>;

	explicit FileEntitiesPanel(wxWindow* pParent);
	FileEntitiesPanel();

	void OnSize(wxSizeEvent& rEvent);

	/* Enter in the quick-input field: add the named entity if it already
	   exists in the system, otherwise pop the entity creation dialog. */
	void OnEntityQuickInputEnter(wxCommandEvent& rEvent);

	/* "+" button: open the entity creation dialog (no prefill). */
	void OnAddEntityBtnClick(wxCommandEvent& rEvent);

	/* Delete key on the entity list removes the highlighted entity from the
	   file. */
	void OnEntityListKeyDown(wxKeyEvent& rEvent);

	PFile GetSelectedFile(void);
	void SetSelectedFile(PFile pFile);
	void SetSelectedFiles(const std::vector<PFile>& rFiles);
	const std::vector<PFile>& GetSelectedFiles() const { return m_selectedFiles; }
	// TODO: curious as to why we have the same function with singular and plural files
	void PopulateEntities(PFile pFile);
	void PopulateEntities(const std::vector<PFile>& rFiles);

	wxString GetEntitiesListString(int nSelection) const;

	void UpdateLabels() override;

	/* Clear the quick-input text field (used by the controller after it has
	   consumed the typed value). */
	void ClearQuickInput();

	/* The provider is supplied through FinishInit (see BaseView), not the
	   constructor; it is threaded straight into the controller. The parent
	   (FileInfoPanel) drives this after construction. */
	void FinishInit(IModelProvider* pModels) override;

protected:
	void BuildWidgets() override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	/* Rebuild the quick-input autocomplete list (options sourced from the
	   controller, which owns the catalog lookup). */
	void RefreshEntityInputAutocomplete();

	std::vector<PFile> m_selectedFiles;
	wxSizer* m_pSizer;
	wxListBox* m_pEntitiesList;
	wxTextCtrl* m_pEntityInput;
	wxStaticText* m_pText;
	wxButton* m_pAddEntityBtn;

	DECLARE_EVENT_TABLE();
};

#endif
