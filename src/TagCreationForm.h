#ifndef TAG_CREATION_FORM_H
#define TAG_CREATION_FORM_H

#include <wx/wx.h>

#include "File.h"

/* ========================================================================= */
/* ============================ TagCreationForm ============================ */
/* ========================================================================= */
/* Specialized wxDialog for adding tags to a file (multi-tag list, suggested
   tags, CLIP interrogation). */
class TagCreationForm : public wxDialog
{
public:
	TagCreationForm();
	TagCreationForm(wxWindow* pParent, PFile pSelectedFile);

	wxString GetInputTagValueAtIndex(int nIndex);
	int      GetNumInputTagValues(void);

	void OnTagEnter(wxCommandEvent& rEvent);
	void OnInterrogateBtnPress(wxCommandEvent& rEvent);
	void OnAddSuggestedTagBtnPress(wxCommandEvent& rEvent);
	void OnRemoveTagBtnPress(wxCommandEvent& rEvent);
	void OnEditTagBtnPress(wxCommandEvent& rEvent);
	void OnAddAllSuggestedTagsBtnPress(wxCommandEvent& rEvent);

private:
	wxSizer* m_pDiagSizer;
		wxSizer* m_pTagInputSizer;
			wxStaticText* m_pTagInputLabel;
			wxTextCtrl* m_pTagInput;

		wxSizer* m_pTagsListSizer;
			wxSizer* m_pSuggestedTagsListSizer;
				wxStaticText* m_pSuggestedTagsListLabel;
				wxListBox* m_pSuggestedTagsList;
				wxButton* m_pInterrogateBtn;

			wxSizer* m_pTagsManipulatorBtnSizer;
				wxButton* m_pAddSuggestedTagBtn;
				wxButton* m_pRemoveTagBtn;
				wxButton* m_pEditTagBtn;
				wxButton* m_pAddAllSuggestedTagsBtn;

			wxSizer* m_pFileTagsListSizer;
				wxStaticText* m_pFileTagsListLabel;
				wxListBox* m_pFileTagsList;

		wxSizer* m_pButtonsSizer;

	PFile m_pSelectedFile;

	bool m_bInterrogationInProgress;

	void AddSuggestedTagByIdx(int nIdx);

	DECLARE_EVENT_TABLE();
};

#endif
