#ifndef CLIP_TRAIN_LORA_DIALOG_H
#define CLIP_TRAIN_LORA_DIALOG_H

#include "ClipInterrogator.h"
#include "ThemedDialog.h"
#include <vector>
#include <wx/wx.h>

class wxButton;
class wxListBox;
class wxStaticText;

/* Modal review dialog shown before CLIP LoRA training from feedback. */
class ClipTrainLoraDialog : public ThemedDialog
{
public:
	ClipTrainLoraDialog(wxWindow* pParent, const ClipTrainLoraPreview& rPreview);

	bool IsTrainingBlocked() const;

private:
	void AddPathRow(
		wxSizer* pParentSizer,
		const wxString& sLabel,
		const std::string& sValue);

	void WrapIntroTexts(int nMaxWidth);

	ClipTrainLoraPreview       m_preview;
	wxStaticText*              m_pIntro;
	wxStaticText*              m_pSummary;
	wxStaticText*              m_pSkippedNote;
	wxStaticText*              m_pParamsNote;
	wxStaticText*              m_pStepsNote;
	wxListBox*                 m_pPairList;
	wxListBox*                 m_pTagList;
	wxButton*                  m_pStartBtn;
	std::vector<wxStaticText*> m_pathValueLabels;
};

#endif
