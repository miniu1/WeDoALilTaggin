#ifndef FILE_TAGS_PANEL_H
#define FILE_TAGS_PANEL_H

#include <wx/wx.h>

#include <vector>

#include "BaseView.h"
#include "File.h"

class FileTagsPanelController; /* owned controller; GetController() in BaseView */
class IModelProvider;

/* ========================================================================= */
/* ============================== FileTagsPanel ============================ */
/* ========================================================================= */
/* The tag stripe of the FileInfoPanel: a list of the selected file's tags
   plus a quick-input field with autocomplete. Passive view - all application
   logic (creating/registering tags, persistence, duplicate handling) lives in
   FileTagsPanelController; the event handlers here just forward intent. */
class FileTagsPanel : public TypedView<FileTagsPanelController>
{
	DECLARE_DYNAMIC_CLASS(FileTagsPanel);

public:
	using Base = TypedView<FileTagsPanelController>;

	FileTagsPanel();
	explicit FileTagsPanel(wxWindow* pParent);

	void OnSize(wxSizeEvent& rEvent);

	void OnTagQuickInputEnter(wxCommandEvent& rEvent);

	/* "+" button: open the tag-creation form via the controller. */
	void OnAddTagBtnClick(wxCommandEvent& rEvent);

	/* CLIP-interrogate button: ask the controller to suggest + attach tags. */
	void OnInterrogateBtnClick(wxCommandEvent& rEvent);

	/* Delete key on the tag list removes the highlighted tag from the file. */
	void OnTagListKeyDown(wxKeyEvent& rEvent);

	void SetSelectedFile(PFile pFile);
	void SetSelectedFiles(const std::vector<PFile>& rFiles);
	PFile GetSelectedFile() const;
	const std::vector<PFile>& GetSelectedFiles() const { return m_selectedFiles; }
	void PopulateTags(PFile pFile);
	void PopulateTags(const std::vector<PFile>& rFiles);

	wxString GetTagsListString(int nSelection) const;

	void UpdateLabels() override;

	/* Clear the quick-input text field (used by the controller after it has
	   consumed or rejected the typed value). */
	void ClearQuickInput();

	/* The provider is supplied through FinishInit (see BaseView), not the
	   constructor; it is threaded straight into the controller. The parent
	   (FileInfoPanel) drives this after construction. */
	void FinishInit(IModelProvider* pModels) override;

protected:
	void BuildWidgets() override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	void RefreshTagInputAutocomplete();

	std::vector<PFile> m_selectedFiles;
	wxSizer* m_pSizer;
	wxListBox* m_pTagsList;
	wxTextCtrl* m_pTagInput;
	wxStaticText* m_pText;
	wxButton* m_pAddTagBtn;
	wxButton* m_pInterrogateBtn;

	DECLARE_EVENT_TABLE();
};

#endif
