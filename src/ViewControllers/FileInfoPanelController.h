#ifndef FILE_INFO_PANEL_CONTROLLER_H
#define FILE_INFO_PANEL_CONTROLLER_H

#include "ViewController.h"

class FileInfoPanel;
class IModelProvider;

/* ========================================================================= */
/* ======================== FileInfoPanelController ======================== */
/* ========================================================================= */
/* Controller for FileInfoPanel. Owns the panel's user-input behaviour - the
   prompt-and-mutate flows that turn a UI action into a change on the selected
   file. The panel stays a passive view: its event handlers forward the user's
   intent here, and the controller decides what to do (prompt, create the tag,
   mutate the file, refresh the panel). */
/* ========================================================================= */
class FileInfoPanelController : public TypedController<FileInfoPanel>
{
public:
	using Base = TypedController<FileInfoPanel>;

	explicit FileInfoPanelController(FileInfoPanel* pPanel, IModelProvider* pModels = nullptr);

	/* Prompt for a tag name, add it to the currently selected file, and
	   refresh the panel. No-op when no file is selected or the prompt is
	   cancelled / empty. */
	void HandleAddTagRequest();
};

#endif
