#ifndef FILE_ATTRIBUTES_PANEL_H
#define FILE_ATTRIBUTES_PANEL_H

#include <wx/wx.h>

#include <vector>

#include "BaseView.h"
#include "File.h"

class FileAttributesPanelController; /* owned controller; GetController() in BaseView */
class IModelProvider;

/* ========================================================================= */
/* ========================== FileAttributesPanel ========================== */
/* ========================================================================= */
/* The attribute stripe of the FileInfoPanel. Passive view - the existence
   check, creation-form flow and persistence live in
   FileAttributesPanelController; handlers here just forward intent. */
class FileAttributesPanel : public TypedView<FileAttributesPanelController>
{
public:
	using Base = TypedView<FileAttributesPanelController>;

	explicit FileAttributesPanel(wxWindow* pParent);

	void OnSize(wxSizeEvent& rEvent);

	/* Enter in the quick-input field: add the named attribute if it already
	   exists, create immediately from a complete "name: value" string, or
	   pop the AttributeCreationForm when only a name is present. */
	void OnAttrQuickInputEnter(wxCommandEvent& rEvent);

	/* "+" button: open the attribute creation form (no prefill). */
	void OnAddAttrBtnClick(wxCommandEvent& rEvent);

	/* Delete key on the attribute list removes the highlighted attribute from
	   the file. */
	void OnAttrListKeyDown(wxKeyEvent& rEvent);

	void SetSelectedFile(PFile pFile);
	void SetSelectedFiles(const std::vector<PFile>& rFiles);
	PFile GetSelectedFile() const;
	const std::vector<PFile>& GetSelectedFiles() const { return m_selectedFiles; }
	void PopulateAttributes(PFile pFile);
	void PopulateAttributes(const std::vector<PFile>& rFiles);

	wxString GetAttrsListString(int nSelection) const;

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
	void RefreshAttrInputAutocomplete();

	std::vector<PFile> m_selectedFiles;
	wxSizer* m_pSizer;
	wxListBox* m_pAttrsList;
	wxTextCtrl* m_pAttrInput;
	wxStaticText* m_pText;
	wxButton* m_pAddAttrBtn;

	DECLARE_EVENT_TABLE();
};

#endif
