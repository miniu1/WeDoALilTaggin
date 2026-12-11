#include "ViewLayout.h"

#include <wx/sizer.h>

#include "BaseView.h"
#include "CatalogView.h"
#include "LibraryView.h"
#include "SearchResultsView.h"
#include "TagDetailsView.h"
#include "AttributeDetailsView.h"
#include "EntityDetailsView.h"
#include "FileDetailsView.h"
#include "SettingsView.h"
#include "AudioPlaybackDockBar.h"
#include "BackgroundMiniPlayer.h"
#include "MediaPlaybackSession.h"

#ifdef __WXMSW__
#include <wx/msw/wrapwin.h>
#endif
#include "ViewFactory.h"
#include "IModelProvider.h"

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

ViewLayout::ViewLayout(wxWindow* pParent, IModelProvider* pModels)
	: m_pParent(pParent),
	  m_pModels(pModels),
	  m_pContentSizer(NULL),
	  m_pCatalogView(NULL),
	  m_pLibraryView(NULL),
	  m_pResultsView(NULL),
	  m_pTagDetailsView(NULL),
	  m_pAttrDetailsView(NULL),
	  m_pEntityDetailsView(NULL),
	  m_pFileDetailsView(NULL),
	  m_pSettingsView(NULL),
	  m_pMiniPlayer(NULL),
	  m_pAudioDock(NULL),
	  m_pMediaSession(NULL)
{
}

ViewLayout::~ViewLayout()
{
	/* wx owns child windows; only the session wrapper is heap-owned here. */
	delete m_pMediaSession;
	m_pMediaSession = NULL;
	m_pMiniPlayer = NULL;
	m_pAudioDock = NULL;
}

void ViewLayout::Init()
{
	if (NULL == m_pParent)
	{
		return;
	}

	/* Eager construction: build every view up front through the factory so
	   switching later is a pure Show/Hide. The id -> concrete-type mapping
	   is the factory's; the downcasts here mirror that mapping so the frame
	   can still reach view-specific behaviour via the typed getters. */
	m_pCatalogView =
		static_cast<CatalogView*>(ViewFactory::Create(AppView::Catalog, m_pParent, m_pModels));
	m_pLibraryView =
		static_cast<LibraryView*>(ViewFactory::Create(AppView::Library, m_pParent, m_pModels));
	m_pResultsView =
		static_cast<SearchResultsView*>(ViewFactory::Create(AppView::SearchResults, m_pParent, m_pModels));
	m_pTagDetailsView =
		static_cast<TagDetailsView*>(ViewFactory::Create(AppView::TagDetails, m_pParent, m_pModels));
	m_pAttrDetailsView =
		static_cast<AttributeDetailsView*>(ViewFactory::Create(AppView::AttributeDetails, m_pParent, m_pModels));
	m_pEntityDetailsView =
		static_cast<EntityDetailsView*>(ViewFactory::Create(AppView::EntityDetails, m_pParent, m_pModels));
	m_pFileDetailsView =
		static_cast<FileDetailsView*>(ViewFactory::Create(AppView::FileDetails, m_pParent, m_pModels));
	m_pSettingsView =
		static_cast<SettingsView*>(ViewFactory::Create(AppView::Settings, m_pParent, m_pModels));

	/* Frame-owned media session: one MediaPlayerPanel / ActiveMovie that is
	   never reparented. File Details and mini chrome only bind presentation. */
	m_pMediaSession = new MediaPlaybackSession(m_pParent);
	m_pMediaSession->FinishInit(m_pModels);

	/* Non-modal chrome overlay — not in the content sizer; child of the frame.
	   Session surface is placed over the chrome's player host while mini is active. */
	m_pMiniPlayer = new BackgroundMiniPlayer(m_pParent);
	m_pMiniPlayer->FinishInit(m_pModels);
	m_pMiniPlayer->SetSession(m_pMediaSession);
	m_pMiniPlayer->Hide();

	/* Docked audio bar — frame inserts this into the outer vertical sizer. */
	m_pAudioDock = new AudioPlaybackDockBar(m_pParent);
	m_pAudioDock->FinishInit(m_pModels);
	m_pAudioDock->SetSession(m_pMediaSession);
	m_pAudioDock->Hide();

	/* CLIPSIBLINGS so full-client content views do not paint over the mini
	   overlay (and vice versa) regardless of creation order. */
	wxWindow* const apClipWindows[] = {
		m_pCatalogView,
		m_pLibraryView,
		m_pResultsView,
		m_pTagDetailsView,
		m_pAttrDetailsView,
		m_pEntityDetailsView,
		m_pFileDetailsView,
		m_pSettingsView,
		m_pMediaSession->GetSurface(),
		m_pMiniPlayer,
		m_pAudioDock,
		m_pParent
	};
	const size_t unClipCount = sizeof(apClipWindows) / sizeof(apClipWindows[0]);
	for (size_t i = 0; i < unClipCount; ++i)
	{
		EnableClipSiblings(apClipWindows[i]);
	}

	/* All views share a single sizer slot; only one is shown at a time. */
	m_pContentSizer = new wxBoxSizer(wxVERTICAL);
	if (NULL != m_pCatalogView)
	{
		m_pContentSizer->Add(m_pCatalogView, 1, wxEXPAND);
	}
	if (NULL != m_pLibraryView)
	{
		m_pContentSizer->Add(m_pLibraryView, 1, wxEXPAND);
	}
	if (NULL != m_pResultsView)
	{
		m_pContentSizer->Add(m_pResultsView, 1, wxEXPAND);
	}
	if (NULL != m_pTagDetailsView)
	{
		m_pContentSizer->Add(m_pTagDetailsView, 1, wxEXPAND);
	}
	if (NULL != m_pAttrDetailsView)
	{
		m_pContentSizer->Add(m_pAttrDetailsView, 1, wxEXPAND);
	}
	if (NULL != m_pEntityDetailsView)
	{
		m_pContentSizer->Add(m_pEntityDetailsView, 1, wxEXPAND);
	}
	if (NULL != m_pFileDetailsView)
	{
		m_pContentSizer->Add(m_pFileDetailsView, 1, wxEXPAND);
	}
	if (NULL != m_pSettingsView)
	{
		m_pContentSizer->Add(m_pSettingsView, 1, wxEXPAND);
	}

	/* Start everything hidden; the ViewManager shows the default view
	   explicitly so visibility has exactly one owner. */
	if (NULL != m_pCatalogView)
	{
		m_pCatalogView->Hide();
	}
	if (NULL != m_pLibraryView)
	{
		m_pLibraryView->Hide();
	}
	if (NULL != m_pResultsView)
	{
		m_pResultsView->Hide();
	}
	if (NULL != m_pTagDetailsView)
	{
		m_pTagDetailsView->Hide();
	}
	if (NULL != m_pAttrDetailsView)
	{
		m_pAttrDetailsView->Hide();
	}
	if (NULL != m_pEntityDetailsView)
	{
		m_pEntityDetailsView->Hide();
	}
	if (NULL != m_pFileDetailsView)
	{
		m_pFileDetailsView->Hide();
	}
	if (NULL != m_pSettingsView)
	{
		m_pSettingsView->Hide();
	}
}

BaseView* ViewLayout::GetView(AppView view) const
{
	switch (view)
	{
	case AppView::Catalog:         return m_pCatalogView;
	case AppView::Library:         return m_pLibraryView;
	case AppView::SearchResults:   return m_pResultsView;
	case AppView::TagDetails:       return m_pTagDetailsView;
	case AppView::AttributeDetails: return m_pAttrDetailsView;
	case AppView::EntityDetails:    return m_pEntityDetailsView;
	case AppView::FileDetails:      return m_pFileDetailsView;
	case AppView::Settings:         return m_pSettingsView;
	}
	return NULL;
}

void ViewLayout::ShowView(AppView view, const ViewArgs* pArgs)
{
	BaseView* const pView = GetView(view);
	if (NULL != pView)
	{
		pView->Activate(pArgs);
	}
	/* Full-client content views sit above later-created siblings unless the
	   mini / dock session surface re-raises after every ShowView. */
	if ((NULL != m_pMiniPlayer) && m_pMiniPlayer->IsActive())
	{
		m_pMiniPlayer->BringOverlayToFront();
	}
	else if ((NULL != m_pAudioDock) && m_pAudioDock->IsActive())
	{
		if (NULL != m_pMediaSession)
		{
			m_pMediaSession->SyncSurfaceToCurrentAnchor();
			m_pMediaSession->RaiseSurface();
		}
	}
	else if ((NULL != m_pMediaSession)
		&& (MediaPlaybackSession::EPresentMode::Details
			== m_pMediaSession->GetPresentMode()))
	{
		m_pMediaSession->RaiseSurface();
	}
}

void ViewLayout::HideView(AppView view)
{
	BaseView* const pView = GetView(view);
	if (NULL != pView)
	{
		pView->Deactivate();
	}
}
