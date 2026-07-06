#ifndef FILE_DETAILS_VIEW_H
#define FILE_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of FileDetailsArgs) */
#include "File.h"        /* PFile */
#include "Detail/DetailWidgets.h"

#include <functional>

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

	void SetOnNavigate(DetailWidgets::DetailNav fn) { m_fnNavigate = std::move(fn); }
	void SetOnAddTag(DetailWidgets::DetailAction fn) { m_fnOnAddTag = std::move(fn); }
	void SetOnInterrogate(DetailWidgets::DetailAction fn) { m_fnOnInterrogate = std::move(fn); }
	void SetOnAddAttribute(DetailWidgets::DetailAction fn) { m_fnOnAddAttr = std::move(fn); }
	void SetOnAddEntity(DetailWidgets::DetailAction fn) { m_fnOnAddEntity = std::move(fn); }
	void SetOnImageClick(DetailWidgets::DetailAction fn) { m_fnOnImageClick = std::move(fn); }

	void Rebuild();

	void UpdateLabels() override;

protected:
	void BuildWidgets() override;
	void FinishInit(IModelProvider* pModels) override;
	ViewController* CreateViewController(IModelProvider* pModels) override;

private:
	void UpdateJson();
	void OnRawToggled(wxCommandEvent& rEvent);
	void OnOkClicked(wxCommandEvent& rEvent);
	void OnImageLeftDown(wxMouseEvent& rEvent);
	void OnImageLeave(wxMouseEvent& rEvent);
	void OnImageClicked(wxMouseEvent& rEvent);
	void OnImageContextMenu(wxContextMenuEvent& rEvent);
	void ShowImageContextMenu(const wxPoint& ptImageClient);

	PFile                        m_pFile;
	DetailWidgets::DetailNav     m_fnNavigate;
	DetailWidgets::DetailAction m_fnOnAddTag;
	DetailWidgets::DetailAction m_fnOnInterrogate;
	DetailWidgets::DetailAction m_fnOnAddAttr;
	DetailWidgets::DetailAction m_fnOnAddEntity;
	DetailWidgets::DetailAction m_fnOnImageClick;

	ImagePreviewPanel*           m_pImagePanel;
	ImagePreviewViewer*          m_pImage;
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
