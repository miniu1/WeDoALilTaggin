#ifndef TAG_AUTOCOMPLETE_COMPLETER_H
#define TAG_AUTOCOMPLETE_COMPLETER_H

#include <wx/textcompleter.h>
#include <wx/textctrl.h>

class ITagsModel;

/* ========================================================================= */
/* ======================= CTagAutocompleteCompleter ======================= */
/* ========================================================================= */
/* wxTextCompleter that queries ITagsModel::TagNamesMatchingPrefix per
   keystroke instead of materializing the full catalog into wx. */
/* ========================================================================= */
class CTagAutocompleteCompleter : public wxTextCompleterSimple
{
public:
	explicit CTagAutocompleteCompleter(ITagsModel* pTags);

	void GetCompletions(const wxString& sPrefix, wxArrayString& rRes) override;

private:
	ITagsModel* m_pTags;
};

/* Binds a heap-allocated completer; wxTextEntry takes ownership. No-op when
   pInput or pTags is null. */
void BindTagAutocomplete(wxTextCtrl* pInput, ITagsModel* pTags);

#endif
