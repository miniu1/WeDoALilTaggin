#ifndef FILE_DETAILS_VIEW_H
#define FILE_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of FileDetailsArgs) */
#include "File.h"        /* PFile */
#include "Detail/DetailWidgets.h"
#include "Detail/TemporalTimelineView.h"
#include "ImageHeatmapLayout.h"
#include "MediaPlaybackSession.h"
#include "TemporalAnnotation.h"

#include <cstdint>
#include <string>
#include <vector>

/** Forward Declarations */
class wxButton;
class wxCheckBox;
class wxPanel;
class wxScrolledWindow;
class wxStaticText;
class wxTextCtrl;
class ImagePreviewPanel;
class ImagePreviewViewer;
class FileDetailsViewController;
class IModelProvider;
class TagSpanHoverPopup;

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
	void Deactivate() wxOVERRIDE;

	void SetFile(PFile pFile);
	PFile GetFile() const { return m_pFile; }

	/* Layout placeholder that the frame-owned media session surfaces over. */
	wxWindow* GetMediaPlayerHost() const { return m_pMediaHost; }
	/* Called when the floating mini player is closed by the user. */
	void OnMiniPlayerClosed();
	void SetTagChipHighlights(const std::vector<std::string>& rHotTagNames);
	/* Paint tag heatmaps on the preview (palette order) with a tag tooltip. */
	void ShowImageTagHeatmaps(const std::vector<CTagHeatmapOverlay>& rOverlays);
	void ClearImageHeatmaps();

	/* Temporal timeline under the preview (Video). Hidden for other kinds. */
	void SetTimelineVisible(bool bVisible);
	void SetTimelineDuration(int64_t nDurationMs, bool bKnown);
	void SetTimelineSpans(const std::vector<CTimelineSpanVisual>& rSpans);
	void SetTimelineHighlightSpanId(int64_t nSpanId);
	void ApplyTagSpanChipBadges(const std::vector<CFileTagSpan>& rTagSpans);

	/* Hover popup listing/minimap of one tag's temporal spans. */
	void ShowTagSpanHoverPopup(
		PTag pTag,
		const wxRect& rcChipScreen,
		int64_t nDurationMs,
		bool bDurationKnown,
		const std::vector<CTimelineSpanVisual>& rSpans,
		const std::vector<wxString>& rRangeLabels);
	void DismissTagSpanHoverPopup();
	wxWindow* FindTagChipWindow(PTag pTag) const;

	void Rebuild();
	/* Stop inline player before opening the expanded MediaPreviewDialog. */
	void PauseEmbeddedMedia();
	/* Show image vs embedded player for the current file kind. */
	void UpdateEmbeddedMediaPreview();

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
	MediaPlaybackSession::ActionCallback MakeDetailsMaximizeCallback();
	void PromotePlayingMediaToMiniPlayer();
	void ReclaimOrReleaseMiniPlayerForFile(PFile pIncoming);
	bool IsSessionPresentingHere() const;
	MediaPlaybackSession* GetMediaSession() const;

	PFile                        m_pFile;

	ImagePreviewPanel*           m_pImagePanel;
	ImagePreviewViewer*          m_pImage;
	wxPanel*                     m_pMediaHost;
	wxButton*                    m_pOpenMediaBtn;
	TemporalTimelineView*        m_pTimeline;
	TagSpanHoverPopup*           m_pTagSpanPopup;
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
