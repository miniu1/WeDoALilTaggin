#include "LibraryViewController.h"

#include "FileInterrogationHelper.h"
#include "IModelProvider.h"
#include "LibraryView.h"
#include "LibraryEditDialog.h"
#include "EntityJson.h"
#include "LocalizationModel.h"

#include "DeepDanbooru.h"
#include "HistoryManager.h"
#include "TagFeedbackStore.h"
#include "TagManager.h"

#include "TagDetailsView.h"       /* TagDetailsArgs       */
#include "AttributeDetailsView.h" /* AttributeDetailsArgs */
#include "EntityDetailsView.h"    /* EntityDetailsArgs    */
#include "FileDetailsView.h"      /* FileDetailsArgs      */
#include "ViewManager.h"

#include <wx/msgdlg.h>
#include <wx/string.h>
#include <wx/wx.h>

namespace {

wxString KindLabel(const ILocalizationModel& loc, ILibraryModel::ItemKind kind)
{
	switch (kind)
	{
	case ILibraryModel::ItemKind::Tag:       return loc.GetString(STRING_ID::STR_KIND_TAG);
	case ILibraryModel::ItemKind::Attribute: return loc.GetString(STRING_ID::STR_KIND_ATTRIBUTE);
	case ILibraryModel::ItemKind::Entity:    return loc.GetString(STRING_ID::STR_KIND_ENTITY);
	case ILibraryModel::ItemKind::File:      return loc.GetString(STRING_ID::STR_KIND_FILE);
	}
	return wxEmptyString;
}

std::string ItemDetailsJson(const ILibraryModel::Item& it)
{
	switch (it.kind)
	{
	case ILibraryModel::ItemKind::Tag:       return EntityJson::ToJson(it.pTag);
	case ILibraryModel::ItemKind::Attribute: return EntityJson::ToJson(it.pAttr);
	case ILibraryModel::ItemKind::Entity:    return EntityJson::ToJson(it.pEntity);
	case ILibraryModel::ItemKind::File:      return EntityJson::ToJson(it.pFile);
	}
	return std::string();
}

} /* anonymous namespace */

LibraryViewController::LibraryViewController(LibraryView* pView, IModelProvider* pModels)
	: Base(pView, pModels)
{
}

void LibraryViewController::Init()
{
	ViewController::Init();

	LibraryView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	pView->SetOnKindChanged([this](int n) { OnKindChanged(n); });
	pView->SetOnSortChanged([this](int n) { OnSortChanged(n); });
	pView->SetOnSortDirToggled([this](bool b) { OnSortDirToggled(b); });
	pView->SetOnFilterChanged([this](const wxString& s) { OnFilterChanged(s); });
	pView->SetOnPrevPage([this]() { Models()->Library().PrevPage(); RefreshView(); });
	pView->SetOnNextPage([this]() { Models()->Library().NextPage(); RefreshView(); });
	pView->SetOnViewDetails([this](int n) { OnViewDetails(n); });
	pView->SetOnEdit([this](int n) { OnEdit(n); });
	pView->SetOnDelete([this](int n) { OnDelete(n); });
	pView->SetOnDeleteAll([this]() { OnDeleteAll(); });
	pView->SetOnInterrogate([this](int n) { OnInterrogate(n); });
	pView->SetInterrogateEnabledForRow([this](int n) {
		if (n < 0 || n >= static_cast<int>(m_pageItems.size()))
		{
			return false;
		}
		const ILibraryModel::Item& it = m_pageItems[static_cast<size_t>(n)];
		return ILibraryModel::ItemKind::File == it.kind && NULL != it.pFile;
	});

	RefreshView();
}

void LibraryViewController::OnLanguageChanged()
{
	ViewController::OnLanguageChanged();
	RefreshView();
}

void LibraryViewController::RefreshView()
{
	LibraryView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	TagManager::instance().ReconcileTagsFromDatabase();

	Models()->Library().Recompute();
	m_pageItems = Models()->Library().ItemsOnPage();

	// Creating labels for the items on the current page
	std::vector<wxString> labels;
	labels.reserve(m_pageItems.size());
	for (size_t i = 0; i < m_pageItems.size(); ++i)
	{
		const ILibraryModel::Item& it = m_pageItems[i];
		labels.push_back(wxString::Format(wxT("%s: %s"),
			KindLabel(Loc(), it.kind),
			wxString::FromUTF8(it.sLabel.c_str())));
	}
	pView->ShowItems(labels);

	const wxString sStatus = wxString::Format(
		Tr(STRING_ID::STR_LIBRARY_PAGE_STATUS_FMT),
		static_cast<unsigned>(Models()->Library().CurrentPage() + 1u),
		static_cast<unsigned>(Models()->Library().PageCount()),
		static_cast<unsigned>(Models()->Library().TotalCount()));
	pView->SetPageStatus(sStatus, Models()->Library().HasPrevPage(), Models()->Library().HasNextPage());
}

void LibraryViewController::OnKindChanged(int nKindOrdinal)
{
	ILibraryModel::KindFilter kind = ILibraryModel::KindFilter::All;
	switch (nKindOrdinal)
	{
	case LibraryView::KIND_INDEX_ALL:        kind = ILibraryModel::KindFilter::All;        break;
	case LibraryView::KIND_INDEX_TAGS:       kind = ILibraryModel::KindFilter::Tags;       break;
	case LibraryView::KIND_INDEX_ATTRIBUTES: kind = ILibraryModel::KindFilter::Attributes; break;
	case LibraryView::KIND_INDEX_ENTITIES:   kind = ILibraryModel::KindFilter::Entities;   break;
	case LibraryView::KIND_INDEX_FILES:      kind = ILibraryModel::KindFilter::Files;      break;
	default: break;
	}
	Models()->Library().SetKindFilter(kind);
	Models()->Library().SetCurrentPage(0u);
	RefreshView();
}

void LibraryViewController::OnSortChanged(int nSortOrdinal)
{
	const ILibraryModel::SortMode mode =
		(nSortOrdinal == LibraryView::SORT_INDEX_DATE_ADDED)
			? ILibraryModel::SortMode::DateAdded
			: ILibraryModel::SortMode::Name;
	Models()->Library().SetSortMode(mode);
	Models()->Library().SetCurrentPage(0u);
	RefreshView();
}

void LibraryViewController::OnSortDirToggled(bool bAscending)
{
	Models()->Library().SetAscending(bAscending);
	Models()->Library().SetCurrentPage(0u);
	RefreshView();
}

void LibraryViewController::OnFilterChanged(const wxString& sQuery)
{
	Models()->Library().SetFilterText(sQuery);
	Models()->Library().SetCurrentPage(0u);
	RefreshView();
}

void LibraryViewController::OnViewDetails(int nRow)
{
	if (nRow < 0 || nRow >= static_cast<int>(m_pageItems.size()))
	{
		return;
	}
	const ILibraryModel::Item& it = m_pageItems[nRow];

	switch (it.kind)
	{
	case ILibraryModel::ItemKind::Tag:
		if (NULL != it.pTag)
		{
			TagDetailsArgs args;
			args.pTag = it.pTag;
			ViewManager::instance().RequestView(AppView::TagDetails, &args);
		}
		break;

	case ILibraryModel::ItemKind::Attribute:
		if (NULL != it.pAttr)
		{
			AttributeDetailsArgs args;
			args.pAttr = it.pAttr;
			ViewManager::instance().RequestView(AppView::AttributeDetails, &args);
		}
		break;

	case ILibraryModel::ItemKind::Entity:
		if (NULL != it.pEntity)
		{
			EntityDetailsArgs args;
			args.pEntity = it.pEntity;
			ViewManager::instance().RequestView(AppView::EntityDetails, &args);
		}
		break;

	case ILibraryModel::ItemKind::File:
		if (NULL != it.pFile)
		{
			FileDetailsArgs args;
			args.pFile = it.pFile;
			ViewManager::instance().RequestView(AppView::FileDetails, &args);
		}
		break;
	}
}

void LibraryViewController::OnEdit(int nRow)
{
	if (nRow < 0 || nRow >= static_cast<int>(m_pageItems.size()))
	{
		return;
	}
	const ILibraryModel::Item& it = m_pageItems[nRow];

	LibraryView* const pView = GetView();
	wxWindow* const pParent = (NULL != pView) ? wxGetTopLevelParent(pView) : NULL;

	/* Stub edit experience: show the modal prefilled with the current values
	   so the user sees the modify panel. Persistence is not wired yet. */
	LibraryEditDialog dlg(
		pParent,
		Models(),
		KindLabel(Loc(), it.kind),
		wxString::FromUTF8(it.sLabel.c_str()),
		wxString::FromUTF8(ItemDetailsJson(it).c_str()));

	if (dlg.ShowModal() == wxID_OK)
	{
		/* Intentionally no model mutation yet (edit is a stub). */
		wxLogStatus("%s",
			Tr(STRING_ID::STR_LIBRARY_EDIT_NOT_IMPLEMENTED));
	}
}

void LibraryViewController::OnInterrogate(int nRow)
{
	if (nRow < 0 || nRow >= static_cast<int>(m_pageItems.size()))
	{
		return;
	}
	const ILibraryModel::Item& it = m_pageItems[static_cast<size_t>(nRow)];
	if (ILibraryModel::ItemKind::File != it.kind || NULL == it.pFile)
	{
		return;
	}

	LibraryView* const pView = GetView();
	if (NULL == pView)
	{
		return;
	}

	InterrogateFileAsync(
		pView,
		Models(),
		it.pFile,
		[]() {});
}

void LibraryViewController::OnDelete(int nRow)
{
	if (nRow < 0 || nRow >= static_cast<int>(m_pageItems.size()))
	{
		return;
	}
	const ILibraryModel::Item& it = m_pageItems[nRow];

	LibraryView* const pView = GetView();
	wxWindow* const pParent = (NULL != pView) ? wxGetTopLevelParent(pView) : NULL;

	const wxString msg = wxString::Format(
		Tr(STRING_ID::STR_LIBRARY_DELETE_CONFIRM_FMT),
		KindLabel(Loc(), it.kind),
		wxString::FromUTF8(it.sLabel.c_str()));

	wxMessageDialog confirm(pParent, msg,
		Tr(STRING_ID::STR_LIBRARY_DELETE_CONFIRM_TITLE),
		wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION);

	if (confirm.ShowModal() == wxID_YES)
	{
		/* Stub: real removal (DB + in-memory + history) is future work. */
		wxLogStatus("%s",
			Tr(STRING_ID::STR_LIBRARY_DELETE_NOT_IMPLEMENTED));
	}
}

void LibraryViewController::OnDeleteAll()
{
	LibraryView* const pView = GetView();
	wxWindow* const pParent = (NULL != pView) ? wxGetTopLevelParent(pView) : NULL;

	wxMessageDialog confirm(
		pParent,
		Tr(STRING_ID::STR_LIBRARY_DELETE_ALL_CONFIRM),
		Tr(STRING_ID::STR_LIBRARY_DELETE_ALL_CONFIRM_TITLE),
		wxYES_NO | wxNO_DEFAULT | wxICON_WARNING);

	if (confirm.ShowModal() != wxID_YES)
	{
		return;
	}

	if (!TagManager::instance().DeleteAllFromDatabase())
	{
		wxLogError("%s", Tr(STRING_ID::STR_LIBRARY_DELETE_ALL_FAILED));
		wxLogStatus("%s", Tr(STRING_ID::STR_LIBRARY_DELETE_ALL_FAILED));
		return;
	}

	/* TODO(TAG-48): route wipe side effects through IModelProvider (not singleton
	   managers). Today the controller must know History, DD pending queue, and
	   feedback store all need clearing after DeleteAllFromDatabase. */
	HistoryManager::instance().Clear();
	CDeepDanbooruManager::instance().ClearPendingQueue();
	TagFeedbackStore::instance().ClearAll();

	Models()->Library().SetCurrentPage(0u);
	Models()->Catalog().NotifyChanged();
	RefreshView();

	wxLogStatus("%s", Tr(STRING_ID::STR_LIBRARY_DELETE_ALL_DONE));
}
