#include "BackgroundMiniPlayer.h"

#include "FileDetailsView.h"
#include "Localization.h"
#include "MediaPlayerPanel.h"
#include "ThemeWidgets.h"
#include "UiIds.h"
#include "UiLayout.h"
#include "ViewLayout.h"
#include "ViewManager.h"
#include "logging/Logging.h"

#include <wx/button.h>
#include <wx/sizer.h>
#include <wx/stattext.h>
#include <wx/stopwatch.h>

#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif

namespace {

const int kMiniPlayerChromeBtnWidthPx = 28;

void EnsureVerticalHostSizer(wxWindow* pHost)
{
	if ((NULL == pHost) || (NULL != pHost->GetSizer()))
	{
		return;
	}
	pHost->SetSizer(new wxBoxSizer(wxVERTICAL));
}

} /* anonymous namespace */

BackgroundMiniPlayer::BackgroundMiniPlayer(wxWindow* pParent)
	: wxPanel(
		pParent,
		wxID_ANY,
		wxDefaultPosition,
		wxSize(UI_MINI_PLAYER_WIDTH_PX, UI_MINI_PLAYER_VIDEO_HEIGHT_PX)),
	  m_pOwner(pParent),
	  m_pChrome(NULL),
	  m_pTitle(NULL),
	  m_pExpandBtn(NULL),
	  m_pCloseBtn(NULL),
	  m_pPlayerHost(NULL),
	  m_pPlayer(NULL),
	  m_pFile(NULL),
	  m_bActive(false),
	  m_bDragging(false),
	  m_ptDragOffset(0, 0),
	  m_themeListenerId(0)
{
	Hide();
}

BackgroundMiniPlayer::~BackgroundMiniPlayer()
{
	if (0 != m_themeListenerId)
	{
		Theme::instance().RemoveThemeChangedListener(m_themeListenerId);
		m_themeListenerId = 0;
	}
	m_pPlayer = NULL;
}

void BackgroundMiniPlayer::FinishInit(IModelProvider* /*pModels*/)
{
	BuildWidgets();
	ApplyTheme();
	UpdateLabels();
	m_themeListenerId = Theme::instance().AddThemeChangedListener(
		[this]() { ApplyTheme(); });
}

void BackgroundMiniPlayer::BuildWidgets()
{
	m_pChrome = new wxPanel(this, wxID_ANY);
	m_pTitle = new wxStaticText(
		m_pChrome,
		wxID_ANY,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxST_ELLIPSIZE_END);
	m_pExpandBtn = new wxButton(
		m_pChrome,
		GUI_ID_MINI_PLAYER_EXPAND,
		wxT("[]"),
		wxDefaultPosition,
		wxSize(kMiniPlayerChromeBtnWidthPx, kMiniPlayerChromeBtnWidthPx));
	m_pCloseBtn = new wxButton(
		m_pChrome,
		GUI_ID_MINI_PLAYER_CLOSE,
		wxT("X"),
		wxDefaultPosition,
		wxSize(kMiniPlayerChromeBtnWidthPx, kMiniPlayerChromeBtnWidthPx));

	m_pExpandBtn->Bind(wxEVT_BUTTON, &BackgroundMiniPlayer::OnExpandClicked, this);
	m_pCloseBtn->Bind(wxEVT_BUTTON, &BackgroundMiniPlayer::OnCloseClicked, this);

	m_pChrome->Bind(wxEVT_LEFT_DOWN, &BackgroundMiniPlayer::OnTitleBarLeftDown, this);
	m_pChrome->Bind(wxEVT_LEFT_UP, &BackgroundMiniPlayer::OnTitleBarLeftUp, this);
	m_pChrome->Bind(wxEVT_MOTION, &BackgroundMiniPlayer::OnTitleBarMotion, this);
	m_pTitle->Bind(wxEVT_LEFT_DOWN, &BackgroundMiniPlayer::OnTitleBarLeftDown, this);
	m_pTitle->Bind(wxEVT_LEFT_UP, &BackgroundMiniPlayer::OnTitleBarLeftUp, this);
	m_pTitle->Bind(wxEVT_MOTION, &BackgroundMiniPlayer::OnTitleBarMotion, this);
	Bind(wxEVT_LEFT_UP, &BackgroundMiniPlayer::OnTitleBarLeftUp, this);
	Bind(wxEVT_MOTION, &BackgroundMiniPlayer::OnTitleBarMotion, this);

	wxBoxSizer* const pChromeSizer = new wxBoxSizer(wxHORIZONTAL);
	pChromeSizer->Add(m_pTitle, 1, wxALIGN_CENTER_VERTICAL | wxLEFT, UI_DETAIL_VIEW_MARGIN_PX);
	pChromeSizer->Add(m_pExpandBtn, 0, wxALIGN_CENTER_VERTICAL);
	pChromeSizer->Add(m_pCloseBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_LABEL_TIGHT_BOTTOM_PX);
	m_pChrome->SetSizer(pChromeSizer);
	m_pChrome->SetMinSize(wxSize(-1, UI_MINI_PLAYER_TITLE_BAR_H_PX));

	m_pPlayerHost = new wxPanel(this, wxID_ANY);
	EnsureVerticalHostSizer(m_pPlayerHost);

	wxBoxSizer* const pRoot = new wxBoxSizer(wxVERTICAL);
	pRoot->Add(m_pChrome, 0, wxEXPAND);
	pRoot->Add(m_pPlayerHost, 1, wxEXPAND);
	SetSizer(pRoot);

	if (NULL != m_pOwner)
	{
		m_pOwner->Bind(wxEVT_SIZE, &BackgroundMiniPlayer::OnOwnerSize, this);
	}
}

void BackgroundMiniPlayer::ApplyTheme()
{
	const Theme& theme = Theme::instance();
	SetBackgroundColour(theme.Get(ColorRole::PanelBg));
	SetForegroundColour(theme.Get(ColorRole::Text));
	if (NULL != m_pChrome)
	{
		m_pChrome->SetBackgroundColour(theme.Get(ColorRole::PanelBg));
	}
	if (NULL != m_pPlayerHost)
	{
		m_pPlayerHost->SetBackgroundColour(theme.Get(ColorRole::WindowBg));
	}
	ThemeWidgets::ApplyToDescendants(this, theme);
	Refresh(false);
}

void BackgroundMiniPlayer::UpdateLabels()
{
	if (NULL != m_pExpandBtn)
	{
		m_pExpandBtn->SetToolTip(
			Localization::instance().GetString(STRING_ID::STR_MINI_PLAYER_EXPAND_TOOLTIP));
	}
	if (NULL != m_pCloseBtn)
	{
		m_pCloseBtn->SetToolTip(
			Localization::instance().GetString(STRING_ID::STR_MINI_PLAYER_CLOSE_TOOLTIP));
	}

	wxString sTitle =
		Localization::instance().GetString(STRING_ID::STR_MINI_PLAYER_TITLE_FALLBACK);
	if (NULL != m_pFile)
	{
		sTitle = wxString::FromUTF8(m_pFile->GetBaseName().c_str());
	}
	if (NULL != m_pTitle)
	{
		m_pTitle->SetLabel(sTitle);
	}
}

void BackgroundMiniPlayer::EndDragCapture()
{
	wxWindow* const apCaptureWindows[] = { this, m_pChrome, m_pTitle };
	const size_t unCount =
		sizeof(apCaptureWindows) / sizeof(apCaptureWindows[0]);
	for (size_t i = 0; i < unCount; ++i)
	{
		wxWindow* const pWindow = apCaptureWindows[i];
		if ((NULL != pWindow) && pWindow->HasCapture())
		{
			pWindow->ReleaseMouse();
		}
	}
	m_bDragging = false;
}

void BackgroundMiniPlayer::SnapshotAndPausePlayback(
	MediaPlayerPanel* pPlayer,
	wxFileOffset& rnPos,
	bool& rbWasPlaying)
{
	rnPos = 0;
	rbWasPlaying = false;
	if (NULL == pPlayer)
	{
		return;
	}

	rnPos = pPlayer->Tell();
	rbWasPlaying = pPlayer->IsPlaying();
	/* ActiveMovie/DirectShow can hang on Reparent while still Running.
	   Pause first; restore after the new host is shown and laid out. */
	if (rbWasPlaying)
	{
		pPlayer->PausePlayback();
	}
}

void BackgroundMiniPlayer::ScheduleRestorePlayback(
	MediaPlayerPanel* pPlayer,
	wxFileOffset nPos,
	bool bWasPlaying)
{
	if (NULL == pPlayer)
	{
		return;
	}

	pPlayer->CallAfter([pPlayer, nPos, bWasPlaying]() {
		pPlayer->RestorePlayback(nPos, bWasPlaying);
	});
}

void BackgroundMiniPlayer::DetachPlayerFromCurrentParent(MediaPlayerPanel* pPlayer)
{
	if (NULL == pPlayer)
	{
		return;
	}

	wxWindow* const pOldParent = pPlayer->GetParent();
	if ((NULL != pOldParent) && (NULL != pOldParent->GetSizer()))
	{
		pOldParent->GetSizer()->Detach(pPlayer);
		pOldParent->Layout();
	}
}

void BackgroundMiniPlayer::AttachPlayerToHost(MediaPlayerPanel* pPlayer, wxWindow* pHost)
{
	if ((NULL == pPlayer) || (NULL == pHost))
	{
		return;
	}

	EnsureVerticalHostSizer(pHost);
	DetachPlayerFromCurrentParent(pPlayer);
	pPlayer->Reparent(pHost);
	pHost->GetSizer()->Add(pPlayer, 1, wxEXPAND);
	if (pHost->IsShown())
	{
		pHost->Layout();
	}
}

void BackgroundMiniPlayer::TakePlayer(MediaPlayerPanel* pPlayer)
{
	if ((NULL == pPlayer) || (NULL == m_pPlayerHost))
	{
		return;
	}

	EndDragCapture();

	wxFileOffset nPos = 0;
	bool bWasPlaying = false;
	SnapshotAndPausePlayback(pPlayer, nPos, bWasPlaying);

	AttachPlayerToHost(pPlayer, m_pPlayerHost);
	m_pPlayer = pPlayer;
	m_pFile = pPlayer->GetFile();

	pPlayer->SetCompactMode(true);
	pPlayer->SetOnMaximize([this]() {
		ExpandToFileDetails();
	});

	UpdateLabels();
	SyncSizeForMedia();
	PositionInOwnerCorner();
	m_bActive = true;
	BringOverlayToFront();
	Layout();

	const wxPoint pt = GetPosition();
	const wxSize sz = GetSize();
	LOGDBG(
		"BackgroundMiniPlayer::TakePlayer active=%d client=%d,%d size=%dx%d file=%s",
		m_bActive ? 1 : 0,
		pt.x,
		pt.y,
		sz.x,
		sz.y,
		(NULL != m_pFile) ? m_pFile->GetBaseName().c_str() : "(null)");

	ScheduleRestorePlayback(pPlayer, nPos, bWasPlaying);
	/* Content views often Show/Raise after dismiss — re-assert Z-order next tick. */
	CallAfter([this]() {
		if (m_bActive)
		{
			BringOverlayToFront();
		}
	});
}

void BackgroundMiniPlayer::BringOverlayToFront()
{
	if (!m_bActive)
	{
		return;
	}

	Show(true);
	Raise();
#ifdef __WXMSW__
	const WXHWND hWnd = GetHWND();
	if (NULL != hWnd)
	{
		HWND const hNative = reinterpret_cast<HWND>(hWnd);
		/* Without WS_CLIPSIBLINGS, full-client sibling views repaint over this
		   overlay even when it is topmost in Z-order. */
		const LONG nStyle = ::GetWindowLong(hNative, GWL_STYLE);
		if (0 == (nStyle & WS_CLIPSIBLINGS))
		{
			::SetWindowLong(hNative, GWL_STYLE, nStyle | WS_CLIPSIBLINGS);
		}
		::SetWindowPos(
			hNative,
			HWND_TOP,
			0,
			0,
			0,
			0,
			SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_FRAMECHANGED);
		::InvalidateRect(hNative, NULL, TRUE);
		::UpdateWindow(hNative);
	}
#endif
}

void BackgroundMiniPlayer::ReturnPlayerTo(wxWindow* pHost)
{
	EndDragCapture();

	if ((NULL == m_pPlayer) || (NULL == pHost))
	{
		m_bActive = false;
		Hide();
		return;
	}

	wxStopWatch reclaimWatch;
	MediaPlayerPanel* const pPlayer = m_pPlayer;
	wxFileOffset nPos = 0;
	bool bWasPlaying = false;
	SnapshotAndPausePlayback(pPlayer, nPos, bWasPlaying);
	const long nAfterPauseMs = reclaimWatch.Time();

	/* Compact/layout only after reparent into the (preferably shown) host.
	   Both hosts are now under the same top-level frame, so ActiveMovie is not
	   moved across top-level HWNDs (the previous floating tool-window path). */
	AttachPlayerToHost(pPlayer, pHost);
	const long nAfterReparentMs = reclaimWatch.Time();
	pPlayer->SetCompactMode(false);
	pHost->Layout();
	const long nAfterLayoutMs = reclaimWatch.Time();

	m_pPlayer = NULL;
	m_pFile = NULL;
	m_bActive = false;
	Hide();

	ScheduleRestorePlayback(pPlayer, nPos, bWasPlaying);
	LOGDBG(
		"BackgroundMiniPlayer::ReturnPlayerTo hostShown=%d pauseMs=%ld reparentMs=%ld layoutMs=%ld totalMs=%ld",
		pHost->IsShown() ? 1 : 0,
		nAfterPauseMs,
		nAfterReparentMs,
		nAfterLayoutMs,
		reclaimWatch.Time());
}

void BackgroundMiniPlayer::CloseAndReturnPlayerTo(wxWindow* pHost)
{
	EndDragCapture();

	if (NULL != m_pPlayer)
	{
		m_pPlayer->ClearMedia();
		m_pPlayer->SetOnMaximize(MediaPlayerPanel::ActionCallback());
	}

	if ((NULL != m_pPlayer) && (NULL != pHost))
	{
		AttachPlayerToHost(m_pPlayer, pHost);
		m_pPlayer->SetCompactMode(false);
	}
	else if (NULL != m_pPlayer)
	{
		m_pPlayer->SetCompactMode(false);
	}

	m_pPlayer = NULL;
	m_pFile = NULL;
	m_bActive = false;
	Hide();
}

void BackgroundMiniPlayer::SyncSizeForMedia()
{
	int nHeight = UI_MINI_PLAYER_AUDIO_HEIGHT_PX;
	if ((NULL != m_pPlayer) && (EMediaKind::Video == m_pPlayer->GetMediaKind()))
	{
		nHeight = UI_MINI_PLAYER_VIDEO_HEIGHT_PX;
	}
	SetSize(wxSize(UI_MINI_PLAYER_WIDTH_PX, nHeight));
}

void BackgroundMiniPlayer::PositionInOwnerCorner()
{
	if (NULL == m_pOwner)
	{
		return;
	}

	const wxSize ownerClient = m_pOwner->GetClientSize();
	const wxSize miniSize = GetSize();
	int nX = ownerClient.x - miniSize.x - UI_MINI_PLAYER_MARGIN_PX;
	int nY = ownerClient.y - miniSize.y - UI_MINI_PLAYER_MARGIN_PX;
	if (nX < UI_MINI_PLAYER_MARGIN_PX)
	{
		nX = UI_MINI_PLAYER_MARGIN_PX;
	}
	if (nY < UI_MINI_PLAYER_MARGIN_PX)
	{
		nY = UI_MINI_PLAYER_MARGIN_PX;
	}
	SetPosition(wxPoint(nX, nY));
}

void BackgroundMiniPlayer::ClampToOwnerClient()
{
	if (NULL == m_pOwner)
	{
		return;
	}

	const wxSize ownerClient = m_pOwner->GetClientSize();
	const wxSize miniSize = GetSize();
	wxPoint pt = GetPosition();
	const int nMaxX = ownerClient.x - miniSize.x - UI_MINI_PLAYER_MARGIN_PX;
	const int nMaxY = ownerClient.y - miniSize.y - UI_MINI_PLAYER_MARGIN_PX;
	if (pt.x < UI_MINI_PLAYER_MARGIN_PX)
	{
		pt.x = UI_MINI_PLAYER_MARGIN_PX;
	}
	else if ((nMaxX > UI_MINI_PLAYER_MARGIN_PX) && (pt.x > nMaxX))
	{
		pt.x = nMaxX;
	}
	if (pt.y < UI_MINI_PLAYER_MARGIN_PX)
	{
		pt.y = UI_MINI_PLAYER_MARGIN_PX;
	}
	else if ((nMaxY > UI_MINI_PLAYER_MARGIN_PX) && (pt.y > nMaxY))
	{
		pt.y = nMaxY;
	}
	SetPosition(pt);
}

void BackgroundMiniPlayer::OnOwnerSize(wxSizeEvent& rEvent)
{
	if (m_bActive)
	{
		/* Keep anchored to the bottom-right of the main frame client area. */
		PositionInOwnerCorner();
	}
	rEvent.Skip();
}

void BackgroundMiniPlayer::OnCloseClicked(wxCommandEvent& /*rEvent*/)
{
	FileDetailsView* pDetails = NULL;
	ViewLayout* const pLayout = ViewManager::instance().GetLayout();
	if (NULL != pLayout)
	{
		pDetails = pLayout->GetFileDetailsView();
	}

	wxWindow* pHost = NULL;
	if (NULL != pDetails)
	{
		pHost = pDetails->GetMediaPlayerHost();
	}
	CloseAndReturnPlayerTo(pHost);
	if (NULL != pDetails)
	{
		pDetails->OnMiniPlayerClosed();
	}
}

void BackgroundMiniPlayer::OnExpandClicked(wxCommandEvent& /*rEvent*/)
{
	ExpandToFileDetails();
}

void BackgroundMiniPlayer::ExpandToFileDetails()
{
	if (NULL == m_pFile)
	{
		return;
	}

	FileDetailsArgs args;
	args.pFile = m_pFile;
	ViewManager::instance().RequestView(AppView::FileDetails, &args);
}

void BackgroundMiniPlayer::OnTitleBarLeftDown(wxMouseEvent& rEvent)
{
	EndDragCapture();
	m_bDragging = true;
	wxWindow* const pSrc = dynamic_cast<wxWindow*>(rEvent.GetEventObject());
	wxWindow* const pCaptureTarget =
		(NULL != pSrc) ? pSrc : static_cast<wxWindow*>(this);
	if (NULL != pSrc)
	{
		m_ptDragOffset = ScreenToClient(pSrc->ClientToScreen(rEvent.GetPosition()));
	}
	else
	{
		m_ptDragOffset = rEvent.GetPosition();
	}
	pCaptureTarget->CaptureMouse();
}

void BackgroundMiniPlayer::OnTitleBarLeftUp(wxMouseEvent& /*rEvent*/)
{
	EndDragCapture();
}

void BackgroundMiniPlayer::OnTitleBarMotion(wxMouseEvent& rEvent)
{
	if (!m_bDragging || !rEvent.Dragging() || !rEvent.LeftIsDown() || (NULL == m_pOwner))
	{
		return;
	}

	const wxPoint ptScreen = wxGetMousePosition();
	const wxPoint ptOwnerClient = m_pOwner->ScreenToClient(ptScreen);
	SetPosition(wxPoint(
		ptOwnerClient.x - m_ptDragOffset.x,
		ptOwnerClient.y - m_ptDragOffset.y));
	ClampToOwnerClient();
}
