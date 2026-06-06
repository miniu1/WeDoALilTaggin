#ifndef FILE_TAGS_PANEL_H
#define FILE_TAGS_PANEL_H

#include <wx/wx.h>

#include "BaseView.h"
#include "File.h"

/* ========================================================================= */
/* ============================== FileTagsPanel ============================ */
/* ========================================================================= */
/* The tag stripe of the FileInfoPanel: a list of the selected file's tags
   plus a quick-input field with autocomplete. */
class FileTagsPanel : public BaseView
{
	DECLARE_DYNAMIC_CLASS(FileTagsPanel);

public:
	FileTagsPanel();
	FileTagsPanel(wxWindow* pParent);

	void OnSize(wxSizeEvent& rEvent);

	void OnAddTagBtnClick(wxCommandEvent& rEvent);
	void OnRemoveTagBtnClick(wxCommandEvent& rEvent);
	void OnTagQuickInputEnter(wxCommandEvent& rEvent);

	void SetSelectedFile(PFile pFile);
	void PopulateTags(PFile pFile);

private:
	void RefreshTagInputAutocomplete();

	PFile m_pSelectedFile;
	wxButton* m_pAddTagBtn;
	wxButton* m_pRemoveTagBtn;
	wxSizer* m_pSizer;
	wxListBox* m_pTagsList;
	wxTextCtrl* m_pTagInput;
	wxStaticText* m_pText;

	DECLARE_EVENT_TABLE();
};

#endif
