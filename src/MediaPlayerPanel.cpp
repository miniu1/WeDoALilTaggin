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
#include <wx/sizer.h>
#include <wx/statbmp.h>

namespace {

const int kAudioCoverMinHeightPx = 120;
const int kMediaControlsReservePx = 48;
const int kMaximizeButtonWidthPx = 28;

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
	  m_pFile(NULL),
	  m_eMediaKind(EMediaKind::Unknown),
	  m_bLoaded(false)
{
}

MediaPlayerPanel::~MediaPlayerPanel()
{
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

	wxBoxSizer* const pTopBar = new wxBoxSizer(wxHORIZONTAL);
	pTopBar->AddStretchSpacer(1);
	pTopBar->Add(m_pMaximizeBtn, 0, wxALIGN_TOP);

	wxBoxSizer* const pSizer = new wxBoxSizer(wxVERTICAL);
	pSizer->Add(pTopBar, 0, wxEXPAND);
	pSizer->Add(m_pCoverBitmap, 1, wxEXPAND | wxALL, UI_DETAIL_VIEW_MARGIN_PX);
	pSizer->Add(m_pMediaCtrl, 1, wxEXPAND | wxALL, UI_DETAIL_VIEW_MARGIN_PX);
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
		m_pMaximizeBtn->Show(static_cast<bool>(m_fnOnMaximize));
	}
}

void MediaPlayerPanel::SyncLayoutForKind()
{
	if ((NULL == m_pCoverBitmap) || (NULL == m_pMediaCtrl) || (NULL == GetSizer()))
	{
		return;
	}

	const bool bAudio = (EMediaKind::Audio == m_eMediaKind);
	m_pCoverBitmap->Show(bAudio);

	wxSizerItem* const pCoverItem = GetSizer()->GetItem(m_pCoverBitmap);
	wxSizerItem* const pMediaItem = GetSizer()->GetItem(m_pMediaCtrl);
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

void MediaPlayerPanel::SetMedia(PFile pFile, const CThumbnail& rThumbnail)
{
	ClearMedia();

	m_pFile = pFile;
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
}

void MediaPlayerPanel::ClearMedia()
{
	m_bLoaded = false;
	if (NULL != m_pMediaCtrl)
	{
		if (wxMEDIASTATE_STOPPED != m_pMediaCtrl->GetState())
		{
			m_pMediaCtrl->Stop();
		}
		/* Load an empty path is not supported; stop is enough before destroy. */
	}
	m_pFile = NULL;
	m_eMediaKind = EMediaKind::Unknown;
	if (NULL != m_pCoverBitmap)
	{
		m_pCoverBitmap->SetBitmap(wxNullBitmap);
		m_pCoverBitmap->Hide();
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
}

void MediaPlayerPanel::OnMediaFinished(wxMediaEvent& /*rEvent*/)
{
	if (NULL != m_pMediaCtrl)
	{
		m_pMediaCtrl->Seek(0);
	}
}
