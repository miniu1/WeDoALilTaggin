#include "MediaPlaybackSession.h"

#include "AudioPlaybackDockBar.h"
#include "BackgroundMiniPlayer.h"
#include "MediaPlayerPanel.h"
#include "Theme.h"
#include "logging/Logging.h"

#include <wx/sizer.h>

#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif

namespace {

void EnableClipSiblings(wxWindow* pWindow)
{
#ifdef __WXMSW__
	if (NULL == pWindow)
	{
		return;
	}
	const WXHWND hWnd = pWindow->GetHWND();
	if (NULL == hWnd)
	{
		return;
	}
	HWND const hNative = reinterpret_cast<HWND>(hWnd);
	const LONG nStyle = ::GetWindowLong(hNative, GWL_STYLE);
	if (0 == (nStyle & WS_CLIPSIBLINGS))
	{
		::SetWindowLong(hNative, GWL_STYLE, nStyle | WS_CLIPSIBLINGS);
	}
#else
	(void)pWindow;
#endif
}

} /* anonymous namespace */

MediaPlaybackSession::MediaPlaybackSession(wxWindow* pFrame)
	: m_pFrame(pFrame),
	  m_pSurface(NULL),
	  m_pPlayer(NULL),
	  m_pAnchor(NULL),
	  m_pMini(NULL),
	  m_pDock(NULL),
	  m_eMode(EPresentMode::None),
	  m_bAnchorSizeBound(false)
{
}

MediaPlaybackSession::~MediaPlaybackSession()
{
	UnbindAnchorSize();
	m_pPlayer = NULL;
	m_pSurface = NULL;
	m_pAnchor = NULL;
	m_pMini = NULL;
	m_pDock = NULL;
}

void MediaPlaybackSession::FinishInit(IModelProvider* pModels)
{
	if ((NULL == m_pFrame) || (NULL != m_pSurface))
	{
		return;
	}

	m_pSurface = new wxPanel(
		m_pFrame,
		wxID_ANY,
		wxDefaultPosition,
		wxDefaultSize,
		wxTAB_TRAVERSAL | wxBORDER_NONE);
	m_pSurface->Hide();
	EnableClipSiblings(m_pSurface);

	m_pPlayer = new MediaPlayerPanel(m_pSurface);
	m_pPlayer->FinishInit(pModels);

	wxBoxSizer* const pSizer = new wxBoxSizer(wxVERTICAL);
	pSizer->Add(m_pPlayer, 1, wxEXPAND);
	m_pSurface->SetSizer(pSizer);

	m_pSurface->SetBackgroundColour(Theme::instance().Get(ColorRole::WindowBg));
}

PFile MediaPlaybackSession::GetFile() const
{
	PFile pFile = NULL;
	if (NULL != m_pPlayer)
	{
		pFile = m_pPlayer->GetFile();
	}
	return pFile;
}

EMediaKind MediaPlaybackSession::GetMediaKind() const
{
	EMediaKind eKind = EMediaKind::Unknown;
	if (NULL != m_pPlayer)
	{
		eKind = m_pPlayer->GetMediaKind();
	}
	return eKind;
}

bool MediaPlaybackSession::HasLoadedMedia() const
{
	return (NULL != m_pPlayer) && m_pPlayer->IsLoaded();
}

bool MediaPlaybackSession::ShouldPersistInBackground() const
{
	bool bPersist = false;
	if (NULL != m_pPlayer)
	{
		bPersist = m_pPlayer->ShouldPersistInBackground();
	}
	return bPersist;
}

bool MediaPlaybackSession::IsBackgroundChromeActive() const
{
	const bool bMiniActive = (NULL != m_pMini) && m_pMini->IsActive();
	const bool bDockActive = (NULL != m_pDock) && m_pDock->IsActive();
	return bMiniActive || bDockActive;
}

void MediaPlaybackSession::HideBackgroundChrome()
{
	if (NULL != m_pMini)
	{
		m_pMini->HideChrome();
		m_pMini = NULL;
	}
	if (NULL != m_pDock)
	{
		m_pDock->HideChrome();
		m_pDock = NULL;
	}
}

void MediaPlaybackSession::BindAnchorSize(wxWindow* pAnchor)
{
	UnbindAnchorSize();
	if (NULL == pAnchor)
	{
		return;
	}
	pAnchor->Bind(wxEVT_SIZE, &MediaPlaybackSession::OnAnchorSize, this);
	m_bAnchorSizeBound = true;
}

void MediaPlaybackSession::UnbindAnchorSize()
{
	if (m_bAnchorSizeBound && (NULL != m_pAnchor))
	{
		m_pAnchor->Unbind(wxEVT_SIZE, &MediaPlaybackSession::OnAnchorSize, this);
		m_bAnchorSizeBound = false;
	}
}

void MediaPlaybackSession::OnAnchorSize(wxSizeEvent& rEvent)
{
	if ((EPresentMode::None != m_eMode) && (NULL != m_pAnchor))
	{
		PlaceSurfaceOver(m_pAnchor);
	}
	rEvent.Skip();
}

void MediaPlaybackSession::PlaceSurfaceOver(wxWindow* pAnchor)
{
	if ((NULL == m_pSurface) || (NULL == pAnchor) || (NULL == m_pFrame))
	{
		return;
	}

	const wxRect rcScreen = pAnchor->GetScreenRect();
	const wxPoint ptClient = m_pFrame->ScreenToClient(rcScreen.GetTopLeft());
	m_pSurface->SetSize(ptClient.x, ptClient.y, rcScreen.GetWidth(), rcScreen.GetHeight());
	if ((NULL != m_pPlayer) && m_pSurface->IsShown())
	{
		m_pSurface->Layout();
	}
}

void MediaPlaybackSession::HideSurface()
{
	if (NULL != m_pSurface)
	{
		m_pSurface->Hide();
	}
}

void MediaPlaybackSession::RaiseSurface()
{
	if ((NULL == m_pSurface) || !m_pSurface->IsShown())
	{
		return;
	}

	m_pSurface->Raise();
#ifdef __WXMSW__
	const WXHWND hWnd = m_pSurface->GetHWND();
	if (NULL != hWnd)
	{
		HWND const hNative = reinterpret_cast<HWND>(hWnd);
		::SetWindowPos(
			hNative,
			HWND_TOP,
			0,
			0,
			0,
			0,
			SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
	}
#endif
}

void MediaPlaybackSession::SyncSurfaceToCurrentAnchor()
{
	if ((NULL != m_pAnchor) && (EPresentMode::None != m_eMode))
	{
		PlaceSurfaceOver(m_pAnchor);
		RaiseSurface();
	}
}

void MediaPlaybackSession::PresentInDetails(
	wxWindow* pAnchorHost,
	PFile pFile,
	const CThumbnail& rThumbnail,
	ActionCallback fnOnMaximize)
{
	if ((NULL == m_pPlayer) || (NULL == pAnchorHost))
	{
		return;
	}

	HideBackgroundChrome();

	m_pAnchor = pAnchorHost;
	m_eMode = EPresentMode::Details;
	BindAnchorSize(pAnchorHost);

	m_pPlayer->SetDockMode(false);
	m_pPlayer->SetCompactMode(false);
	m_pPlayer->SetOnMaximize(std::move(fnOnMaximize));

	const bool bSameLoaded =
		(m_pPlayer->GetFile() == pFile) && m_pPlayer->IsLoaded();
	if (!bSameLoaded)
	{
		m_pPlayer->SetMedia(pFile, rThumbnail);
	}

	pAnchorHost->Show(true);
	PlaceSurfaceOver(pAnchorHost);
	m_pSurface->Show(true);
	m_pPlayer->Show(true);
	m_pSurface->Layout();
	RaiseSurface();

	LOGDBG(
		"MediaPlaybackSession::PresentInDetails file=%s sameLoaded=%d",
		(NULL != pFile) ? pFile->GetBaseName().c_str() : "(null)",
		bSameLoaded ? 1 : 0);
}

void MediaPlaybackSession::ParkInMini(
	BackgroundMiniPlayer* pMini,
	AudioPlaybackDockBar* pDock)
{
	if (NULL == m_pPlayer)
	{
		return;
	}

	const bool bAudio = (EMediaKind::Audio == GetMediaKind());
	if (bAudio && (NULL == pDock))
	{
		LOGERR("MediaPlaybackSession::ParkInMini: audio dock missing");
		return;
	}
	if (!bAudio && (NULL == pMini))
	{
		LOGERR("MediaPlaybackSession::ParkInMini: video mini missing");
		return;
	}

	/* Continuous audio/video: do not PausePlayback and never Reparent. */
	HideBackgroundChrome();
	m_eMode = EPresentMode::Mini;

	if (bAudio)
	{
		m_pDock = pDock;
		m_pMini = NULL;

		pDock->PrepareChromeForFile(m_pPlayer->GetFile(), m_pPlayer->GetLastThumbnail());
		wxWindow* const pHost = pDock->GetPlayerHost();
		m_pAnchor = pHost;
		BindAnchorSize(pHost);

		m_pPlayer->SetCompactMode(false);
		m_pPlayer->SetDockMode(true);
		m_pPlayer->SetOnMaximize([pDock]() {
			if (NULL != pDock)
			{
				pDock->ExpandToFileDetails();
			}
		});

		pDock->ShowChrome();
		PlaceSurfaceOver(pHost);
		m_pSurface->Show(true);
		m_pPlayer->Show(true);
		m_pSurface->Layout();
		RaiseSurface();

		LOGDBG(
			"MediaPlaybackSession::ParkInMini audio-dock file=%s playing=%d (no reparent)",
			(NULL != m_pPlayer->GetFile()) ? m_pPlayer->GetFile()->GetBaseName().c_str() : "(null)",
			m_pPlayer->IsPlaying() ? 1 : 0);
	}
	else
	{
		m_pMini = pMini;
		m_pDock = NULL;

		pMini->PrepareChromeForFile(m_pPlayer->GetFile());
		wxWindow* const pHost = pMini->GetPlayerHost();
		m_pAnchor = pHost;
		BindAnchorSize(pHost);

		m_pPlayer->SetDockMode(false);
		m_pPlayer->SetCompactMode(true);
		m_pPlayer->SetOnMaximize([pMini]() {
			if (NULL != pMini)
			{
				pMini->ExpandToFileDetails();
			}
		});

		pMini->ShowChrome();
		PlaceSurfaceOver(pHost);
		m_pSurface->Show(true);
		m_pPlayer->Show(true);
		m_pSurface->Layout();
		pMini->BringOverlayToFront();
		RaiseSurface();

		LOGDBG(
			"MediaPlaybackSession::ParkInMini video-mini file=%s playing=%d (no reparent)",
			(NULL != m_pPlayer->GetFile()) ? m_pPlayer->GetFile()->GetBaseName().c_str() : "(null)",
			m_pPlayer->IsPlaying() ? 1 : 0);
	}
}

void MediaPlaybackSession::ReclaimToDetails(
	wxWindow* pAnchorHost,
	ActionCallback fnOnMaximize)
{
	if ((NULL == m_pPlayer) || (NULL == pAnchorHost))
	{
		return;
	}

	HideBackgroundChrome();

	m_pAnchor = pAnchorHost;
	m_eMode = EPresentMode::Details;
	BindAnchorSize(pAnchorHost);

	m_pPlayer->SetDockMode(false);
	m_pPlayer->SetCompactMode(false);
	m_pPlayer->SetOnMaximize(std::move(fnOnMaximize));

	pAnchorHost->Show(true);
	PlaceSurfaceOver(pAnchorHost);
	m_pSurface->Show(true);
	m_pPlayer->Show(true);
	m_pSurface->Layout();
	RaiseSurface();

	LOGDBG(
		"MediaPlaybackSession::ReclaimToDetails file=%s playing=%d (no reparent)",
		(NULL != m_pPlayer->GetFile()) ? m_pPlayer->GetFile()->GetBaseName().c_str() : "(null)",
		m_pPlayer->IsPlaying() ? 1 : 0);
}

void MediaPlaybackSession::Stop()
{
	UnbindAnchorSize();
	if (NULL != m_pPlayer)
	{
		m_pPlayer->ClearMedia();
		m_pPlayer->SetOnMaximize(MediaPlayerPanel::ActionCallback());
		m_pPlayer->SetDockMode(false);
		m_pPlayer->SetCompactMode(false);
	}
	HideBackgroundChrome();
	HideSurface();
	m_pAnchor = NULL;
	m_eMode = EPresentMode::None;
}

void MediaPlaybackSession::ClearIfPresentingInDetails()
{
	if (EPresentMode::Details != m_eMode)
	{
		return;
	}

	if (NULL != m_pPlayer)
	{
		m_pPlayer->ClearMedia();
	}
	UnbindAnchorSize();
	HideSurface();
	m_pAnchor = NULL;
	m_eMode = EPresentMode::None;
}
