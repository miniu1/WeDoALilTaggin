#ifndef MEDIA_PLAYER_PANEL_H
#define MEDIA_PLAYER_PANEL_H

#include "BaseView.h"
#include "File.h"
#include "Media/MediaFileType.h"
#include "Models/Thumbnail.h"

#include <functional>

#include <wx/mediactrl.h>
#include <wx/timer.h>

class wxButton;
class wxPanel;
class wxSlider;
class wxStaticBitmap;
class wxStaticText;

/* ========================================================================= */
/* =========================== MediaPlayerPanel ============================ */
/* ========================================================================= */
/* Embedded Windows-native media player (wxMediaCtrl / DirectShow) for Video
   and Audio preview. Audio shows cover art (or a placeholder) above controls.
   Includes a seek scrubber. Owned by MediaPlaybackSession for the main
   window; the panel/HWND must not be reparented while playing. */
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
	bool IsPlaying() const;
	bool IsPaused() const;
	/* Playing or paused mid-stream — keep a background mini player. */
	bool ShouldPersistInBackground() const;
	wxFileOffset Tell() const;
	wxFileOffset Length() const;
	/* Pause without seeking to 0 (unlike Stop). Used before HWND reparent. */
	void PausePlayback();
	void RestorePlayback(wxFileOffset nPos, bool bPlay);

	/* Compact chrome for the floating mini player (smaller cover reserve). */
	void SetCompactMode(bool bCompact);

	/* Slim layout for the docked audio bar (no cover / maximize in panel). */
	void SetDockMode(bool bDock);

	const CThumbnail& GetLastThumbnail() const { return m_LastThumbnail; }
	double GetVolume() const;
	void SetVolume(double dVolume);

private:
	void SyncLayoutForKind();
	void UpdateCoverArt(const CThumbnail& rThumbnail);
	void UpdateScrubberFromMedia();
	void SeekFromScrubber();
	wxString FormatTimeMs(wxFileOffset nMs) const;
	void OnMaximizeClicked(wxCommandEvent& rEvent);
	void OnMediaLoaded(wxMediaEvent& rEvent);
	void OnMediaFinished(wxMediaEvent& rEvent);
	void OnScrubberChanging(wxCommandEvent& rEvent);
	void OnScrubberChanged(wxCommandEvent& rEvent);
	void OnScrubberTimer(wxTimerEvent& rEvent);

	wxMediaCtrl*     m_pMediaCtrl;
	wxStaticBitmap*  m_pCoverBitmap;
	wxButton*        m_pMaximizeBtn;
	wxPanel*         m_pScrubberBar;
	wxStaticText*    m_pTimeCurrent;
	wxSlider*        m_pSeekSlider;
	wxStaticText*    m_pTimeDuration;
	wxTimer          m_scrubberTimer;
	PFile            m_pFile;
	EMediaKind       m_eMediaKind;
	bool             m_bLoaded;
	bool             m_bCompactMode;
	bool             m_bDockMode;
	bool             m_bScrubbing;
	CThumbnail       m_LastThumbnail;
	ActionCallback   m_fnOnMaximize;
};

#endif
