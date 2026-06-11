#ifndef FILE_DETAILS_VIEW_H
#define FILE_DETAILS_VIEW_H

#include "BaseView.h"
#include "ViewManager.h" /* ViewArgs (base of FileDetailsArgs) */
#include "File.h"        /* PFile */

#include <functional>

/** Forward Declarations */
class wxButton;
class wxTextCtrl;
class ImageViewer;
class FileDetailsViewController; /* owned controller; GetController() in .cpp */
class IModelProvider;

/* Activation payload for this view: the file to display. Passed through
   ViewManager::RequestView and consumed in Activate(). */
struct FileDetailsArgs : public ViewArgs
{
	PFile pFile = NULL;
};

/* ========================================================================= */
/* ============================ FileDetailsView ============================= */
/* ========================================================================= */
/* Read-only detail view onto a single File. Two columns:

        +---------------------------+--------------------------+
        |                           |  {                       |
        |        (image)            |    "id": 3,              |
        |                           |    "name": "cat.png",    |
        |                           |    ...                   |
        +---------------------------+--------------------------+
        |                                       [   OK   ]      |
        +------------------------------------------------------+

   The left column renders the file's image (via the shared ImageViewer); the
   right column shows the file as pretty-printed JSON (see EntityJson). OK
   dismisses the view (pops the view stack via the controller). */
/* ========================================================================= */
class FileDetailsView : public TypedView<FileDetailsViewController>
{
public:
	using Base = TypedView<FileDetailsViewController>;

	FileDetailsView(wxWindow* pParent, IModelProvider* pModels, PFile pFile = NULL);

	/* Shown via ViewManager. Reads the file from a FileDetailsArgs payload (if
	   supplied) before making the view visible. */
	void Activate(const ViewArgs* pArgs) wxOVERRIDE;

	/* Point the view at a different file and refresh both the image and the
	   JSON. Safe to pass NULL (the JSON shows "null" and the image clears). */
	void SetFile(PFile pFile);
	PFile GetFile() const { return m_pFile; }

private:
	void UpdateContent();
	void OnOkClicked(wxCommandEvent& rEvent);

	PFile        m_pFile; /* non-owning; owned by the data layer */

	ImageViewer* m_pImage;
	wxTextCtrl*  m_pJsonText;
	wxButton*    m_pOkBtn;
};

#endif
