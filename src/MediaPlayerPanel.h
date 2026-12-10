#ifndef MEDIA_PLAYER_PANEL_H
#define MEDIA_PLAYER_PANEL_H

#include "BaseView.h"
#include "File.h"
#include "Media/MediaFileType.h"
#include "Models/Thumbnail.h"

#include <functional>

#include <wx/mediactrl.h>

class wxStaticBitmap;

/* ========================================================================= */
/* =========================== MediaPlayerPanel ============================ */
/* ========================================================================= */
/* Embedded Windows-native media player (wxMediaCtrl / DirectShow) for Video
   and Audio preview. Audio shows cover art (or a placeholder) above controls. */
class MediaPlayerPanel : public BaseView
{
public:
	using ActionCallback = std::function<void()>;

	MediaPlayerPanel(wxWindow* pParent);
	~MediaPlayerPanel() override;

	void BuildWidgets() override;
	void ApplyTheme() override;

	void SetMedia(PFile pFile, const CThumbnail& rThumbnail);
	void ClearMedia();
	PFile GetFile() const { return m_pFile; }
	EMediaKind GetMediaKind() const { return m_eMediaKind; }

	void SetOnMaximize(ActionCallback fn);

	bool IsLoaded() const { return m_bLoaded; }

private:
	void SyncLayoutForKind();
	void UpdateCoverArt(const CThumbnail& rThumbnail);
	void OnMaximizeClicked(wxCommandEvent& rEvent);
	void OnMediaLoaded(wxMediaEvent& rEvent);
	void OnMediaFinished(wxMediaEvent& rEvent);

	wxMediaCtrl*     m_pMediaCtrl;
	wxStaticBitmap*  m_pCoverBitmap;
	wxButton*        m_pMaximizeBtn;
	PFile            m_pFile;
	EMediaKind       m_eMediaKind;
	bool             m_bLoaded;
	ActionCallback   m_fnOnMaximize;
};

#endif
