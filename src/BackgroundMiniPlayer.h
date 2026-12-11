#ifndef BACKGROUND_MINI_PLAYER_H
#define BACKGROUND_MINI_PLAYER_H

#include "File.h"
#include "Theme.h"

#include <wx/panel.h>

class wxButton;
class wxStaticText;
class MediaPlayerPanel;
class IModelProvider;

/* ========================================================================= */
/* ========================= BackgroundMiniPlayer ========================== */
/* ========================================================================= */
/* Non-modal overlay panel parented to the main frame (not a floating tool
   window). Reparents an existing MediaPlayerPanel so playback continues after
   File Details is hidden, while staying in the same top-level HWND tree so
   ActiveMovie/DirectShow is not moved across top-level windows. */
class BackgroundMiniPlayer : public wxPanel
{
public:
	explicit BackgroundMiniPlayer(wxWindow* pParent);
	~BackgroundMiniPlayer() override;

	void FinishInit(IModelProvider* pModels);
	void ApplyTheme();
	void UpdateLabels();

	bool IsActive() const { return m_bActive; }
	PFile GetFile() const { return m_pFile; }
	MediaPlayerPanel* GetPlayer() const { return m_pPlayer; }

	void TakePlayer(MediaPlayerPanel* pPlayer);
	void ReturnPlayerTo(wxWindow* pHost);
	void CloseAndReturnPlayerTo(wxWindow* pHost);
	/* Keep the overlay above full-client content views after Show/Activate. */
	void BringOverlayToFront();

private:
	void BuildWidgets();
	void PositionInOwnerCorner();
	void ClampToOwnerClient();
	void SyncSizeForMedia();
	void OnCloseClicked(wxCommandEvent& rEvent);
	void OnExpandClicked(wxCommandEvent& rEvent);
	void OnTitleBarLeftDown(wxMouseEvent& rEvent);
	void OnTitleBarLeftUp(wxMouseEvent& rEvent);
	void OnTitleBarMotion(wxMouseEvent& rEvent);
	void OnOwnerSize(wxSizeEvent& rEvent);
	void ExpandToFileDetails();
	void DetachPlayerFromCurrentParent(MediaPlayerPanel* pPlayer);
	void AttachPlayerToHost(MediaPlayerPanel* pPlayer, wxWindow* pHost);
	void EndDragCapture();
	void SnapshotAndPausePlayback(
		MediaPlayerPanel* pPlayer,
		wxFileOffset& rnPos,
		bool& rbWasPlaying);
	void ScheduleRestorePlayback(
		MediaPlayerPanel* pPlayer,
		wxFileOffset nPos,
		bool bWasPlaying);

	wxWindow*         m_pOwner;
	wxPanel*          m_pChrome;
	wxStaticText*     m_pTitle;
	wxButton*         m_pExpandBtn;
	wxButton*         m_pCloseBtn;
	wxPanel*          m_pPlayerHost;
	MediaPlayerPanel* m_pPlayer;
	PFile             m_pFile;
	bool              m_bActive;
	bool              m_bDragging;
	wxPoint           m_ptDragOffset;
	ThemeListenerId   m_themeListenerId;
};

#endif
