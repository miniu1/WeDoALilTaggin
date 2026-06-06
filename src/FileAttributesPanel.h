#ifndef FILE_ATTRIBUTES_PANEL_H
#define FILE_ATTRIBUTES_PANEL_H

#include <wx/wx.h>

#include "BaseView.h"
#include "File.h"

class AttributeCreationForm;

/* ========================================================================= */
/* ========================== FileAttributesPanel ========================== */
/* ========================================================================= */
/* The attribute stripe of the FileInfoPanel. */
   // TODO: should it really be a BaseView? or should it be a wxPanel?
class FileAttributesPanel : public BaseView
{
public:
	FileAttributesPanel(wxWindow* pParent);

	void OnSize(wxSizeEvent& rEvent);

	void OnAddAttrBtnClick(wxCommandEvent& rEvent);

	void SetSelectedFile(PFile pFile);
	void PopulateAttributes(PFile pFile);

private:
	PFile m_pSelectedFile;
	wxButton* m_pAddAttrBtn;
	wxSizer* m_pSizer;
	wxListBox* m_pAttrsList;
	wxStaticText* m_pText;

	AttributeCreationForm* m_pAttrForm;

	void OnSaveNewAttrBtnClick(wxCommandEvent& rEvent);
	void OnCancelNewAttrBtnClick(wxCommandEvent& rEvent);

	DECLARE_EVENT_TABLE();
};

#endif
