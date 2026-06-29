#ifndef FILE_TAGS_PANEL_CONTROLLER_H
#define FILE_TAGS_PANEL_CONTROLLER_H

#include "ViewController.h"

#include "DeepDanbooru.h"

#include <wx/arrstr.h>
#include <wx/string.h>

class FileTagsPanel;
class Tag;
class IModelProvider;

/* ========================================================================= */
/* ======================== FileTagsPanelController ======================== */
/* ========================================================================= */
/* Controller for FileTagsPanel. Owns every decision the tag stripe used to
   make inline: validating typed input, rejecting duplicates, creating and
   registering tags (TagManager / DeepDanbooru), and persisting the change.
   The panel stays a passive view - its event handlers read widget state and
   forward the user's intent here; the controller mutates the model and tells
   the view to repopulate. */
/* ========================================================================= */
class FileTagsPanelController : public TypedController<FileTagsPanel>
{
public:
	using Base = TypedController<FileTagsPanel>;

	explicit FileTagsPanelController(FileTagsPanel* pPanel, IModelProvider* pModels);

	/* "Add Tag" button: pop the TagCreationForm and attach the resulting
	   tag(s) to the selected file. */
	void HandleAddTagViaForm();

	/* AI interrogate button: suggest tags and optionally add them. */
	void HandleInterrogate();

	/* Enter in the quick-input field: validate sTagValue, reject a value
	   already on the file, then create/register the tag and attach it. */
	void HandleQuickInputSubmit(const wxString& sTagValue);

	/* Delete key on the tag list: remove the tag at the list-box index
	   nSelection from the selected file (wxNOT_FOUND when nothing is selected)
	   and record the removal in the history manager. */
	void HandleRemoveTag(int nSelection);

	/* Catalog-wide tag names for the quick-input autocomplete. The view owns
	   applying these to its text control; the data lookup lives here. */
	wxArrayString BuildTagAutocompleteOptions() const;

private:
	/* Create/register/deep-danbooru a single tag value and attach it to the
	   selected file. Does NOT persist or repopulate (the caller batches that).
	   Returns the attached tag, or NULL on failure. */
	Tag* AddTagValueToFile(PFile pFile, const wxString& sTagValue);
	void ApplySuggestions(
		PFile pFile,
		const std::vector<DeepDanbooruTagSuggestion>& rSuggestions,
		const std::vector<DeepDanbooruTagSuggestion>* pAllForFeedback = NULL);
	void ApplyInterrogationSession(
		PFile pFile,
		const std::vector<DeepDanbooruTagSuggestion>& rAll,
		const std::vector<DeepDanbooruTagSuggestion>& rSelectedNew);
	static bool IsTagOnFile(PFile pFile, const std::string& sTag);
	void LogInterrogationFeedback(
		PFile pFile,
		const std::vector<DeepDanbooruTagSuggestion>& rAll,
		const std::vector<DeepDanbooruTagSuggestion>& rSelected);
};

#endif
