#ifndef TAG_CREATION_FORM_H
#define TAG_CREATION_FORM_H

#include "BaseForm.h"

#include "File.h"
#include "Localization.h"

class IModelProvider;

/* ========================================================================= */
/* ============================ TagCreationForm ============================ */
/* ========================================================================= */
/* Compact wxDialog for entering a single new tag value. */
class TagCreationForm : public BaseForm
{
public:
	TagCreationForm();
	TagCreationForm(wxWindow* pParent, PFile pSelectedFile = NULL, IModelProvider* pModels = NULL);
	~TagCreationForm();

	wxString GetInputTagValueAtIndex(int nIndex);
	int      GetNumInputTagValues(void);

private:
	void UpdateLabels();
	void OnTagEnter(wxCommandEvent& rEvent);
	void OnShow(wxShowEvent& rEvent);

	wxStaticText*      m_pTagInputLabel;
	wxTextCtrl*        m_pTagInput;
	LanguageListenerId m_languageListenerId;

	DECLARE_EVENT_TABLE();
};

#endif
