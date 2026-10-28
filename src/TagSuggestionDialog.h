#ifndef TAG_SUGGESTION_DIALOG_H
#define TAG_SUGGESTION_DIALOG_H

#include "Ai/InterrogationTypes.h"
#include "File.h"
#include "ThemedDialog.h"

#include <wx/wx.h>

#include <vector>

class ImagePreviewPanel;
class ImagePreviewViewer;
class wxCheckListBox;
class wxListBox;

/* Modal dialog listing interrogation suggestions with scores. */
class TagSuggestionDialog : public ThemedDialog
{
public:
	TagSuggestionDialog(
		wxWindow* pParent,
		PFile pFile,
		const std::vector<CTagSuggestion>& rSuggestions,
		const std::vector<CTagSuggestion>& rBelowThresholdDebug = std::vector<CTagSuggestion>(),
		float fDebugThreshold = 0.0f);

	std::vector<CTagSuggestion> SelectedSuggestions() const;

private:
	void OnSelectAll(wxCommandEvent& rEvent);
	void OnSelectNone(wxCommandEvent& rEvent);
	void OnNewListMotion(wxMouseEvent& rEvent);
	void OnOnFileListMotion(wxMouseEvent& rEvent);
	void OnListLeave(wxMouseEvent& rEvent);
	void OnImageHeatmapMotion(int nClientX, int nClientY, bool bInsideImage);
	void ShowSuggestionHeatmap(const CTagSuggestion* pSuggestion);
	void ClearSuggestionHeatmap();
	const CTagSuggestion* SuggestionAtListIndex(
		wxListBox* pList,
		const std::vector<CTagSuggestion>& rItems,
		int nIndex) const;

	static bool IsTagOnFile(PFile pFile, const std::string& sTag);

	ImagePreviewPanel* m_pImagePreview;
	ImagePreviewViewer* m_pPreviewViewer;
	wxCheckListBox* m_pNewList;
	wxListBox*      m_pOnFileList;
	wxListBox*      m_pDebugList;
	std::vector<CTagSuggestion> m_NewSuggestions;
	std::vector<CTagSuggestion> m_OnFileSuggestions;

	DECLARE_EVENT_TABLE();
};

#endif
