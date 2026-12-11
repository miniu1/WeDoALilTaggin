#include "MediaPlayerPanel.h"

#include "ImageLayout.h"
#include "MediaPlaceholderPainter.h"
#include "Theme.h"
#include "ThemeWidgets.h"
#include "UiLayout.h"
#include "logging/Logging.h"

#include <wx/button.h>
#include <wx/dcmemory.h>
#include <wx/mediactrl.h>
#include <wx/panel.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/statbmp.h>
#include <wx/stattext.h>
#include <wx/utils.h>

namespace {

const int kAudioCoverMinHeightPx = 120;
const int kMediaControlsReservePx = 48;
const int kMaximizeButtonWidthPx = 28;
const wxFileOffset kMsPerSecond = 1000;
const wxFileOffset kSecondsPerMinute = 60;
const wxChar* const kEnvAutoplayMiniPlayer = wxT("TAGGIN_MEDIA_AUTOPLAY");

wxImage MakeCoverImage(const CThumbnail& rThumbnail, EMediaKind eKind, int nWidth, int nHeight)
{
	wxImage Cover;
	if (rThumbnail.Image.IsOk() && rThumbnail.Image.GetWidth() > 0 && rThumbnail.Image.GetHeight() > 0)
	{
		Cover = rThumbnail.Image.Copy();
	}
	else if (nWidth > 0 && nHeight > 0)
	{
		wxBitmap PlaceholderBmp(nWidth, nHeight);
		wxMemoryDC Dc;
		Dc.SelectObject(PlaceholderBmp);
		Dc.SetBackground(wxBrush(Theme::instance().Get(ColorRole::WindowBg)));
		Dc.Clear();
		MediaPlaceholderPainter::Paint(
			Dc,
			wxRect(0, 0, nWidth, nHeight),
			eKind,
			Theme::instance().Get(ColorRole::Text),
			wxEmptyString);
		Dc.SelectObject(wxNullBitmap);
		Cover = PlaceholderBmp.ConvertToImage();
	}
	return Cover;
}

} /* anonymous namespace */

MediaPlayerPanel::MediaPlayerPanel(wxWindow* pParent)
	: BaseView(pParent, AppView::None),
	  m_pMediaCtrl(NULL),
	  m_pCoverBitmap(NULL),
	  m_pMaximizeBtn(NULL),
	  m_pScrubberBar(NULL),
	  m_pTimeCurrent(NULL),
	  m_pSeekSlider(NULL),
	  m_pTimeDuration(NULL),
	  m_pFile(NULL),
	  m_eMediaKind(EMediaKind::Unknown),
	  m_bLoaded(false),
	  m_bCompactMode(false),
	  m_bDockMode(false),
	  m_bScrubbing(false),
	  m_LastThumbnail()
{
}

MediaPlayerPanel::~MediaPlayerPanel()
{
	m_scrubberTimer.Stop();
	ClearMedia();
}

void MediaPlayerPanel::BuildWidgets()
{
	m_pCoverBitmap = new wxStaticBitmap(this, wxID_ANY, wxNullBitmap);
	m_pCoverBitmap->Hide();

	m_pMediaCtrl = new wxMediaCtrl();
	const bool bCreated = m_pMediaCtrl->Create(
		this,
		wxID_ANY,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		0,
		wxMEDIABACKEND_DIRECTSHOW);
	if (!bCreated)
	{
		LOGERR("MediaPlayerPanel: DirectShow backend failed; trying default backend");
		m_pMediaCtrl->Create(
			this,
			wxID_ANY,
			wxEmptyString,
			wxDefaultPosition,
			wxDefaultSize);
	}

	m_pMediaCtrl->ShowPlayerControls(wxMEDIACTRLPLAYERCONTROLS_DEFAULT);
	m_pMediaCtrl->Bind(wxEVT_MEDIA_LOADED, &MediaPlayerPanel::OnMediaLoaded, this);
	m_pMediaCtrl->Bind(wxEVT_MEDIA_FINISHED, &MediaPlayerPanel::OnMediaFinished, this);

	m_pMaximizeBtn = new wxButton(
		this,
		wxID_ANY,
		wxT("[]"),
		wxDefaultPosition,
		wxSize(kMaximizeButtonWidthPx, kMaximizeButtonWidthPx));
	m_pMaximizeBtn->SetToolTip(wxT("Expand"));
	m_pMaximizeBtn->Bind(wxEVT_BUTTON, &MediaPlayerPanel::OnMaximizeClicked, this);
	m_pMaximizeBtn->Hide();

	m_pScrubberBar = new wxPanel(this, wxID_ANY);
	m_pTimeCurrent = new wxStaticText(
		m_pScrubberBar,
		wxID_ANY,
		wxT("0:00"),
		wxDefaultPosition,
		wxSize(UI_MEDIA_TIME_LABEL_MIN_WIDTH_PX, -1),
		wxALIGN_RIGHT | wxST_NO_AUTORESIZE);
	m_pSeekSlider = new wxSlider(
		m_pScrubberBar,
		wxID_ANY,
		0,
		0,
		UI_MEDIA_SCRUBBER_RANGE_MAX,
		wxDefaultPosition,
		wxDefaultSize,
		wxSL_HORIZONTAL);
	m_pTimeDuration = new wxStaticText(
		m_pScrubberBar,
		wxID_ANY,
		wxT("0:00"),
		wxDefaultPosition,
		wxSize(UI_MEDIA_TIME_LABEL_MIN_WIDTH_PX, -1),
		wxALIGN_LEFT | wxST_NO_AUTORESIZE);

	m_pSeekSlider->Bind(wxEVT_SCROLL_THUMBTRACK, &MediaPlayerPanel::OnScrubberChanging, this);
	m_pSeekSlider->Bind(wxEVT_SCROLL_CHANGED, &MediaPlayerPanel::OnScrubberChanged, this);
	m_pSeekSlider->Bind(wxEVT_SCROLL_THUMBRELEASE, &MediaPlayerPanel::OnScrubberChanged, this);
	m_scrubberTimer.SetOwner(this);
	Bind(wxEVT_TIMER, &MediaPlayerPanel::OnScrubberTimer, this, m_scrubberTimer.GetId());

	wxBoxSizer* const pScrubSizer = new wxBoxSizer(wxHORIZONTAL);
	pScrubSizer->Add(m_pTimeCurrent, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_LABEL_TIGHT_BOTTOM_PX);
	/* Horizontal box sizer: proportion expands width; do not combine with
	   wxEXPAND + vertical align (wx asserts). */
	pScrubSizer->Add(m_pSeekSlider, 1, wxALIGN_CENTER_VERTICAL);
	pScrubSizer->Add(m_pTimeDuration, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, UI_LABEL_TIGHT_BOTTOM_PX);
	m_pScrubberBar->SetSizer(pScrubSizer);
	m_pScrubberBar->SetMinSize(wxSize(-1, UI_MEDIA_SCRUBBER_HEIGHT_PX));

	wxBoxSizer* const pTopBar = new wxBoxSizer(wxHORIZONTAL);
	pTopBar->AddStretchSpacer(1);
	pTopBar->Add(m_pMaximizeBtn, 0, wxALIGN_TOP);

	wxBoxSizer* const pSizer = new wxBoxSizer(wxVERTICAL);
	pSizer->Add(pTopBar, 0, wxEXPAND);
	pSizer->Add(m_pCoverBitmap, 1, wxEXPAND | wxALL, UI_DETAIL_VIEW_MARGIN_PX);
	pSizer->Add(m_pMediaCtrl, 1, wxEXPAND | wxALL, UI_DETAIL_VIEW_MARGIN_PX);
	pSizer->Add(m_pScrubberBar, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, UI_DETAIL_VIEW_MARGIN_PX);
	SetSizer(pSizer);
}

void MediaPlayerPanel::ApplyTheme()
{
	const Theme& theme = Theme::instance();
	SetBackgroundColour(theme.Get(ColorRole::WindowBg));
	SetForegroundColour(theme.Get(ColorRole::Text));
	ThemeWidgets::ApplyToDescendants(this, theme);
	Refresh(false);
}

void MediaPlayerPanel::SetOnMaximize(ActionCallback fn)
{
	m_fnOnMaximize = std::move(fn);
	if (NULL != m_pMaximizeBtn)
	{
		const bool bShowMaximize =
			static_cast<bool>(m_fnOnMaximize) && !m_bDockMode;
		m_pMaximizeBtn->Show(bShowMaximize);
		if (m_bCompactMode)
		{
			m_pMaximizeBtn->SetToolTip(
				wxT("Back to details"));
		}
		else
		{
			m_pMaximizeBtn->SetToolTip(wxT("Expand"));
		}
	}
}

bool MediaPlayerPanel::IsPlaying() const
{
	bool bPlaying = false;
	if ((NULL != m_pMediaCtrl) && m_bLoaded)
	{
		bPlaying = (wxMEDIASTATE_PLAYING == m_pMediaCtrl->GetState());
	}
	return bPlaying;
}

bool MediaPlayerPanel::IsPaused() const
{
	bool bPaused = false;
	if ((NULL != m_pMediaCtrl) && m_bLoaded)
	{
		bPaused = (wxMEDIASTATE_PAUSED == m_pMediaCtrl->GetState());
	}
	return bPaused;
}

bool MediaPlayerPanel::ShouldPersistInBackground() const
{
	bool bPersist = false;
	if ((NULL != m_pMediaCtrl) && m_bLoaded)
	{
		const wxMediaState eState = m_pMediaCtrl->GetState();
		bPersist =
			(wxMEDIASTATE_PLAYING == eState)
			|| (wxMEDIASTATE_PAUSED == eState);
		/* Agent/test hook: keep mini player even if autoplay did not start. */
		if (!bPersist)
		{
			wxString sAuto;
			if (wxGetEnv(kEnvAutoplayMiniPlayer, &sAuto) && (sAuto == wxT("1")))
			{
				bPersist = true;
			}
		}
	}
	return bPersist;
}

wxFileOffset MediaPlayerPanel::Tell() const
{
	wxFileOffset nPos = 0;
	if ((NULL != m_pMediaCtrl) && m_bLoaded)
	{
		nPos = m_pMediaCtrl->Tell();
	}
	return nPos;
}

wxFileOffset MediaPlayerPanel::Length() const
{
	wxFileOffset nLen = 0;
	if ((NULL != m_pMediaCtrl) && m_bLoaded)
	{
		nLen = m_pMediaCtrl->Length();
	}
	return nLen;
}

void MediaPlayerPanel::PausePlayback()
{
	if ((NULL == m_pMediaCtrl) || !m_bLoaded)
	{
		return;
	}

	if (wxMEDIASTATE_PLAYING == m_pMediaCtrl->GetState())
	{
		m_pMediaCtrl->Pause();
	}
}

void MediaPlayerPanel::RestorePlayback(wxFileOffset nPos, bool bPlay)
{
	if ((NULL == m_pMediaCtrl) || !m_bLoaded)
	{
		return;
	}

	if (nPos > 0)
	{
		m_pMediaCtrl->Seek(nPos);
	}
	if (bPlay && (wxMEDIASTATE_PLAYING != m_pMediaCtrl->GetState()))
	{
		m_pMediaCtrl->Play();
	}
	UpdateScrubberFromMedia();
}

void MediaPlayerPanel::SetCompactMode(bool bCompact)
{
	m_bCompactMode = bCompact;
	if (m_bCompactMode)
	{
		m_bDockMode = false;
	}
	SyncLayoutForKind();
	if (m_bCompactMode && (EMediaKind::Audio == m_eMediaKind))
	{
		UpdateCoverArt(m_LastThumbnail);
	}
	if (NULL != m_pMaximizeBtn)
	{
		if (m_bCompactMode)
		{
			m_pMaximizeBtn->SetToolTip(wxT("Back to details"));
		}
		else
		{
			m_pMaximizeBtn->SetToolTip(wxT("Expand"));
		}
	}
}

void MediaPlayerPanel::SetDockMode(bool bDock)
{
	m_bDockMode = bDock;
	if (m_bDockMode)
	{
		m_bCompactMode = false;
	}
	SyncLayoutForKind();
}

double MediaPlayerPanel::GetVolume() const
{
	double dVolume = 1.0;
	if (NULL != m_pMediaCtrl)
	{
		dVolume = m_pMediaCtrl->GetVolume();
	}
	return dVolume;
}

void MediaPlayerPanel::SetVolume(double dVolume)
{
	if (NULL == m_pMediaCtrl)
	{
		return;
	}

	if (dVolume < 0.0)
	{
		dVolume = 0.0;
	}
	else if (dVolume > 1.0)
	{
		dVolume = 1.0;
	}
	m_pMediaCtrl->SetVolume(dVolume);
}

void MediaPlayerPanel::SyncLayoutForKind()
{
	if ((NULL == m_pCoverBitmap) || (NULL == m_pMediaCtrl) || (NULL == GetSizer()))
	{
		return;
	}

	wxSizerItem* const pCoverItem = GetSizer()->GetItem(m_pCoverBitmap);
	wxSizerItem* const pMediaItem = GetSizer()->GetItem(m_pMediaCtrl);
	wxSizerItem* const pScrubItem =
		(NULL != m_pScrubberBar) ? GetSizer()->GetItem(m_pScrubberBar) : NULL;

	if (m_bDockMode)
	{
		m_pCoverBitmap->Hide();
		if (NULL != m_pMaximizeBtn)
		{
			m_pMaximizeBtn->Hide();
		}
		if ((NULL != pCoverItem) && (NULL != pMediaItem))
		{
			pCoverItem->SetProportion(0);
			pMediaItem->SetProportion(0);
			m_pMediaCtrl->SetMinSize(wxSize(-1, UI_AUDIO_DOCK_MEDIA_CTRL_H_PX));
		}
		if (NULL != pScrubItem)
		{
			pScrubItem->SetFlag(wxEXPAND | wxLEFT | wxRIGHT | wxTOP);
			pScrubItem->SetBorder(UI_LABEL_TIGHT_BOTTOM_PX);
		}
		Layout();
		return;
	}

	const bool bAudio = (EMediaKind::Audio == m_eMediaKind);
	m_pCoverBitmap->Show(bAudio);
	if ((NULL != m_pMaximizeBtn) && static_cast<bool>(m_fnOnMaximize))
	{
		m_pMaximizeBtn->Show(true);
	}

	if ((NULL != pCoverItem) && (NULL != pMediaItem))
	{
		if (bAudio)
		{
			pCoverItem->SetProportion(1);
			pMediaItem->SetProportion(0);
			m_pMediaCtrl->SetMinSize(wxSize(-1, kMediaControlsReservePx));
		}
		else
		{
			pCoverItem->SetProportion(0);
			pMediaItem->SetProportion(1);
			m_pMediaCtrl->SetMinSize(wxSize(-1, -1));
		}
	}
	if (NULL != pScrubItem)
	{
		pScrubItem->SetFlag(wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM);
		pScrubItem->SetBorder(UI_DETAIL_VIEW_MARGIN_PX);
	}

	Layout();
}

void MediaPlayerPanel::UpdateCoverArt(const CThumbnail& rThumbnail)
{
	if (NULL == m_pCoverBitmap)
	{
		return;
	}

	if (EMediaKind::Audio != m_eMediaKind)
	{
		m_pCoverBitmap->SetBitmap(wxNullBitmap);
		return;
	}

	wxSize CoverSize = m_pCoverBitmap->GetClientSize();
	if (CoverSize.x < 1 || CoverSize.y < 1)
	{
		CoverSize = wxSize(kAudioCoverMinHeightPx, kAudioCoverMinHeightPx);
	}

	wxImage Cover = MakeCoverImage(
		rThumbnail,
		m_eMediaKind,
		CoverSize.x,
		CoverSize.y);
	if (Cover.IsOk())
	{
		const ImageLayout::ScaledImageLayout Layout = ImageLayout::ComputeScaledImageLayout(
			CoverSize.x,
			CoverSize.y,
			Cover.GetWidth(),
			Cover.GetHeight());
		if (Layout.nDrawW > 0 && Layout.nDrawH > 0)
		{
			Cover = Cover.Scale(Layout.nDrawW, Layout.nDrawH, wxIMAGE_QUALITY_HIGH);
		}
		m_pCoverBitmap->SetBitmap(wxBitmap(Cover));
	}
	else
	{
		m_pCoverBitmap->SetBitmap(wxNullBitmap);
	}
}

wxString MediaPlayerPanel::FormatTimeMs(wxFileOffset nMs) const
{
	if (nMs < 0)
	{
		nMs = 0;
	}
	const wxFileOffset nTotalSeconds = nMs / kMsPerSecond;
	const wxFileOffset nMinutes = nTotalSeconds / kSecondsPerMinute;
	const wxFileOffset nSeconds = nTotalSeconds % kSecondsPerMinute;
	return wxString::Format(wxT("%lld:%02lld"),
		static_cast<long long>(nMinutes),
		static_cast<long long>(nSeconds));
}

void MediaPlayerPanel::UpdateScrubberFromMedia()
{
	if (m_bScrubbing
		|| (NULL == m_pSeekSlider)
		|| (NULL == m_pTimeCurrent)
		|| (NULL == m_pTimeDuration))
	{
		return;
	}

	const wxFileOffset nLen = Length();
	const wxFileOffset nPos = Tell();
	m_pTimeDuration->SetLabel(FormatTimeMs(nLen));
	m_pTimeCurrent->SetLabel(FormatTimeMs(nPos));

	int nValue = 0;
	if (nLen > 0)
	{
		nValue = static_cast<int>(
			(nPos * static_cast<wxFileOffset>(UI_MEDIA_SCRUBBER_RANGE_MAX)) / nLen);
		if (nValue < 0)
		{
			nValue = 0;
		}
		else if (nValue > UI_MEDIA_SCRUBBER_RANGE_MAX)
		{
			nValue = UI_MEDIA_SCRUBBER_RANGE_MAX;
		}
	}
	m_pSeekSlider->SetValue(nValue);
}

void MediaPlayerPanel::SeekFromScrubber()
{
	if ((NULL == m_pMediaCtrl) || !m_bLoaded || (NULL == m_pSeekSlider))
	{
		return;
	}

	const wxFileOffset nLen = Length();
	if (nLen <= 0)
	{
		return;
	}

	const int nValue = m_pSeekSlider->GetValue();
	const wxFileOffset nPos =
		(static_cast<wxFileOffset>(nValue) * nLen)
		/ static_cast<wxFileOffset>(UI_MEDIA_SCRUBBER_RANGE_MAX);
	m_pMediaCtrl->Seek(nPos);
	if (NULL != m_pTimeCurrent)
	{
		m_pTimeCurrent->SetLabel(FormatTimeMs(nPos));
	}
}

void MediaPlayerPanel::SetMedia(PFile pFile, const CThumbnail& rThumbnail)
{
	ClearMedia();

	m_pFile = pFile;
	m_LastThumbnail = rThumbnail;
	m_eMediaKind = EMediaKind::Unknown;
	if (NULL == pFile)
	{
		SyncLayoutForKind();
		return;
	}

	m_eMediaKind = pFile->GetMediaKind();
	SyncLayoutForKind();
	UpdateCoverArt(rThumbnail);

	if (NULL == m_pMediaCtrl)
	{
		return;
	}

	const wxString sPath = wxString::FromUTF8(pFile->GetFilePath().c_str());
	m_bLoaded = m_pMediaCtrl->Load(sPath);
	if (!m_bLoaded)
	{
		LOGERR(
			"MediaPlayerPanel: failed to load %s",
			pFile->GetFilePath().c_str());
	}
	else
	{
		m_scrubberTimer.Start(UI_MEDIA_SCRUBBER_TIMER_MS);
		UpdateScrubberFromMedia();
	}
}

void MediaPlayerPanel::ClearMedia()
{
	m_scrubberTimer.Stop();
	m_bScrubbing = false;
	m_bLoaded = false;
	if (NULL != m_pMediaCtrl)
	{
		if (wxMEDIASTATE_STOPPED != m_pMediaCtrl->GetState())
		{
			m_pMediaCtrl->Stop();
		}
	}
	m_pFile = NULL;
	m_eMediaKind = EMediaKind::Unknown;
	if (NULL != m_pCoverBitmap)
	{
		m_pCoverBitmap->SetBitmap(wxNullBitmap);
		m_pCoverBitmap->Hide();
	}
	if (NULL != m_pSeekSlider)
	{
		m_pSeekSlider->SetValue(0);
	}
	if (NULL != m_pTimeCurrent)
	{
		m_pTimeCurrent->SetLabel(wxT("0:00"));
	}
	if (NULL != m_pTimeDuration)
	{
		m_pTimeDuration->SetLabel(wxT("0:00"));
	}
}

void MediaPlayerPanel::OnMaximizeClicked(wxCommandEvent& /*rEvent*/)
{
	if (m_fnOnMaximize)
	{
		m_fnOnMaximize();
	}
}

void MediaPlayerPanel::OnMediaLoaded(wxMediaEvent& /*rEvent*/)
{
	m_bLoaded = true;
	UpdateScrubberFromMedia();
	if (!m_scrubberTimer.IsRunning())
	{
		m_scrubberTimer.Start(UI_MEDIA_SCRUBBER_TIMER_MS);
	}
	/* Optional test/agent hook: auto-start so background mini-player flows
	   can be exercised without clicking native DirectShow chrome. */
	wxString sAuto;
	if ((NULL != m_pMediaCtrl)
		&& wxGetEnv(kEnvAutoplayMiniPlayer, &sAuto)
		&& (sAuto == wxT("1")))
	{
		m_pMediaCtrl->Play();
	}
}

void MediaPlayerPanel::OnMediaFinished(wxMediaEvent& /*rEvent*/)
{
	if (NULL != m_pMediaCtrl)
	{
		m_pMediaCtrl->Seek(0);
	}
	UpdateScrubberFromMedia();
}

void MediaPlayerPanel::OnScrubberChanging(wxCommandEvent& /*rEvent*/)
{
	m_bScrubbing = true;
	if (NULL != m_pSeekSlider && NULL != m_pTimeCurrent)
	{
		const wxFileOffset nLen = Length();
		if (nLen > 0)
		{
			const wxFileOffset nPos =
				(static_cast<wxFileOffset>(m_pSeekSlider->GetValue()) * nLen)
				/ static_cast<wxFileOffset>(UI_MEDIA_SCRUBBER_RANGE_MAX);
			m_pTimeCurrent->SetLabel(FormatTimeMs(nPos));
		}
	}
}

void MediaPlayerPanel::OnScrubberChanged(wxCommandEvent& /*rEvent*/)
{
	SeekFromScrubber();
	m_bScrubbing = false;
}

void MediaPlayerPanel::OnScrubberTimer(wxTimerEvent& /*rEvent*/)
{
	UpdateScrubberFromMedia();
}
