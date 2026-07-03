#ifndef FILE_INFO_PANEL_CONTROLLER_H
#define FILE_INFO_PANEL_CONTROLLER_H

#include "ViewController.h"

class FileInfoPanel;
class IModelProvider;

/* ========================================================================= */
/* ======================== FileInfoPanelController ======================== */
/* ========================================================================= */
/* Controller for FileInfoPanel. Reserved for panel-level input behaviour;
   child stripes (FileTagsPanel, etc.) own their own controllers. */
/* ========================================================================= */
class FileInfoPanelController : public TypedController<FileInfoPanel>
{
public:
	using Base = TypedController<FileInfoPanel>;

	explicit FileInfoPanelController(FileInfoPanel* pPanel, IModelProvider* pModels = nullptr);
};

#endif
