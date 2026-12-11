#include "BackgroundMiniPlayer.h"

#include "FileDetailsView.h"
#include "Localization.h"
#include "Media/MediaFileType.h"
#include "MediaPlaybackSession.h"
#include "ThemeWidgets.h"
#include "UiIds.h"
#include "UiLayout.h"
#include "ViewLayout.h"
#include "ViewManager.h"
#include "logging/Logging.h"

#include <wx/button.h>
#include <wx/sizer.h>
#include <wx/stattext.h>

#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif

namespace {

const int kMiniPlayerChromeBtnWidthPx = 28;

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
	  m_pSession(NULL),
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
	m_pSession = NULL;
}

void BackgroundMiniPlayer::FinishInit(IModelProvider* /*pModels*/)
{
	BuildWidgets();
	ApplyTheme();
	UpdateLabels();
	m_themeListenerId = Theme::instance().AddThemeChangedListener(
		[this]() { ApplyTheme(); });
}

void BackgroundMiniPlayer::SetSession(MediaPlaybackSession* pSession)
{
	m_pSession = pSession;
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
	m_pPlayerHost->SetSizer(new wxBoxSizer(wxVERTICAL));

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

void BackgroundMiniPlayer::NotifySessionMoved()
{
	if ((NULL != m_pSession) && m_bActive)
	{
		m_pSession->SyncSurfaceToCurrentAnchor();
	}
}

void BackgroundMiniPlayer::PrepareChromeForFile(PFile pFile)
{
	m_pFile = pFile;
	UpdateLabels();
	SyncSizeForMedia();
	PositionInOwnerCorner();
}

void BackgroundMiniPlayer::ShowChrome()
{
	EndDragCapture();
	m_bActive = true;
	SyncSizeForMedia();
	PositionInOwnerCorner();
	BringOverlayToFront();
	Layout();
	NotifySessionMoved();

	const wxPoint pt = GetPosition();
	const wxSize sz = GetSize();
	LOGDBG(
		"BackgroundMiniPlayer::ShowChrome active=%d client=%d,%d size=%dx%d file=%s",
		m_bActive ? 1 : 0,
		pt.x,
		pt.y,
		sz.x,
		sz.y,
		(NULL != m_pFile) ? m_pFile->GetBaseName().c_str() : "(null)");

	CallAfter([this]() {
		if (m_bActive)
		{
			BringOverlayToFront();
			NotifySessionMoved();
		}
	});
}

void BackgroundMiniPlayer::HideChrome()
{
	EndDragCapture();
	m_bActive = false;
	m_pFile = NULL;
	Hide();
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
	NotifySessionMoved();
}

void BackgroundMiniPlayer::SyncSizeForMedia()
{
	int nHeight = UI_MINI_PLAYER_AUDIO_HEIGHT_PX;
	if ((NULL != m_pSession)
		&& (EMediaKind::Video == m_pSession->GetMediaKind()))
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
		PositionInOwnerCorner();
		NotifySessionMoved();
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

	if (NULL != m_pSession)
	{
		m_pSession->Stop();
	}
	else
	{
		HideChrome();
	}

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
	NotifySessionMoved();
}
