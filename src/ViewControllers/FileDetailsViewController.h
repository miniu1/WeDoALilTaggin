#ifndef FILE_DETAILS_VIEW_CONTROLLER_H
#define FILE_DETAILS_VIEW_CONTROLLER_H

#include "Ai/InterrogationTypes.h"
#include "File.h"
#include "Models/Thumbnail.h"
#include "ViewController.h"
#include "UniqueGenericEntity.h"

#include <wx/string.h>

#include <map>
#include <string>

class FileDetailsView;
class IModelProvider;
class Tag;
class wxTextCtrl;

/* ========================================================================= */
/* ======================== FileDetailsViewController ======================= */
/* ========================================================================= */
/* Controller for FileDetailsView. Dismissal goes through
   ViewController::HandleDismiss. Detail chips/actions call Handle* methods. */
/* ========================================================================= */
class FileDetailsViewController : public TypedController<FileDetailsView>
{
public:
	using Base = TypedController<FileDetailsView>;

	explicit FileDetailsViewController(FileDetailsView* pView, IModelProvider* pModels);

	void Init() override;

	void HandleNavigate(ENTITY_TYPE_T kind, PGenEntity pObj);
	/* Inline + chip commit: add tag by name (no modal). */
	void HandleQuickAddTag(const wxString& sTagValue);
	/* Remove pTag from the shown file and drop that tag's stored heatmap. */
	void HandleRemoveTag(PTag pTag);
	void HandleInterrogate();
	/* True when an AI model supports the shown file (Interrogate menu state). */
	bool CanInterrogate() const;
	/* Thumbnail (cover art / image / placeholder kind) for the shown file. */
	CThumbnail LoadThumbnail(PFile pFile) const;
	/* Inline + chip: name:value attribute when complete (no modal). */
	void HandleQuickAddAttribute(const wxString& sAttrInput);
	/* Inline + chip: attach existing entity by name, or create name-only. */
	void HandleQuickAddEntity(const wxString& sEntityName);
	void BindTagAutocomplete(wxTextCtrl* pInput);
	/* Image: in-app preview dialog. Video/Audio: OS default app (Explorer Open). */
	void HandleShowImagePreview();
	/* Launch Video/Audio with the Windows default handler. */
	void HandleOpenWithDefaultApp();
	/* True when the shown file is Video or Audio (external open makes sense). */
	bool CanOpenWithDefaultApp() const;
	void FetchHeatmapData(PFile pFile);
	void HandleTagHover(PTag pTag, bool bEnter);
	/* fImageU/fImageV are [0,1] coords within the displayed image. */
	void HandleImageHover(float fImageU, float fImageV, bool bInsideImage);

private:
	void ApplyHeatmapSessionToView();
	void ClearChipHighlights();

	std::map<std::string, CSpatialHeatmap> m_HeatmapSession;
	std::string                            m_sActiveHoverTag;
	unsigned int                           m_unLocalizeGeneration;
};

#endif
