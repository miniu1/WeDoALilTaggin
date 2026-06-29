#ifndef FILE_INFO_PANEL_H
#define FILE_INFO_PANEL_H

#include <wx/wx.h>

#include <vector>

#include "BaseView.h"
#include "File.h"
#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"

/* Method bodies live in Ui.cpp; only the declaration is exposed here so
   CatalogView.cpp can compose this panel. */
class ImageViewer;          /* defined in Ui.cpp; used only by pointer */
class FileTagsPanel;        /* defined in Ui.cpp; used only by pointer */
class FileAttributesPanel;  /* defined in Ui.cpp; used only by pointer */
class FileEntitiesPanel;    /* defined in Ui.cpp; used only by pointer */
class FileInfoPanelController; /* owned controller; GetController() in .cpp */
class IModelProvider;

/* ========================================================================= */
/* ============================= FileInfoPanel ============================= */
/* ========================================================================= */
class FileInfoPanel : public TypedView<FileInfoPanelController>
{
public:
	using Base = TypedView<FileInfoPanelController>;

	explicit FileInfoPanel(wxWindow* pParent);
	virtual ~FileInfoPanel();

	void PaintEvent(wxPaintEvent& event);
	void PaintNow();
	void Render(wxDC& dc);
	void OnSize(wxSizeEvent& event);

	void OnAddTagBtnClick(wxCommandEvent& rEvent);

	void AddTag(PTag tag);
	void AddAttr(PAttr attr);
	void AddEntity(PEntity entity);

	void DisplayTagsInfoBasedOnFile(PFile pFile);
	void DisplayTagsInfoBasedOnFiles(const std::vector<PFile>& rFiles);

	void SetSelectedFile(PFile pFile);
	void SetSelectedFiles(const std::vector<PFile>& rFiles);
	PFile GetSelectedFile() const;
	const std::vector<PFile>& GetSelectedFiles() const { return m_selectedFiles; }

	void UpdateLabels() override;

	/* Builds the child panels, threads pModels into each via their own
	   FinishInit, then defers to BaseView::FinishInit to create and initialise
	   this panel's controller. Driven by CatalogView after construction. */
	void FinishInit(IModelProvider* pModels) override;

protected:
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	wxStaticText* m_pText;

	wxSizer* m_pSizer;

	wxListBox* m_pTagsList;
	wxListBox* m_pAttrsList;
	wxListBox* m_pEntitiesList;

	FileTagsPanel* m_pTagsPanel;
	FileAttributesPanel* m_pAttrsPanel;
	FileEntitiesPanel* m_pEntitiesPanel;

	std::vector<PFile> m_selectedFiles;

	DECLARE_EVENT_TABLE();
};

#endif
