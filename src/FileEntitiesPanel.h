#ifndef FILE_ENTITIES_PANEL_H
#define FILE_ENTITIES_PANEL_H

#include <wx/wx.h>

#include "BaseView.h"
#include "File.h"

class AttributeCreationForm;

/* ========================================================================= */
/* =========================== FileEntitiesPanel =========================== */
/* ========================================================================= */
/* The entity stripe of the FileInfoPanel. */
class FileEntitiesPanel : public BaseView
{
	DECLARE_DYNAMIC_CLASS(FileEntitiesPanel);

public:
	FileEntitiesPanel(wxWindow* pParent);
	FileEntitiesPanel();

	void OnSize(wxSizeEvent& rEvent);

	void OnAddEntityBtnClick(wxCommandEvent& rEvent);

	PFile GetSelectedFile(void);
	void SetSelectedFile(PFile pFile);
	void PopulateEntities(PFile pFile);

	//void OnEntityCreateAttr(wxCommandEvent& rEvent);

private:
	PFile m_pSelectedFile;
	wxButton* m_pAddEntityBtn;
	wxSizer* m_pSizer;
	wxListBox* m_pEntitiesList;
	wxStaticText* m_pText;

	AttributeCreationForm* m_pAttrForm;

	DECLARE_EVENT_TABLE();
};

#endif
