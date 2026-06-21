#ifndef TAG_SUGGESTION_DIALOG_H
#define TAG_SUGGESTION_DIALOG_H

#include "DeepDanbooru.h"

#include <vector>

class wxCheckListBox;
class wxWindow;

/* Modal dialog listing interrogation suggestions with scores. */
class TagSuggestionDialog : public wxDialog
{
public:
	TagSuggestionDialog(
		wxWindow* pParent,
		const std::vector<DeepDanbooruTagSuggestion>& rSuggestions);

	std::vector<DeepDanbooruTagSuggestion> SelectedSuggestions() const;

private:
	void OnSelectAll(wxCommandEvent& rEvent);
	void OnSelectNone(wxCommandEvent& rEvent);

	wxCheckListBox* m_pList;
	std::vector<DeepDanbooruTagSuggestion> m_Suggestions;
};

#endif
