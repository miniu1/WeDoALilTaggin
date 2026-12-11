#ifndef MEDIA_PLAYBACK_SESSION_H
#define MEDIA_PLAYBACK_SESSION_H

#include "File.h"
#include "Media/MediaFileType.h"
#include "Models/Thumbnail.h"

#include <functional>

#include <wx/panel.h>

class MediaPlayerPanel;
class IModelProvider;
class BackgroundMiniPlayer;
class AudioPlaybackDockBar;

/* ========================================================================= */
/* ======================== MediaPlaybackSession =========================== */
/* ========================================================================= */
/* Frame-owned media session. Owns one long-lived MediaPlayerPanel / wxMediaCtrl
   (ActiveMovie) that is never reparented. File Details, BackgroundMiniPlayer,
   and AudioPlaybackDockBar only bind presentation: the surface is Move/Sized
   over a host rect. */
class MediaPlaybackSession
{
public:
	using ActionCallback = std::function<void()>;

	enum class EPresentMode
	{
		None,
		Details,
		Mini
	};

	explicit MediaPlaybackSession(wxWindow* pFrame);
	~MediaPlaybackSession();

	void FinishInit(IModelProvider* pModels);

	MediaPlayerPanel* GetPlayer() const { return m_pPlayer; }
	wxWindow* GetSurface() const { return m_pSurface; }
	PFile GetFile() const;
	EMediaKind GetMediaKind() const;
	EPresentMode GetPresentMode() const { return m_eMode; }
	bool HasLoadedMedia() const;
	bool ShouldPersistInBackground() const;
	bool IsBackgroundChromeActive() const;

	/* Load (or keep) media and place the surface over the File Details host. */
	void PresentInDetails(
		wxWindow* pAnchorHost,
		PFile pFile,
		const CThumbnail& rThumbnail,
		ActionCallback fnOnMaximize);

	/* Park continuous playback in background chrome (no pause / no reparent).
	   Video uses the floating mini player; audio uses the docked bar. */
	void ParkInMini(BackgroundMiniPlayer* pMini, AudioPlaybackDockBar* pDock);

	/* Return continuous playback into File Details (no pause / no reparent). */
	void ReclaimToDetails(wxWindow* pAnchorHost, ActionCallback fnOnMaximize);

	/* Stop playback and hide the surface (and background chrome if active). */
	void Stop();

	/* Clear media only when presenting in details (e.g. open expanded dialog). */
	void ClearIfPresentingInDetails();

	/* Reposition the surface over the current anchor (resize / mini drag). */
	void SyncSurfaceToCurrentAnchor();

	void RaiseSurface();

private:
	void HideBackgroundChrome();
	void PlaceSurfaceOver(wxWindow* pAnchor);
	void HideSurface();
	void BindAnchorSize(wxWindow* pAnchor);
	void UnbindAnchorSize();
	void OnAnchorSize(wxSizeEvent& rEvent);

	wxWindow*              m_pFrame;
	wxPanel*               m_pSurface;
	MediaPlayerPanel*      m_pPlayer;
	wxWindow*              m_pAnchor;
	BackgroundMiniPlayer*  m_pMini;
	AudioPlaybackDockBar*  m_pDock;
	EPresentMode           m_eMode;
	bool                   m_bAnchorSizeBound;
};

#endif
