#ifndef IMAGE_PREVIEW_PANEL_H
#define IMAGE_PREVIEW_PANEL_H

#include "BaseView.h"
#include "File.h"
#include "Models/Thumbnail.h"

#include <functional>

class ImagePreviewViewer;
class ImageViewer;

/* ========================================================================= */
/* =========================== ImagePreviewPanel =========================== */
/* ========================================================================= */
/* ImagePreviewViewer hosted in a sizer so the preview scales with its parent.
   Used wherever an inline image preview can be expanded to ImagePreviewDialog
   (file details view, tag suggestion dialog, etc.). */
class ImagePreviewPanel : public BaseView
{
public:
	using ActionCallback = std::function<void()>;

	ImagePreviewPanel(wxWindow* pParent);

	void SetFile(PFile pFile);
	/* Show a model-provided thumbnail (image / cover art / placeholder). */
	void SetThumbnail(PFile pFile, const CThumbnail& rThumbnail);
	PFile GetFile() const { return m_pFile; }

	ImagePreviewViewer* GetPreviewViewer() const { return m_pImageViewer; }
	ImageViewer* GetImageViewer() const;

	void SetOnMaximize(ActionCallback fn);

	void BuildWidgets() override;
	void ApplyTheme() override;

private:
	void SyncViewerLayout();
	void OnShow(wxShowEvent& rEvent);

	ImagePreviewViewer* m_pImageViewer;
	PFile               m_pFile;
	ActionCallback      m_fnOnMaximize;
};

#endif
