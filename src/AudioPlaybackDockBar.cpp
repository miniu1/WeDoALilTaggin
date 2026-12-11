#include "AudioPlaybackDockBar.h"

#include "FileDetailsView.h"
#include "ImageLayout.h"
#include "Localization.h"
#include "Media/MediaFileType.h"
#include "MediaPlaceholderPainter.h"
#include "MediaPlaybackSession.h"
#include "MediaPlayerPanel.h"
#include "ThemeWidgets.h"
#include "UiIds.h"
#include "UiLayout.h"
#include "ViewLayout.h"
#include "ViewManager.h"
#include "logging/Logging.h"

#include <wx/button.h>
#include <wx/dcmemory.h>
#include <wx/sizer.h>
#include <wx/slider.h>
#include <wx/statbmp.h>
#include <wx/stattext.h>

namespace {

const int kDockChromeBtnWidthPx = 28;
const int kDockVolumeSliderWidthPx = 88;
const double kDefaultVolume = 0.8;

wxImage MakeDockCoverImage(const CThumbnail& rThumbnail, int nWidth, int nHeight)
{
	wxImage Cover;
	if (rThumbnail.Image.IsOk()
		&& (rThumbnail.Image.GetWidth() > 0)
		&& (rThumbnail.Image.GetHeight() > 0))
	{
		Cover = rThumbnail.Image.Copy();
	}
	else if ((nWidth > 0) && (nHeight > 0))
	{
		wxBitmap PlaceholderBmp(nWidth, nHeight);
		wxMemoryDC Dc;
		Dc.SelectObject(PlaceholderBmp);
		Dc.SetBackground(wxBrush(Theme::instance().Get(ColorRole::WindowBg)));
		Dc.Clear();
		MediaPlaceholderPainter::Paint(
			Dc,
			wxRect(0, 0, nWidth, nHeight),
			EMediaKind::Audio,
			Theme::instance().Get(ColorRole::Text),
			wxEmptyString);
		Dc.SelectObject(wxNullBitmap);
		Cover = PlaceholderBmp.ConvertToImage();
	}
	return Cover;
}

} /* anonymous namespace */

AudioPlaybackDockBar::AudioPlaybackDockBar(wxWindow* pParent)
	: wxPanel(pParent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxTAB_TRAVERSAL | wxBORDER_NONE),
	  m_pMetaPanel(NULL),
	  m_pCoverBitmap(NULL),
	  m_pTitle(NULL),
	  m_pSubtitle(NULL),
	  m_pPlayerHost(NULL),
	  m_pVolumeSlider(NULL),
	  m_pExpandBtn(NULL),
	  m_pCloseBtn(NULL),
	  m_pSession(NULL),
	  m_pFile(NULL),
	  m_LastThumbnail(),
	  m_bActive(false),
	  m_themeListenerId(0)
{
	SetMinSize(wxSize(-1, UI_AUDIO_DOCK_HEIGHT_PX));
	Hide();
}

AudioPlaybackDockBar::~AudioPlaybackDockBar()
{
	if (0 != m_themeListenerId)
	{
		Theme::instance().RemoveThemeChangedListener(m_themeListenerId);
		m_themeListenerId = 0;
	}
	m_pSession = NULL;
}

void AudioPlaybackDockBar::FinishInit(IModelProvider* /*pModels*/)
{
	BuildWidgets();
	ApplyTheme();
	UpdateLabels();
	m_themeListenerId = Theme::instance().AddThemeChangedListener(
		[this]() { ApplyTheme(); });
}

void AudioPlaybackDockBar::SetSession(MediaPlaybackSession* pSession)
{
	m_pSession = pSession;
}

void AudioPlaybackDockBar::BuildWidgets()
{
	m_pMetaPanel = new wxPanel(this, wxID_ANY);
	m_pCoverBitmap = new wxStaticBitmap(
		m_pMetaPanel,
		wxID_ANY,
		wxNullBitmap,
		wxDefaultPosition,
		wxSize(UI_AUDIO_DOCK_ART_SIZE_PX, UI_AUDIO_DOCK_ART_SIZE_PX));
	m_pTitle = new wxStaticText(
		m_pMetaPanel,
		wxID_ANY,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxST_ELLIPSIZE_END);
	m_pSubtitle = new wxStaticText(
		m_pMetaPanel,
		wxID_ANY,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxST_ELLIPSIZE_END);

	wxBoxSizer* const pTextSizer = new wxBoxSizer(wxVERTICAL);
	pTextSizer->Add(m_pTitle, 0, wxEXPAND);
	pTextSizer->Add(m_pSubtitle, 0, wxEXPAND | wxTOP, UI_LABEL_TIGHT_BOTTOM_PX);

	wxBoxSizer* const pMetaSizer = new wxBoxSizer(wxHORIZONTAL);
	pMetaSizer->Add(
		m_pCoverBitmap,
		0,
		wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT,
		UI_DETAIL_VIEW_MARGIN_PX);
	pMetaSizer->Add(pTextSizer, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, UI_DETAIL_VIEW_MARGIN_PX);
	m_pMetaPanel->SetSizer(pMetaSizer);
	m_pMetaPanel->SetMinSize(wxSize(UI_AUDIO_DOCK_META_MIN_WIDTH_PX, -1));

	m_pPlayerHost = new wxPanel(this, wxID_ANY);
	m_pPlayerHost->SetSizer(new wxBoxSizer(wxVERTICAL));

	m_pVolumeSlider = new wxSlider(
		this,
		GUI_ID_AUDIO_DOCK_VOLUME,
		static_cast<int>(kDefaultVolume * static_cast<double>(UI_AUDIO_DOCK_VOLUME_RANGE_MAX)),
		0,
		UI_AUDIO_DOCK_VOLUME_RANGE_MAX,
		wxDefaultPosition,
		wxSize(kDockVolumeSliderWidthPx, -1),
		wxSL_HORIZONTAL);
	m_pVolumeSlider->Bind(wxEVT_SCROLL_THUMBTRACK, &AudioPlaybackDockBar::OnVolumeChanging, this);
	m_pVolumeSlider->Bind(wxEVT_SCROLL_CHANGED, &AudioPlaybackDockBar::OnVolumeChanged, this);
	m_pVolumeSlider->Bind(wxEVT_SCROLL_THUMBRELEASE, &AudioPlaybackDockBar::OnVolumeChanged, this);

	m_pExpandBtn = new wxButton(
		this,
		GUI_ID_MINI_PLAYER_EXPAND,
		wxT("[]"),
		wxDefaultPosition,
		wxSize(kDockChromeBtnWidthPx, kDockChromeBtnWidthPx));
	m_pCloseBtn = new wxButton(
		this,
		GUI_ID_MINI_PLAYER_CLOSE,
		wxT("X"),
		wxDefaultPosition,
		wxSize(kDockChromeBtnWidthPx, kDockChromeBtnWidthPx));
	m_pExpandBtn->Bind(wxEVT_BUTTON, &AudioPlaybackDockBar::OnExpandClicked, this);
	m_pCloseBtn->Bind(wxEVT_BUTTON, &AudioPlaybackDockBar::OnCloseClicked, this);

	wxBoxSizer* const pRoot = new wxBoxSizer(wxHORIZONTAL);
	pRoot->Add(m_pMetaPanel, 0, wxEXPAND | wxTOP | wxBOTTOM, UI_LABEL_TIGHT_BOTTOM_PX);
	pRoot->Add(m_pPlayerHost, 1, wxEXPAND | wxTOP | wxBOTTOM, UI_LABEL_TIGHT_BOTTOM_PX);
	pRoot->Add(m_pVolumeSlider, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, UI_DETAIL_VIEW_MARGIN_PX);
	pRoot->Add(m_pExpandBtn, 0, wxALIGN_CENTER_VERTICAL | wxLEFT, UI_LABEL_TIGHT_BOTTOM_PX);
	pRoot->Add(m_pCloseBtn, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, UI_DETAIL_VIEW_MARGIN_PX);
	SetSizer(pRoot);
}

void AudioPlaybackDockBar::ApplyTheme()
{
	const Theme& theme = Theme::instance();
	SetBackgroundColour(theme.Get(ColorRole::PanelBg));
	SetForegroundColour(theme.Get(ColorRole::Text));
	if (NULL != m_pMetaPanel)
	{
		m_pMetaPanel->SetBackgroundColour(theme.Get(ColorRole::PanelBg));
	}
	if (NULL != m_pPlayerHost)
	{
		m_pPlayerHost->SetBackgroundColour(theme.Get(ColorRole::PanelBg));
	}
	ThemeWidgets::ApplyToDescendants(this, theme);
	Refresh(false);
}

void AudioPlaybackDockBar::UpdateLabels()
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
	if (NULL != m_pVolumeSlider)
	{
		m_pVolumeSlider->SetToolTip(
			Localization::instance().GetString(STRING_ID::STR_AUDIO_DOCK_VOLUME_TOOLTIP));
	}

	wxString sTitle =
		Localization::instance().GetString(STRING_ID::STR_MINI_PLAYER_TITLE_FALLBACK);
	wxString sSubtitle =
		Localization::instance().GetString(STRING_ID::STR_AUDIO_DOCK_SUBTITLE_FALLBACK);
	if (NULL != m_pFile)
	{
		sTitle = wxString::FromUTF8(m_pFile->GetBaseName().c_str());
	}
	if (NULL != m_pTitle)
	{
		m_pTitle->SetLabel(sTitle);
	}
	if (NULL != m_pSubtitle)
	{
		m_pSubtitle->SetLabel(sSubtitle);
	}
}

void AudioPlaybackDockBar::UpdateCoverArt(const CThumbnail& rThumbnail)
{
	if (NULL == m_pCoverBitmap)
	{
		return;
	}

	wxImage Cover = MakeDockCoverImage(
		rThumbnail,
		UI_AUDIO_DOCK_ART_SIZE_PX,
		UI_AUDIO_DOCK_ART_SIZE_PX);
	if (Cover.IsOk())
	{
		const ImageLayout::ScaledImageLayout Layout = ImageLayout::ComputeScaledImageLayout(
			UI_AUDIO_DOCK_ART_SIZE_PX,
			UI_AUDIO_DOCK_ART_SIZE_PX,
			Cover.GetWidth(),
			Cover.GetHeight());
		if ((Layout.nDrawW > 0) && (Layout.nDrawH > 0))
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

void AudioPlaybackDockBar::RelayoutOwner()
{
	wxWindow* const pParent = GetParent();
	if (NULL != pParent)
	{
		pParent->Layout();
	}
	Layout();
}

void AudioPlaybackDockBar::PrepareChromeForFile(PFile pFile, const CThumbnail& rThumbnail)
{
	m_pFile = pFile;
	m_LastThumbnail = rThumbnail;
	UpdateLabels();
	UpdateCoverArt(rThumbnail);
	SyncVolumeFromSession();
}

void AudioPlaybackDockBar::ShowChrome()
{
	m_bActive = true;
	Show(true);
	RelayoutOwner();
	if ((NULL != m_pSession) && m_bActive)
	{
		m_pSession->SyncSurfaceToCurrentAnchor();
	}

	LOGDBG(
		"AudioPlaybackDockBar::ShowChrome file=%s",
		(NULL != m_pFile) ? m_pFile->GetBaseName().c_str() : "(null)");

	CallAfter([this]() {
		if (m_bActive && (NULL != m_pSession))
		{
			m_pSession->SyncSurfaceToCurrentAnchor();
			m_pSession->RaiseSurface();
		}
	});
}

void AudioPlaybackDockBar::HideChrome()
{
	m_bActive = false;
	m_pFile = NULL;
	Hide();
	RelayoutOwner();
}

void AudioPlaybackDockBar::ExpandToFileDetails()
{
	if (NULL == m_pFile)
	{
		return;
	}

	FileDetailsArgs args;
	args.pFile = m_pFile;
	ViewManager::instance().RequestView(AppView::FileDetails, &args);
}

void AudioPlaybackDockBar::SyncVolumeFromSession()
{
	if ((NULL == m_pVolumeSlider) || (NULL == m_pSession) || (NULL == m_pSession->GetPlayer()))
	{
		return;
	}

	const double dVolume = m_pSession->GetPlayer()->GetVolume();
	int nValue = static_cast<int>(dVolume * static_cast<double>(UI_AUDIO_DOCK_VOLUME_RANGE_MAX) + 0.5);
	if (nValue < 0)
	{
		nValue = 0;
	}
	else if (nValue > UI_AUDIO_DOCK_VOLUME_RANGE_MAX)
	{
		nValue = UI_AUDIO_DOCK_VOLUME_RANGE_MAX;
	}
	m_pVolumeSlider->SetValue(nValue);
}

void AudioPlaybackDockBar::OnCloseClicked(wxCommandEvent& /*rEvent*/)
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

void AudioPlaybackDockBar::OnExpandClicked(wxCommandEvent& /*rEvent*/)
{
	ExpandToFileDetails();
}

void AudioPlaybackDockBar::OnVolumeChanging(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if ((NULL == m_pVolumeSlider) || (NULL == m_pSession) || (NULL == m_pSession->GetPlayer()))
	{
		return;
	}

	const double dVolume =
		static_cast<double>(m_pVolumeSlider->GetValue())
		/ static_cast<double>(UI_AUDIO_DOCK_VOLUME_RANGE_MAX);
	m_pSession->GetPlayer()->SetVolume(dVolume);
}

void AudioPlaybackDockBar::OnVolumeChanged(wxCommandEvent& rEvent)
{
	OnVolumeChanging(rEvent);
}
