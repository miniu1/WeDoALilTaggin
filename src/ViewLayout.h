#ifndef VIEW_LAYOUT_H
#define VIEW_LAYOUT_H

#include <cstddef> /* NULL */

#include "ViewManager.h" /* AppView, ViewArgs */

/* Forward declarations - the layout only needs pointers in the header. */
class wxWindow;
class wxSizer;
class BaseView;
class IModelProvider;
class CatalogView;
class LibraryView;
class SearchResultsView;
class TagDetailsView;
class AttributeDetailsView;
class EntityDetailsView;
class FileDetailsView;
class SettingsView;
class BackgroundMiniPlayer; /* child overlay chrome of the main frame */
class AudioPlaybackDockBar; /* docked audio chrome under the body sizer */
class MediaPlaybackSession; /* frame-owned long-lived media engine/panel */

/* ========================================================================= */
/* =============================== ViewLayout ============================== */
/* ========================================================================= */
/* Owns the construction and on-screen placement of the application's content
   views. It is the single place that:

     - builds every view (through ViewFactory) parented to one host window,
     - keeps them all in one shared sizer slot (only one visible at a time),
     - exposes Show/HideView so the ViewManager can drive switching without
       knowing how views are created or laid out.

   Construction is eager (no lazy creation): an image organizer has only a
   handful of views, so keeping them all resident is cheap and makes
   switching a branch-free Show/Hide. If the view count ever grows enough
   for RAM to matter, GetView could be changed to construct on demand.

   The host window (typically TagginFrame) passes itself as the parent once,
   at construction; every view is then parented to it. The layout does NOT
   own the views' memory - wxWidgets does, via the parent. */
/* ========================================================================= */
class ViewLayout
{
public:
	explicit ViewLayout(wxWindow* pParent, IModelProvider* pModels);
	~ViewLayout();

	/* Construct every view and add them (hidden) to the content sizer. Call
	   exactly once, after construction and before the first ShowView. */
	void Init();

	/* The sizer holding all views. The frame nests this beneath its own
	   chrome (e.g. the global search bar) in its outer sizer. Valid only
	   after Init(). */
	wxSizer* GetContentSizer() const { return m_pContentSizer; }

	/* Generic id -> view lookup (NULL for an unknown / not-yet-built id). */
	BaseView* GetView(AppView view) const;

	/* Typed accessors for frame code that needs concrete view behaviour
	   (drop target, file selection, thumbnail refresh, ...). */
	CatalogView*          GetCatalogView()         const { return m_pCatalogView; }
	LibraryView*          GetLibraryView()         const { return m_pLibraryView; }
	SearchResultsView*    GetSearchResultsView()   const { return m_pResultsView; }
	TagDetailsView*       GetTagDetailsView()       const { return m_pTagDetailsView; }
	AttributeDetailsView* GetAttributeDetailsView() const { return m_pAttrDetailsView; }
	EntityDetailsView*    GetEntityDetailsView()    const { return m_pEntityDetailsView; }
	FileDetailsView*      GetFileDetailsView()      const { return m_pFileDetailsView; }
	SettingsView*         GetSettingsView()         const { return m_pSettingsView; }
	BackgroundMiniPlayer* GetBackgroundMiniPlayer() const { return m_pMiniPlayer; }
	AudioPlaybackDockBar* GetAudioPlaybackDockBar() const { return m_pAudioDock; }
	MediaPlaybackSession* GetMediaPlaybackSession() const { return m_pMediaSession; }

	/* Make the given view visible (forwards to BaseView::Activate, passing
	   any view-specific payload). Used by ViewManager. No-op for unknown id. */
	void ShowView(AppView view, const ViewArgs* pArgs = NULL);

	/* Hide the given view (forwards to BaseView::Deactivate). Used by
	   ViewManager on the outgoing view. No-op for unknown id. */
	void HideView(AppView view);

private:
	wxWindow*             m_pParent;       /* non-owning; parent of every view  */
	IModelProvider*       m_pModels;       /* non-owning; owned by TagginFrame  */
	wxSizer*              m_pContentSizer; /* owned by the parent's sizer tree   */
	CatalogView*          m_pCatalogView;
	LibraryView*          m_pLibraryView;
	SearchResultsView*    m_pResultsView;
	TagDetailsView*       m_pTagDetailsView;
	AttributeDetailsView* m_pAttrDetailsView;
	EntityDetailsView*    m_pEntityDetailsView;
	FileDetailsView*      m_pFileDetailsView;
	SettingsView*         m_pSettingsView;
	BackgroundMiniPlayer* m_pMiniPlayer;
	AudioPlaybackDockBar* m_pAudioDock;
	MediaPlaybackSession* m_pMediaSession;
};

#endif // VIEW_LAYOUT_H
