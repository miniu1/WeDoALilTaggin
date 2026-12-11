#ifndef AUDIO_PLAYBACK_DOCK_BAR_H
#define AUDIO_PLAYBACK_DOCK_BAR_H

#include "File.h"
#include "Models/Thumbnail.h"
#include "Theme.h"

#include <wx/panel.h>

class wxButton;
class wxSlider;
class wxStaticBitmap;
class wxStaticText;
class MediaPlaybackSession;
class IModelProvider;

/* ========================================================================= */
/* ======================== AudioPlaybackDockBar =========================== */
/* ========================================================================= */
/* Full-width slim chrome docked under the main body (above the status bar).
   Does not own or reparent MediaPlayerPanel — MediaPlaybackSession places its
   long-lived surface over GetPlayerHost() while audio background mode is
   active. Video continues to use BackgroundMiniPlayer. */
class AudioPlaybackDockBar : public wxPanel
{
public:
	explicit AudioPlaybackDockBar(wxWindow* pParent);
	~AudioPlaybackDockBar() override;

	void FinishInit(IModelProvider* pModels);
	void ApplyTheme();
	void UpdateLabels();

	bool IsActive() const { return m_bActive; }
	PFile GetFile() const { return m_pFile; }
	wxWindow* GetPlayerHost() const { return m_pPlayerHost; }

	void SetSession(MediaPlaybackSession* pSession);
	void PrepareChromeForFile(PFile pFile, const CThumbnail& rThumbnail);
	void ShowChrome();
	void HideChrome();
	void ExpandToFileDetails();
	void SyncVolumeFromSession();

private:
	void BuildWidgets();
	void UpdateCoverArt(const CThumbnail& rThumbnail);
	void RelayoutOwner();
	void OnCloseClicked(wxCommandEvent& rEvent);
	void OnExpandClicked(wxCommandEvent& rEvent);
	void OnVolumeChanging(wxCommandEvent& rEvent);
	void OnVolumeChanged(wxCommandEvent& rEvent);

	wxPanel*               m_pMetaPanel;
	wxStaticBitmap*        m_pCoverBitmap;
	wxStaticText*          m_pTitle;
	wxStaticText*          m_pSubtitle;
	wxPanel*               m_pPlayerHost;
	wxSlider*              m_pVolumeSlider;
	wxButton*              m_pExpandBtn;
	wxButton*              m_pCloseBtn;
	MediaPlaybackSession*  m_pSession;
	PFile                  m_pFile;
	CThumbnail             m_LastThumbnail;
	bool                   m_bActive;
	ThemeListenerId        m_themeListenerId;
};

#endif
