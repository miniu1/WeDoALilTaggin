#ifndef FILE_DETAILS_VIEW_CONTROLLER_H
#define FILE_DETAILS_VIEW_CONTROLLER_H

#include "ViewController.h"
#include "UniqueGenericEntity.h"

class FileDetailsView;
class IModelProvider;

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
	void HandleAddTag();
	void HandleInterrogate();
	void HandleAddAttribute();
	void HandleAddEntity();
	void HandleShowImagePreview();
};

#endif
