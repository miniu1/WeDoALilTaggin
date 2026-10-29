#ifndef LIBRARY_VIEW_CONTROLLER_H
#define LIBRARY_VIEW_CONTROLLER_H

#include "ViewController.h"

#include "../Models/ILibraryModel.h"

#include <wx/string.h>

#include <vector>

class LibraryView;
class IModelProvider;

/* ========================================================================= */
/* ========================= LibraryViewController ========================= */
/* ========================================================================= */
/* Controller for LibraryView. Translates the view's
   passive gestures into model state changes and navigation:

     - kind / sort / direction / filter changes -> reconfigure the model, reset
       to the first page, and repaint the visible page,
     - paging -> step the model's current page and repaint,
     - View Details -> push the matching read-only viewer view (Tag / Attribute
       / Entity / File) onto the ViewManager stack (OK there pops back here),
     - Edit -> open a (stub) modal edit dialog; no persistence yet,
     - Delete -> confirm via a modal; no removal yet (the option exists so the
       flow can be wired to real deletion later).

   The controller keeps the page's items (m_pageItems) parallel to the view's
   list rows so a row index from the view resolves back to a model Item. */
/* ========================================================================= */
class LibraryViewController : public TypedController<LibraryView>
{
public:
	using Base = TypedController<LibraryView>;

	explicit LibraryViewController(LibraryView* pView, IModelProvider* pModels);

	void Init() override;

	/* Recompute the model and push the current page into the view. */
	void RefreshView();

	void HandleKindChanged(int nKindOrdinal);
	void HandleSortChanged(int nSortOrdinal);
	void HandleSortDirToggled(bool bAscending);
	void HandleFilterChanged(const wxString& sQuery);
	void HandlePrevPage();
	void HandleNextPage();
	void HandleViewDetails(int nRow);
	void HandleEdit(int nRow);
	void HandleInterrogate(int nRow);
	void HandleDelete(int nRow);
	void HandleDeleteAll();
	bool IsInterrogateEnabledForRow(int nRow) const;
	/* True when the row's file has an AI model that supports its media kind. */
	bool CanInterrogateRow(int nRow) const;

protected:
	void OnLanguageChanged() override;

private:
	std::vector<ILibraryModel::Item> m_pageItems; /* parallel to list rows */
};

#endif
