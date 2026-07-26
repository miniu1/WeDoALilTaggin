#include "TagAutocompleteCompleter.h"

#include "ITagsModel.h"

#include <string>
#include <vector>

CTagAutocompleteCompleter::CTagAutocompleteCompleter(ITagsModel* pTags)
	: m_pTags(pTags)
{
}

void CTagAutocompleteCompleter::GetCompletions(
	const wxString& sPrefix,
	wxArrayString&  rRes)
{
	rRes.Clear();

	if (NULL == m_pTags)
	{
	}
	else
	{
		const std::string sPrefixUtf8 = std::string(sPrefix.utf8_str());
		const std::vector<std::string> matches =
			m_pTags->TagNamesMatchingPrefix(sPrefixUtf8);
		for (size_t i = 0; i < matches.size(); ++i)
		{
			rRes.Add(wxString::FromUTF8(matches[i].c_str()));
		}
	}
}

void BindTagAutocomplete(wxTextCtrl* pInput, ITagsModel* pTags)
{
	if (NULL == pInput || NULL == pTags)
	{
	}
	else
	{
		pInput->AutoComplete(new CTagAutocompleteCompleter(pTags));
	}
}
