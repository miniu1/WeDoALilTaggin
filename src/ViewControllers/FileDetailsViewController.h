#ifndef FILE_DETAILS_VIEW_CONTROLLER_H
#define FILE_DETAILS_VIEW_CONTROLLER_H

#include "ViewController.h"

class FileDetailsView;
class IModelProvider;

/* ========================================================================= */
/* ======================== FileDetailsViewController ======================= */
/* ========================================================================= */
/* Controller for FileDetailsView. The view's dismiss intent (OK button) is
   handled by the inherited ViewController::Init, which pops the view off the
   ViewManager stack, so this controller needs no behaviour of its own.
   Mirrors TagDetailsViewController. */
/* ========================================================================= */
class FileDetailsViewController : public TypedController<FileDetailsView>
{
public:
	using Base = TypedController<FileDetailsView>;

	explicit FileDetailsViewController(FileDetailsView* pView, IModelProvider* pModels);

	void Init() override;

	void HandleAddTag();
	void HandleInterrogate();
	void HandleAddAttribute();
	void HandleAddEntity();
	void HandleShowImagePreview();
};

#endif
