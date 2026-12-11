#ifndef BACKGROUND_MINI_PLAYER_H
#define BACKGROUND_MINI_PLAYER_H

#include "File.h"
#include "Theme.h"

#include <wx/panel.h>

class wxButton;
class wxStaticText;
class MediaPlaybackSession;
class IModelProvider;

/* ========================================================================= */
/* ========================= BackgroundMiniPlayer ========================== */
/* ========================================================================= */
/* Non-modal chrome overlay parented to the main frame. Does not own or
   reparent MediaPlayerPanel — MediaPlaybackSession places its long-lived
   surface over GetPlayerHost() while mini mode is active. */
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
	wxWindow* GetPlayerHost() const { return m_pPlayerHost; }

	void SetSession(MediaPlaybackSession* pSession);
	void PrepareChromeForFile(PFile pFile);
	void ShowChrome();
	void HideChrome();
	void ExpandToFileDetails();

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
	void EndDragCapture();
	void NotifySessionMoved();

	wxWindow*              m_pOwner;
	wxPanel*               m_pChrome;
	wxStaticText*          m_pTitle;
	wxButton*              m_pExpandBtn;
	wxButton*              m_pCloseBtn;
	wxPanel*               m_pPlayerHost;
	MediaPlaybackSession*  m_pSession;
	PFile                  m_pFile;
	bool                   m_bActive;
	bool                   m_bDragging;
	wxPoint                m_ptDragOffset;
	ThemeListenerId        m_themeListenerId;
};

#endif
