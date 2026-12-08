#ifndef FILE_DETAILS_VIEW_H
#define FILE_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of FileDetailsArgs) */
#include "File.h"        /* PFile */
#include "Detail/DetailWidgets.h"
#include "ImageHeatmapLayout.h"

#include <string>
#include <vector>

/** Forward Declarations */
class wxButton;
class wxCheckBox;
class wxScrolledWindow;
class wxStaticText;
class wxTextCtrl;
class ImagePreviewPanel;
class ImagePreviewViewer;
class FileDetailsViewController;
class IModelProvider;

struct FileDetailsArgs : public ViewArgs
{
	PFile pFile = NULL;
};

/* ========================================================================= */
/* ============================ FileDetailsView ============================= */
/* ========================================================================= */
class FileDetailsView : public TypedView<FileDetailsViewController>
{
public:
	using Base = TypedView<FileDetailsViewController>;

	FileDetailsView(wxWindow* pParent, PFile pFile = NULL);

	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	void SetFile(PFile pFile);
	PFile GetFile() const { return m_pFile; }
	void SetTagChipHighlights(const std::vector<std::string>& rHotTagNames);
	/* Paint tag heatmaps on the preview (palette order) with a tag tooltip. */
	void ShowImageTagHeatmaps(const std::vector<CTagHeatmapOverlay>& rOverlays);
	void ClearImageHeatmaps();

	void Rebuild();

	void UpdateLabels() override;

protected:
	void BuildWidgets() override;
	void FinishInit(IModelProvider* pModels) override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	DetailWidgets::DetailNav MakeNavigateCb();
	DetailWidgets::DetailTextSubmit MakeAddTagCb();
	DetailWidgets::DetailAction MakeInterrogateCb();
	DetailWidgets::DetailTextSubmit MakeAddAttributeCb();
	DetailWidgets::DetailTextSubmit MakeAddEntityCb();
	DetailWidgets::DetailAutocompleteBind MakeTagAutocompleteBindCb();

	void UpdateJson();
	void OnRawToggled(wxCommandEvent& rEvent);
	void OnOkClicked(wxCommandEvent& rEvent);
	void OnImageLeftDown(wxMouseEvent& rEvent);
	void OnImageLeave(wxMouseEvent& rEvent);
	void OnImageClicked(wxMouseEvent& rEvent);
	void OnImageContextMenu(wxContextMenuEvent& rEvent);
	void ShowImageContextMenu(const wxPoint& ptImageClient);
	void OnImageHeatmapMotion(int nClientX, int nClientY, bool bInsideImage);
	void OnOpenMediaClicked(wxCommandEvent& rEvent);
	void UpdateOpenMediaButton();

	PFile                        m_pFile;

	ImagePreviewPanel*           m_pImagePanel;
	ImagePreviewViewer*          m_pImage;
	wxButton*                    m_pOpenMediaBtn;
	wxScrolledWindow*            m_pScroll;
	wxStaticText*                m_pTitleLabel;
	wxStaticText*                m_pPathLabel;
	wxStaticText*                m_pIdLabel;
	DetailWidgets::DetailSection* m_pTagsSection;
	DetailWidgets::DetailSection* m_pAttrsSection;
	DetailWidgets::DetailSection* m_pEntitiesSection;
	wxTextCtrl*       m_pJsonText;
	wxCheckBox*       m_pRawCheck;
	wxButton*         m_pOkBtn;
	bool              m_bImageLeftDown;
	bool              m_bImageMaximizeLeftDown;
};

#endif
