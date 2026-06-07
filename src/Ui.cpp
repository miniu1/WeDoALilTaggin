/* wxWidgets Includes */
#include <wx/wx.h>
#include <wx/filedlg.h>
#include <wx/wfstream.h>
#include <wx/image.h>
#include <wx/bitmap.h>
#include <wx/string.h>
#include <wx/sizer.h>
#include <wx/grid.h>
#include <wx/colour.h>
#include <wx/brush.h>
#include <wx/event.h>
#include <wx/dialog.h>
#include <wx/arrstr.h>
#include <wx/statline.h>
#include <wx/stc/stc.h>
#include <wx/dnd.h>
#include <wx/settings.h>
#include <wx/utils.h>
#include <wx/weakref.h>
#include <wx/button.h>
#include <wx/textctrl.h>
#include <wx/srchctrl.h>
#include <wx/popupwin.h>
#include <wx/listbox.h>
#include <wx/wrapsizer.h>
#include <wx/dcbuffer.h>

#include <algorithm>
#include <vector>
#include <string>
#include <fstream>
#include <direct.h>
#include <format>
#include <functional>
#include <utility>

#include "Top.h"
#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"
#include "File.h"

#include "DeepDanbooru.h"

#include "HistoryManager.h"
#include "SearchEngine.h"
#include "SearchFilter.h"
#include "SearchResultsView.h"
#include "SearchResultsViewController.h"
#include "SearchWidgets.h"
#include "TagManager.h"
#include "TagViewerView.h"
#include "ViewManager.h"
#include "ViewLayout.h"

/* Panel declarations extracted into their own headers. FilesPanel,
   FileInfoPanel, FileTagsPanel, FileAttributesPanel, and FileEntitiesPanel
   have their own .cpp files; the helper widgets below (ImageViewer) still
   have their method bodies in this file but expose their declarations via
   headers so the extracted translation units can compose them. */
#include "UiIds.h"
#include "FilesPanel.h"
#include "FileInfoPanel.h"
#include "CatalogView.h"
#include "ImageViewer.h"

/* ========================================================================= */
/* ================================ Defines ================================ */
/* ========================================================================= */
#define LOGERR()

#define NEW_SCOPE


#define GUI_APP_TITLE        "Taggin"
#define GUI_NO_PARENT_WINDOW NULL

#define BUFFER_SIZE 128

/* Matches prior default window dimensions; frame cannot shrink below this. */
#define TAGGIN_FRAME_MIN_SIZE_DIM_PX   768
/* FILES_PANEL_THUMB_* layout constants now live in UiIds.h (shared with
   FilesPanel.cpp). */

#define DEEPDANBOORU_DATABASE_TABLE_NAME "posts"
#define DEEPDANBOORU_DATABASE_SELECT_SQL_QUERY(filename_no_ext) "SELECT * FROM " DEEPDANBOORU_DATABASE_TABLE_NAME " WHERE md5='" + filename_no_ext + "';"

#define PYTHON_PATH "G:\\SD\\stable-diffusion-webui\\venv\\Scripts\\python.exe"


/* NEW_FILES_FILEPATH now lives in UiIds.h (shared with FilesPanel.cpp). */

using namespace std;

/* GUI_IDS and GUI_FILE_COMMANDS enums now live in UiIds.h (shared with
   FilesPanel.cpp / FileInfoPanel.cpp). */

/* ========================================================================= */
/* ============================== Prototypes =============================== */
/* ========================================================================= */
bool DeepDanbooruTrain(void);
wxArrayString DeepDanbooruInterrogateCLIPOnImage(PFile file);
wxArrayString InterrogateCLIPOnImage(PFile file);

//PFile   GetFile(const PFile pFile);

PEntity GetEntity(const PEntity pEntity);
PEntity GetEntity(const REntity rEntity);
PEntity GetEntity(const std::string& rEntityName);
PEntity GetEntity(const wxString& rEntityName);
PAttr   GetAttribute(const PAttr pAttr);
PAttr   GetAttribute(const RAttr rAttr);
PAttr   GetAttribute(const std::string& rAttrName);
PAttr   GetAttribute(const wxString& rAttrName);
PTag    GetTag(const PTag pTag);
PTag    GetTag(const RTag rTag);
PTag    GetTag(const std::string& rTag);
PTag    GetTag(const wxString& rTag);
Tag*    GetTag(const unsigned char* pszTagName);

Tag*    GetTagById(const ENTITY_ID_T unTagId);
Attr*   GetAttrById(const ENTITY_ID_T unAttrId);
Entity* GetEntityById(const ENTITY_ID_T unEntityId);

PTag    CreateTag(PTag pTag);
PTag    CreateTag(RTag rTag);
PTag    CreateTag(std::string& rTag);
PTag    CreateTag(wxString& rTag);
PAttr   CreateAttribute(PAttr pAttr);
PAttr   CreateAttribute(RAttr rAttr);
PAttr   CreateAttribute(std::string& rAttrName, std::vector<PTag>& rAttrVals);
PAttr   CreateAttribute(std::string& rAttrName, std::vector<std::string*>& rAttrVals);
PAttr   CreateAttribute(std::string& rAttrName, std::vector<wxString*>& rAttrVals);
PAttr   CreateAttribute(wxString& rAttrName, std::vector<PTag>& rAttrVals);
PAttr   CreateAttribute(PTag pAttrName, std::vector<PTag>& rAttrVals);
PAttr   CreateAttribute(RTag rAttrName, std::vector<PTag>& rAttrVals);
PEntity CreateEntity(PTag pTag);
PEntity CreateEntity(PTag pTag);
PEntity CreateEntity(PTag pTag);

/* ========================================================================= */
/* ============================== Definitions ============================== */
/* ========================================================================= */

/* Runs a shell one-liner, captures stdout (line-wise), and avoids flashing a
   console on Windows (unlike _popen).

   On Windows, wxExecute uses CreateProcess, which does not run through the
   shell, so a line starting with "CD" or using "&&" is invalid (the first
   token must be a real .exe), producing Win32 error 2. The legacy _popen
   path used cmd.exe implicitly; we run "cmd.exe /C \"...\"" with inner quotes
   doubled per cmd rules. */
static long RunCommandCaptureStdoutLinesHidden(const std::string& command, wxArrayString& outLines)
{
	wxString inner(command.c_str(), wxMBConvUTF8());
#if defined(_WIN32)
	wxString safe = inner;
	safe.Replace(wxS("\""), wxS("\"\""));
	const wxString wxCmd = wxString(wxS("cmd.exe /C \"")) + safe + wxS("\"");
	return wxExecute(wxCmd, outLines, wxEXEC_HIDE_CONSOLE);
#else
	return wxExecute(inner, outLines, wxEXEC_HIDE_CONSOLE);
#endif
}

bool DeepDanbooruTrain(void)
{
	const std::string sCommand =
		// In order to use DeepDanbooru without weird problems, must CD to its directory first
		"CD /D " DEEPDANBOORU_ROOT_DIR " && "
		// Python interpreter
		PYTHON_PATH " "
		// Python interpreter flags
		"-m "
		// DeepDanbooru module to execute
		"deepdanbooru "
		// DeepDanbooru command to execute
		"train-project " 
		// Command arguments
		DEEPDANBOORU_PROJECT_NAME;

	wxArrayString dummy;
	const long nRc = RunCommandCaptureStdoutLinesHidden(sCommand, dummy);
	if (nRc < 0)
	{
		wxLogError("Failed to start DeepDanbooru training process.");
		return false;
	}
	return true;
}

wxArrayString DeepDanbooruInterrogateCLIPOnImage(PFile file)
{
	// Gather list of suggested tags from CLIP
	wxArrayString tagsArray;
	std::string interrogatedTags   = "";
	std::string interrogatedTag    = "";
	std::string interrogatedTagConfidence = "";
	std::string temp;

	const std::string command =
		// In order to use DeepDanbooru without weird problems, must CD to its directory first
		"CD /D " DEEPDANBOORU_ROOT_DIR " && "
		// Python interpreter
		PYTHON_PATH " "
		// Python interpreter flags
		"-m "
		// DeepDanbooru module to execute
		"deepdanbooru "
		// DeepDanbooru command to execute
		"evaluate " +
		// Command arguments
		// Path to image file
		file->GetFilePath() + " " +
		// Path to project
		"--project-path " DEEPDANBOORU_PROJECT_NAME " "
		"--allow-folder";

	wxArrayString outLines;
	if (RunCommandCaptureStdoutLinesHidden(command, outLines) < 0)
	{
		wxLogError("Failed to start DeepDanbooru to interrogate image.");
		return tagsArray;
	}

	/* Match previous fgets/ pipe behaviour: ignore the first 4 output lines. */
	for (size_t nLine = 4; nLine < outLines.GetCount(); nLine++)
	{
		temp = std::string(outLines[nLine].utf8_str());
		if (temp.empty())
		{
			continue;
		}
		interrogatedTag = temp.substr(temp.find(")") + 2);
		interrogatedTags += interrogatedTag;
		// TODO: Want to create an explict association between a file's tag and its confidence value
		// TODO: trim whitespace and then convert to float
		// TODO: move this over to tag creation
		interrogatedTagConfidence = temp.substr(temp.find("(") + 1, temp.find(")") - 1);
		tagsArray.Add(wxString(interrogatedTag.c_str(), wxMBConvUTF8()));
	}
	wxString newStr(interrogatedTags);
	wxLogMessage("interrogation results: %s", newStr);

	return tagsArray;
}

#define DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN 2
bool CopyFileToDeepDanbooruTrainingDirectory(PFile pFile)
{
	bool bRet = false;
	// Check to see if the file needs to be added to the DeepDanbooru database images directory
	// Take the first two letters of the filename
	char cszTwoLetterPrefix[DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN + 1] = { '\0' };
	const std::string sFilePath = pFile->GetFilePath();
	const std::string sFileName = sFilePath.substr(sFilePath.rfind(PATH_DELIMITOR) + 1);

	// This will only copy, at most, the first 2 characters of the filename into a temporary buffer
	strncpy_s(
		cszTwoLetterPrefix, 
		sizeof(cszTwoLetterPrefix), 
		sFileName.c_str(),
		(sFileName.size() >= DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN ? DEEPDANBOORU_IMAGE_FOLDER_NAME_LEN : sFileName.size())
	);

	std::string sDeepDanbooruImageFilePath = "C:\\Users\\nil\\PycharmProjects\\ai_adven\\train\\images\\" + 
		std::string(cszTwoLetterPrefix) + "\\" + sFileName;
	FILE* pDeepDanbooruImageFile = fopen(sDeepDanbooruImageFilePath.c_str(), "r");
	if (NULL == pDeepDanbooruImageFile)
	{
		// Need to copy the image over to the DeepDanbooru project directory then
		std::ifstream src(sFilePath, std::ios::binary);

		// This seems like windows specific code
		// TODO: make linux code for this as well
		if (_mkdir(
			sDeepDanbooruImageFilePath.substr(
				0, sDeepDanbooruImageFilePath.rfind(PATH_DELIMITOR)
			).c_str())
		)
		{
			switch (errno)
			{
				case ENOENT:
					wxLogError(
						"Failed to create directory for file [%s]", 
						sDeepDanbooruImageFilePath
					);
					break;

				case EEXIST:
					bRet = true;

				default:
					break;
			}
		}
		
		{
			std::ofstream dst(sDeepDanbooruImageFilePath, std::ios::binary);
			if (!dst)
			{
				wxLogError("Failed to open output stream for file %s", sDeepDanbooruImageFilePath);
			}
			else
			{
				dst << src.rdbuf();
				bRet = true;
			}
			
		}
		
	}
	else
	{
		fclose(pDeepDanbooruImageFile);
		bRet = true;
	}

	return bRet;
}

wxArrayString InterrogateCLIPOnImage(PFile file)
{
	// Gather list of suggested tags from CLIP
	wxArrayString tagsArray;
	std::string interrogatedTags = "";
	std::string interrogatedTag = "";
	std::string interrogatedTagConfidence = "";
	std::string temp;

	const std::string command =
		// Python interpreter
		"G:\\SD\\stable-diffusion-webui\\venv\\Scripts\\python.exe "
		// Python source file to execute
		"C:\\Users\\nil\\PycharmProjects\\ai_adven\\clip_interrogator.py "
		// Program arguments
		"--action interrogate --image_path " +
		// Path to image file
		file->GetFilePath();

	wxArrayString outLines;
	if (RunCommandCaptureStdoutLinesHidden(command, outLines) < 0)
	{
		wxLogError("Failed to start CLIP interrogator for image.");
		return tagsArray;
	}

	for (size_t nLine = 0; nLine < outLines.GetCount(); nLine++)
	{
		temp = std::string(outLines[nLine].utf8_str());
		interrogatedTag = temp.substr(0, temp.find(" |"));
		interrogatedTags += temp.substr(0, temp.find(" |"));
		// TODO: Want to create an explict association between a file's tag and its confidence value
		// TODO: trim whitespace and then convert to float
		// TODO: move this over to tag creation
		interrogatedTagConfidence = temp.substr(temp.find("|"), temp.size());
		tagsArray.Add(wxString(interrogatedTag.c_str(), wxMBConvUTF8()));
	}
	wxString newStr(interrogatedTags);
	wxLogMessage("interrogation results: %s", newStr);

	return tagsArray;
}

PEntity GetEntity(const PEntity pEntity)
{
	Entity* pEntityRet = NULL;
	
	if (NULL != pEntity)
	{
		pEntityRet = GetEntity(*pEntity);
	}
	
	return pEntityRet;
}

Entity* GetEntity(const REntity rEntity)
{
	Entity* pEntityRet = NULL;

	const std::vector<PEntity>& entities = TagManager::instance().entities();
	for (auto it = entities.cbegin(); it != entities.cend(); it++)
	{
		if (*(*it) == rEntity)
		{
			pEntityRet = (*it);
			break;
		}
	}

	return pEntityRet;
}

PEntity GetEntity(const std::string rEntityName)
{
	PEntity pEntityRet = NULL;

	const std::vector<PEntity>& entities = TagManager::instance().entities();
	for (auto it = entities.cbegin(); it != entities.cend(); it++)
	{
		if (*(*it)->getAttribute("name")->getName() == rEntityName)
		{
			pEntityRet = (*it);
			break;
		}
	}

	return pEntityRet;
}

PAttr GetAttribute(const PAttr pAttribute)
{
	PAttr pAttrRet = NULL;

	if (NULL != pAttribute)
	{
		pAttrRet = GetAttribute(*pAttribute);
	}

	return pAttrRet;
}

PAttr GetAttribute(const RAttr rAttribute)
{
	PAttr pAttrRet = NULL;

	const std::vector<PAttr>& attributes = TagManager::instance().attributes();
	for (auto it = attributes.cbegin(); it != attributes.cend(); it++) 
	{
		if (*(*it) == rAttribute) 
		{
			pAttrRet = (*it);
			break;
		}
	}

	return pAttrRet;
}

PAttr GetAttribute(const std::string& rAttrName)
{
	PAttr pAttrRet = NULL;

	const std::vector<PAttr>& attributes = TagManager::instance().attributes();
	for (auto it = attributes.cbegin(); it != attributes.cend(); it++)
	{
		if (*(*it)->getName() == rAttrName)
		{
			pAttrRet = (*it);
			break;
		}
	}

	return pAttrRet;
}

PTag GetTag(const PTag pTag)
{
	PTag pTagRet = NULL;

	if (NULL != pTag)
	{
		pTagRet = GetTag(*pTag);
	}

	return pTagRet;
}

PTag GetTag(const RTag rTag)
{
	PTag pTagRet = NULL;

	for (auto it = TagManager::instance().tags().cbegin(); it != TagManager::instance().tags().cend(); it++)
	{
		if (*(*it) == rTag)
		{
			pTagRet = (*it);
			break;
		}
	}

	return pTagRet;
}

PTag GetTag(const std::string& rTagName)
{
	PTag pTagRet = NULL;

	for (auto it = TagManager::instance().tags().cbegin(); it != TagManager::instance().tags().cend(); it++)
	{
		// Tags have an == operator for std::string
		if (*(*it) == rTagName)
		{
			pTagRet = (*it);
			break;
		}
	}

	return pTagRet;
}

Tag* GetTag(const unsigned char* pszTagName)
{
	Tag* pTagRet = NULL;

	if (NULL != pszTagName)
	{
		pTagRet = GetTag(std::string((const char*) pszTagName));
	}

	return pTagRet;
}

Tag* GetTagById(const ENTITY_ID_T unTagId)
{
	Tag* pTagRet = NULL;

	for (auto it = TagManager::instance().tags().cbegin(); it != TagManager::instance().tags().cend(); it++)
	{
		if ((*it)->GetId() == unTagId)
		{
			pTagRet = (*it);
			break;
		}
	}

	return pTagRet;
}

Attr* GetAttrById(const ENTITY_ID_T unAttrId)
{
	return TagManager::instance().getAttributeById(unAttrId);
}

Entity* GetEntityById(const ENTITY_ID_T unEntityId)
{
	return TagManager::instance().getEntityById(unEntityId);
}

Tag* CreateTag(Tag& rTag)
{
	return CreateTag(&rTag);
}

// TODO: Not sure if a copy should be made here
Tag* CreateTag(Tag* pTag)
{
	Tag* pTagRet = NULL;

	pTagRet = GetTag(pTag);
	if (NULL == pTagRet)
	{
		TagManager::instance().addTag(pTag);
		pTagRet = pTag;

		TagManager::instance().SaveTagToDatabase(pTag);
	}

	return pTagRet;
}

/**
 * This function either creates a new tag if it doesn't already exist and returns it, 
 * or it returns the address to the tag if it already exists.
 */
Tag* CreateTag(std::string sTag)
{
	Tag* pTagRet = NULL;
	
	pTagRet = GetTag(sTag);
	if (NULL == pTagRet)
	{
		pTagRet = CreateTag(new Tag(sTag));
	}

	return pTagRet;
}

PAttr CreateAttribute(PAttr pAttr)
{
	PAttr pAttrRet = NULL;

	pAttrRet = GetAttribute(pAttr);
	if (NULL == pAttrRet)
	{
		TagManager::instance().addAttribute(pAttr);
		pAttrRet = pAttr;
	}

	return pAttrRet;
}

PAttr CreateAttribute(PTag pAttrName, std::vector<PTag>& rAttrVals)
{
	PAttr pAttrRet = NULL;
	PAttr pTempAttr = NULL;

	pTempAttr = new Attr(pAttrName, rAttrVals);
	pAttrRet = GetAttribute(pTempAttr);
	if (NULL == pAttrRet)
	{
		TagManager::instance().addAttribute(pTempAttr);
		pAttrRet = pTempAttr;
	}
	else
	{
		delete pTempAttr;
		pTempAttr = NULL;
	}

	return pAttrRet;
}

/* ========================================================================= */
/* ============================== ImageViewer ============================== */
/* ========================================================================= */
/* Declaration in ImageViewer.h (included above); method bodies follow. */

IMPLEMENT_DYNAMIC_CLASS(ImageViewer, wxPanel);

BEGIN_EVENT_TABLE(ImageViewer, wxPanel)

	EVT_PAINT(ImageViewer::PaintEvent)
	EVT_SIZE(ImageViewer::OnSize)

END_EVENT_TABLE()

ImageViewer::ImageViewer(wxWindow* parent) : BaseView(parent), m_bSelected(false)
{
	SetCanFocus(true);
}

ImageViewer::ImageViewer() : ImageViewer(NULL)
{

}

void ImageViewer::SetImage(wxString filename, wxBitmapType format)
{
	m_image.LoadFile(filename, format);
}

void ImageViewer::SetFile(PFile pNewFile)
{
	m_pFile = pNewFile;
}

PFile ImageViewer::GetFile()
{
	return m_pFile;
}

void ImageViewer::SetSelected(bool bSelected)
{
	if (m_bSelected == bSelected)
	{
		return;
	}
	m_bSelected = bSelected;
	Refresh();
}

void ImageViewer::Render(wxDC& dc)
{
	int nWidth  = 0;
	int nHeight = 0;
	dc.GetSize(&nWidth, &nHeight);
	if (nWidth < 1 || nHeight < 1)
	{
		return;
	}
	if (!m_image.IsOk())
	{
		dc.SetTextForeground(*wxRED);
		dc.DrawText("Could not load image (missing path or bad file).", 8, 8);
		return;
	}

	const int imgW = m_image.GetWidth();
	const int imgH = m_image.GetHeight();
	if (imgW < 1 || imgH < 1)
	{
		return;
	}

	const double scaleW = static_cast<double>(nWidth) / static_cast<double>(imgW);
	const double scaleH = static_cast<double>(nHeight) / static_cast<double>(imgH);
	const double scale = (scaleW < scaleH) ? scaleW : scaleH;
	int drawW = static_cast<int>(static_cast<double>(imgW) * scale + 0.5);
	int drawH = static_cast<int>(static_cast<double>(imgH) * scale + 0.5);
	if (drawW < 1)
	{
		drawW = 1;
	}
	if (drawH < 1)
	{
		drawH = 1;
	}
	if (drawW > nWidth)
	{
		drawW = nWidth;
	}
	if (drawH > nHeight)
	{
		drawH = nHeight;
	}

	dc.SetBrush(wxBrush(GetBackgroundColour()));
	dc.SetPen(*wxTRANSPARENT_PEN);
	dc.DrawRectangle(0, 0, nWidth, nHeight);

	bitmapImg = wxBitmap(m_image.Scale(drawW, drawH));
	if (!bitmapImg.IsOk())
	{
		return;
	}
	const int x = (nWidth - drawW) / 2;
	const int y = (nHeight - drawH) / 2;
	dc.DrawBitmap(bitmapImg, x, y, true);

	if (m_bSelected)
	{
		const int nPad = 0;
		wxPen pen(wxSystemSettings::GetColour(wxSYS_COLOUR_HIGHLIGHT), 3, wxPENSTYLE_SOLID);
		dc.SetPen(pen);
		dc.SetBrush(*wxTRANSPARENT_BRUSH);
		dc.DrawRectangle(
			nPad,
			nPad,
			nWidth - 2 * nPad,
			nHeight - 2 * nPad
		);
	}
}

void ImageViewer::PaintEvent(wxPaintEvent& event)
{
	wxPaintDC dc(this);
	Render(dc);
}

void ImageViewer::PaintNow()
{
	wxClientDC dc(this);
	Render(dc);
}

void ImageViewer::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}

#define ASCII_ESC_KEY 27
void ImageViewer::OnKeyPressed(wxKeyEvent& event)
{
	if (event.GetKeyCode() == ASCII_ESC_KEY)
	{
		// Dismiss the viewer

	}
}

void ImageViewer::OnClick(wxMouseEvent& rEvent)
{
	wxLogMessage("Clicked!");
	wxObject* object = rEvent.GetEventObject();
	wxClassInfo* classInfo = object->GetClassInfo();
	wxClassInfo* thisClassInfo = GetClassInfo();
	if (object->IsKindOf(thisClassInfo))
	{
		wxLogMessage("Clicked on ImageViewer!");
	}
}

/* ========================================================================= */
/* =============================== Thumbnail =============================== */
/* ========================================================================= */
class Thumbnail : public BaseView
{
	DECLARE_DYNAMIC_CLASS(Thumbnail);

private:
	File* m_pFile;
	wxImage m_Image;
	wxBitmap m_BitmapImg;

public:
	Thumbnail(wxWindow* parent);
	Thumbnail();

	void PaintEvent(wxPaintEvent& event);
	void PaintNow();
	void Render(wxDC& dc);
	void OnSize(wxSizeEvent& event);
	void OnKeyPressed(wxKeyEvent& event);
	void OnClick(wxMouseEvent& rEvent);

	void SetImage(wxString filename, wxBitmapType format);
	void SetFile(PFile newFile);
	PFile GetFile();

	DECLARE_EVENT_TABLE();
};

IMPLEMENT_DYNAMIC_CLASS(Thumbnail, wxPanel);

BEGIN_EVENT_TABLE(Thumbnail, wxPanel)

EVT_PAINT(Thumbnail::PaintEvent)
EVT_SIZE(Thumbnail::OnSize)

END_EVENT_TABLE()

Thumbnail::Thumbnail(wxWindow* parent) 
: BaseView(parent)
, m_pFile(NULL)
{

}

Thumbnail::Thumbnail() : Thumbnail(NULL)
{

}

void Thumbnail::SetImage(wxString filename, wxBitmapType format)
{
	m_Image.LoadFile(filename, format);
}

void Thumbnail::SetFile(PFile newFile)
{
	m_pFile = newFile;
}

PFile Thumbnail::GetFile()
{
	return m_pFile;
}

void Thumbnail::Render(wxDC& dc)
{
	int width  = 0;
	int height = 0;
	dc.GetSize(&width, &height);
	if (width < 1 || height < 1)
	{
		return;
	}
	if (!m_Image.IsOk())
	{
		return;
	}

	m_BitmapImg = wxBitmap(m_Image.Scale(width, height));
	if (!m_BitmapImg.IsOk())
	{
		return;
	}
	dc.DrawBitmap(m_BitmapImg, 0, 0);
}

void Thumbnail::PaintEvent(wxPaintEvent& event)
{
	wxPaintDC dc(this);
	Render(dc);
}

void Thumbnail::PaintNow()
{
	wxClientDC dc(this);
	Render(dc);
}

void Thumbnail::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}

#define ASCII_ESC_KEY 27
void Thumbnail::OnKeyPressed(wxKeyEvent& event)
{
	if (event.GetKeyCode() == ASCII_ESC_KEY)
	{
		// Dismiss the viewer

	}
}

void Thumbnail::OnClick(wxMouseEvent& rEvent)
{
	wxLogMessage("Clicked!");
	wxObject* object = rEvent.GetEventObject();
	wxClassInfo* classInfo = object->GetClassInfo();
	wxClassInfo* thisClassInfo = GetClassInfo();
	if (object->IsKindOf(thisClassInfo))
	{
		wxLogMessage("Clicked on Thumbnail!");
	}
}

/* ========================================================================= */
/* ============================== TagginFrame ============================== */
/* ========================================================================= */

/* FilesPanel::BuildInlineSearchBar / OnFilterIconClicked now live in
   FilesPanel.cpp. */

class TagginFrame : public wxFrame
{
public:
	TagginFrame(wxWindow* parent);

	/** Highlight the given thumbnail. Forwards into the catalog view; kept
	    on the frame because TagginApp's global click handler talks to the
	    frame, not the catalog. */
	void SetSelectedImageViewer(ImageViewer* pViewer);

	/** Same as a successful File -> Add File for one path (used from menu and
	    drag-and-drop). Forwards to the catalog view. */
	void AddFileFromPath(const wxString& path);

private:
	void OnAddFile           (wxCommandEvent& rEvent);
	void OnExit              (wxCommandEvent& rEvent);
	void OnAbout             (wxCommandEvent& rEvent);
	void OnClick             (wxMouseEvent&   rEvent);
	void OnEnter             (wxMouseEvent&   rEvent);
	void OnTrainDeepDanbooru (wxCommandEvent& rEvent);
	void OnCharHook          (wxKeyEvent&     rEvent);
	void OnUndo              (wxCommandEvent& rEvent);
	void OnRedo              (wxCommandEvent& rEvent);
	/* Drives the enabled state of the Edit > Undo / Redo menu items. */
	void OnUpdateUndo        (wxUpdateUIEvent& rEvent);
	void OnUpdateRedo        (wxUpdateUIEvent& rEvent);

	/* Switch to the single-tag detail view (TagViewerView) for pTag. No-op for
	   a NULL tag. Used by both the global search bar's suggestion popup and
	   the SearchResultsView tag rows. */
	void ShowTagViewer(PTag pTag);

	// TODO: ideally the frame doesn't own any views. if it needs to modify or update a view, a message should be sent instead.
	/* Frame owns only frame-level chrome now: the menu bar (+ handlers), the
	   status bar, and the application-wide search bar. The content views and
	   their shared sizer slot are owned by ViewLayout; the frame reaches the
	   concrete views only through that single owner (no cached duplicates) via
	   the Catalog() / Results() accessors below. */
	CatalogView*       Catalog() const
	{
		return (NULL != m_pLayout) ? m_pLayout->GetCatalogView() : NULL;
	}
	SearchResultsView* Results() const
	{
		return (NULL != m_pLayout) ? m_pLayout->GetSearchResultsView() : NULL;
	}

	SearchBarPanel*    m_pSearchBarPanel;
	ViewLayout*        m_pLayout;
};

/* CatalogView is declared in CatalogView.h (included above) and implemented
   in CatalogView.cpp. */

/* Drop target installed on the frame as a fallback for drops that land on
   chrome outside the catalog (e.g. the search bar row); it forwards to
   CatalogView::AddFileFromPath. The catalog's own panels install their own
   drop targets internally. */
class TagginFileDropTarget : public wxFileDropTarget
{
public:
	explicit TagginFileDropTarget(CatalogView* pCatalog) : m_pCatalog(pCatalog) {}

	bool OnDropFiles(wxCoord x, wxCoord y, const wxArrayString& filenames) override
	{
		if (NULL == m_pCatalog)
		{
			return false;
		}
		for (size_t i = 0; i < filenames.GetCount(); i++)
		{
			m_pCatalog->AddFileFromPath(filenames[i]);
		}
		return true;
	}

private:
	CatalogView* m_pCatalog;
};


void TagginFrame::SetSelectedImageViewer(ImageViewer* pViewer)
{
	CatalogView* const pCatalog = Catalog();
	if (NULL != pCatalog)
	{
		pCatalog->SetSelectedImageViewer(pViewer);
	}
}

void TagginFrame::OnEnter(wxMouseEvent& rEvent)
{
	wxLogMessage("Mouse motion detected!");
}

void TagginFrame::OnClick(wxMouseEvent& rEvent)
{
	wxLogMessage("Mouse click detected!");
}

void TagginFrame::OnExit(wxCommandEvent& rEvent)
{
	Close(true);
}

void TagginFrame::OnAbout(wxCommandEvent& rEvent)
{
	wxMessageBox(
		"We do a lil' Taggin here", 
		"About Taggin", 
		(wxOK | wxICON_INFORMATION)
	);
}

#define DEFAULT_DIR ""
#define DEFAULT_FILE ""
#define DEFAULT_WILDCARD "*"
void TagginFrame::AddFileFromPath(const wxString& path)
{
	CatalogView* const pCatalog = Catalog();
	if (NULL != pCatalog)
	{
		pCatalog->AddFileFromPath(path);
	}
}

void TagginFrame::OnAddFile(wxCommandEvent& rEvent)
{
	wxFileDialog addFileDialog(
		this, 
		_("Add a file"), 
		DEFAULT_DIR, 
		DEFAULT_FILE, 
		DEFAULT_WILDCARD, 
		(wxFD_OPEN | wxFD_FILE_MUST_EXIST)
	);
	if (addFileDialog.ShowModal() == wxID_CANCEL)
	{
		wxLogInfo("User cancelled file selection");
	}
	else
	{
		AddFileFromPath(addFileDialog.GetPath());
	}
}

void TagginFrame::OnCharHook(wxKeyEvent& rEvent)
{
	/* Frame-level hook: defer the catalog-specific keys (Delete + arrow
	   navigation) to the catalog view, which self-guards on focus. */
	bool bSkipEvent = true;

	// TODO: ideally the frame has no knowledge of any concrete views, some sort of routing mechanism should be in place to 
	//       trickle the event down to the appropriate view
	CatalogView* const pCatalog = Catalog();
	if (NULL != pCatalog && pCatalog->HandleCharHook(rEvent))
	{
		bSkipEvent = false;
	}

	if (bSkipEvent)
	{
		rEvent.Skip();
	}
}

void TagginFrame::OnTrainDeepDanbooru(wxCommandEvent& rEvent)
{
	// Read a list of filepaths which should be saved to a file
	// This list should represent all new or updated files that were 
	// added by the user and not yet added to the deepdanbooru training 
	// environment
	std::vector<PFile>* pNewFiles = CDeepDanbooruManager::instance().GetNewFiles();

	if (NULL == pNewFiles)
	{
		wxLogError("List of new tags for DeepDanbooru is NULL!");
	}
	else
	{
		// Ensure each new file read exists in the training directory. 
		// Copy the file over if not. Need to respect the directory rules 
		// for storing files in the training directory (must be contained 
		// within "images" directory, and must be directly contained a folder 
		// containing the first two characters of its filename
		File* pCurrentNewFile = NULL;
		for (int i = 0; i < pNewFiles->size(); i++)
		{
			pCurrentNewFile = pNewFiles->at(i);
			if (NULL == pCurrentNewFile)
			{
				wxLogError("File returned is NULL!");
			}
			else
			{
				if (!CopyFileToDeepDanbooruTrainingDirectory(pCurrentNewFile))
				{
					wxLogError("Failed to copy file [%s] to DeepDanbooru training directory!", pCurrentNewFile->GetFilePath());
				}
			}
		}

		// Add the file to the deepdanbooru database, this will include 
		// creating a new record in the "posts" table if the file doesn't 
		// already exist in the following format:
		//   id (auto increment), md5 (md5 hash or just the filename), 
		//     ext (file extension; jpg, png, webp, etc.), tag_string (
		//       which is just a long string of all tags for the file, 
		//         delimited by spaces), tag_count_general (not sure)
		// If the file already exists, simply update the tags_string field
		for (int i = 0; i < pNewFiles->size(); i++)
		{
			DeepDanbooruAddFileToDatabase(pNewFiles->at(i));
		}

		// After adding new files, clear them from memory
		pNewFiles->clear();
	}
	
	// Add new tags to the deepdanbooru project tags.txt file if 
	// needed
	// TODO: training an existing model file with a different number 
	//       tags defined in tags.txt will throw an error during 
	//       training. This is because the dimensions of the old 
	//       model and the new model to be trained would be different,
	//       and the current training software does not like that
	// TODO: Need to find a way to remedy this. Ideally 
	//       want to be able to take a previously trained model and 
	//       train it on an additional set of images and tags
	std::vector<PTag>* pNewTags = CDeepDanbooruManager::instance().GetNewTags();
	if (NULL == pNewTags)
	{
		wxLogError("List of new tags for DeepDanbooru is NULL!");
	}
	else
	{
		for (int i = 0; i < pNewTags->size(); i++)
		{
			DeepDanbooruAddTagToTagsTextFileIfNotExist(pNewTags->at(i));
		}

		// Clear memory of new tags after adding them to DeepDanbooru environment
		pNewTags->clear();
	}
	
	// Finally, invoke the training python program
	DeepDanbooruTrain();
}

// This is the actual main window frame
TagginFrame::TagginFrame(wxWindow* parent) : wxFrame(parent, wxID_ANY, GUI_APP_TITLE)
{
	const wxSize defaultFrame(TAGGIN_FRAME_MIN_SIZE_DIM_PX, TAGGIN_FRAME_MIN_SIZE_DIM_PX);
	SetMinSize(defaultFrame);
	SetSize(defaultFrame);

	/* Match the child panels' background so the padding around the divider
	   line does not show the default (gray) frame background as a band. */
	SetBackgroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW));

	m_pLayout = NULL;

	wxMenu* pMenuFile = new wxMenu();
	pMenuFile->Append(GUI_ID_ADD_FILE, "&Add File");
	pMenuFile->AppendSeparator();
	pMenuFile->Append(wxID_EXIT);

	/* Standard Edit menu - using the wxID_UNDO / wxID_REDO stock IDs picks
	   up the platform's default labels and keyboard shortcuts (Ctrl+Z /
	   Ctrl+Y on Windows). */
	wxMenu* pMenuEdit = new wxMenu();
	pMenuEdit->Append(wxID_UNDO, "&Undo\tCtrl+Z");
	pMenuEdit->Append(wxID_REDO, "&Redo\tCtrl+Y");

	wxMenu* pMenuTrain = new wxMenu();
	pMenuTrain->Append(GUI_ID_TRAIN_DEEPDANBOORU, "&Train DeepDanbooru");
	
	wxMenu* pMenuHelp = new wxMenu();
	pMenuHelp->Append(wxID_ABOUT);

	wxMenuBar* pMenuBar = new wxMenuBar();
	pMenuBar->Append(pMenuFile, "&File");
	pMenuBar->Append(pMenuEdit, "&Edit");
	pMenuBar->Append(pMenuTrain, "&Train");
	pMenuBar->Append(pMenuHelp, "&Help");

	SetMenuBar(pMenuBar);

	CreateStatusBar();
	SetStatusText("We do a lil' Taggin");

	Bind(wxEVT_MENU, &TagginFrame::OnAddFile, this, GUI_ID_ADD_FILE);
	Bind(wxEVT_MENU, &TagginFrame::OnTrainDeepDanbooru, this, GUI_ID_TRAIN_DEEPDANBOORU);
	Bind(wxEVT_MENU, &TagginFrame::OnAbout, this, wxID_ABOUT);
	Bind(wxEVT_MENU, &TagginFrame::OnExit,  this, wxID_EXIT);
	Bind(wxEVT_MENU, &TagginFrame::OnUndo,  this, wxID_UNDO);
	Bind(wxEVT_MENU, &TagginFrame::OnRedo,  this, wxID_REDO);
	Bind(wxEVT_UPDATE_UI, &TagginFrame::OnUpdateUndo, this, wxID_UNDO);
	Bind(wxEVT_UPDATE_UI, &TagginFrame::OnUpdateRedo, this, wxID_REDO);
	Bind(wxEVT_CHAR_HOOK, &TagginFrame::OnCharHook, this);

	/* Top-of-frame bar is a generic application-wide search input - it does
	   not filter the FilesPanel, so it does not need chips either. The bar
	   owns its own submit/cancel handling (and popup dismissal); we wire its
	   OnSubmit / OnCancel messages to the ViewManager once that exists, just
	   after the outer sizer is built below. */
	// TODO: create a toolbar and put this inside it.
	m_pSearchBarPanel = new SearchBarPanel(this, /*bEnableChips=*/false);

	/* The content views (catalog, search results) and their shared sizer slot
	   are owned by ViewLayout. It builds every view (through ViewFactory)
	   parented to this frame; the frame reaches them only through the layout
	   (via Catalog() / Results()) rather than caching its own pointers. */
	m_pLayout = new ViewLayout(this);
	m_pLayout->Init();

	SearchResultsView* const pResults = Results();
	if (NULL != pResults)
	{
		/* Result-row behaviour (Tag drill-in, File self-deactivate) lives in
		   the SearchResultsViewController now. The frame only supplies the
		   cross-view glue: jumping to the picked file in the catalog once the
		   results view has popped itself off the stack. */
		SearchResultsViewController* const pResultsController =
			pResults->GetResultsController();
		if (NULL != pResultsController)
		{
			pResultsController->SetOnFileActivated(
				[this](PFile pFile) {
					CatalogView* const pCatalog = Catalog();
					if (NULL == pCatalog)
					{
						return;
					}
					/* SelectFile is a no-op when the file is not on the current
					   visible page; the user can paginate to it manually. */
					pCatalog->SelectFile(pFile);
				}
			);
		}
	}

	/* Catalog selection feeds the frame's status bar: show the basename of
	   the file the user picks, and clear it when nothing is selected. The
	   controller drives this for every selection path (click, arrow nav,
	   programmatic SelectFile). */
	CatalogView* const pCatalog = Catalog();
	if (NULL != pCatalog)
	{
		pCatalog->SetOnFileSelected(
			[this](PFile pFile) {
				if (NULL != pFile)
				{
					SetStatusText(wxString::FromUTF8(pFile->GetBaseName().c_str()));
				}
				else
				{
					SetStatusText(wxEmptyString);
				}
			}
		);
	}

	/* Outer column: global search bar on top, then the layout's content slot
	   (which holds the mutually exclusive content views). */
	wxBoxSizer* pSizer = new wxBoxSizer(wxVERTICAL);
	pSizer->Add(m_pSearchBarPanel,            0, wxEXPAND);
	pSizer->Add(m_pLayout->GetContentSizer(), 1, wxEXPAND);

	SetSizer(pSizer);

	// TODO: feel like this shouldn't be needed, maybe viewlayout instead?
	/* Mediator that owns catalog <-> results view switching. It drives the
	   ViewLayout to show/hide views; the frame keeps ownership of its own
	   chrome (the global search bar and the relayout), updating it from the
	   OnViewChanged callback the mediator fires after each switch. */
	ViewManager::instance().Init(
		m_pLayout,
		[this](AppView view) {
			/* The global search bar belongs to the frame: visible with the
			   catalog, hidden while other views own the screen. Returning to
			   the catalog also clears the bar (e.g. after closing search). */
			if (NULL != m_pSearchBarPanel)
			{
				const bool bCatalog = (view == AppView::Catalog);
				m_pSearchBarPanel->Show(bCatalog);
				if (bCatalog)
				{
					m_pSearchBarPanel->ClearAll();
				}
			}
			Layout();
		}
	);

	/* The global bar asks the mediator to switch views; it no longer needs
	   to know about the results view, and the frame no longer intercepts the
	   bar's raw text events (so the bar's own popup dismissal keeps working).
	   An empty submission is a "close" gesture - fall back to the catalog. */
	m_pSearchBarPanel->SetOnSubmit(
		[](const wxString& sQuery) {
			if (sQuery.IsEmpty())
			{
				ViewManager::instance().RequestView(AppView::Catalog);
				return;
			}
			SearchResultsArgs args;
			args.query = sQuery;
			ViewManager::instance().RequestView(AppView::SearchResults, &args);
		}
	);
	m_pSearchBarPanel->SetOnCancel(
		[]() {
			ViewManager::instance().RequestView(AppView::Catalog);
		}
	);

	// TODO: events should be used instead of wiring callbacks to views from the frame?
	/* Picking a tag in the bar's suggestion popup opens that tag's detail
	   view rather than filtering by it. */
	m_pSearchBarPanel->SetOnTagActivated(
		[this](PTag pTag) {
			ShowTagViewer(pTag);
		}
	);

	m_pSearchBarPanel->Show();

	/* Show the default view through the mediator so visibility + chrome have
	   a single owner (this also fires OnViewChanged for the initial state). */
	ViewManager::instance().RequestView(AppView::Catalog);

	/* Catalog panels install their own drop targets; this frame-level one is
	   a fallback for drops that land on chrome outside the catalog (e.g. the
	   search bar row). */
	SetDropTarget(new TagginFileDropTarget(Catalog()));
}

void TagginFrame::ShowTagViewer(PTag pTag)
{
	if (NULL == pTag)
	{
		return;
	}

	TagViewerArgs args;
	args.pTag = pTag;
	ViewManager::instance().RequestView(AppView::TagViewer, &args);
}

void TagginFrame::OnUndo(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (HistoryManager::instance().Undo())
	{
		CatalogView* const pCatalog = Catalog();
		if (NULL != pCatalog)
		{
			pCatalog->RefreshThumbnails();
		}
		SetStatusText("Undo");
	}
}

void TagginFrame::OnRedo(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (HistoryManager::instance().Redo())
	{
		// TODO: Ideally the frame doesn't access the catalog view object directly, but rather a message or notification is sent from either here or from history manager
		CatalogView* const pCatalog = Catalog();
		if (NULL != pCatalog)
		{
			pCatalog->RefreshThumbnails();
		}
		SetStatusText("Redo");
	}
}

void TagginFrame::OnUpdateUndo(wxUpdateUIEvent& rEvent)
{
	rEvent.Enable(HistoryManager::instance().CanUndo());
}

void TagginFrame::OnUpdateRedo(wxUpdateUIEvent& rEvent)
{
	rEvent.Enable(HistoryManager::instance().CanRedo());
}

/* ========================================================================= */
/* =============================== TagginApp =============================== */
/* ========================================================================= */
class TagginApp : public wxApp
{
public:
	bool OnInit() wxOVERRIDE;
	void OnClick(wxMouseEvent& rEvent);

	TagginFrame* m_pFrame;
private:
	
	DECLARE_EVENT_TABLE()
};

void TagginApp::OnClick(wxMouseEvent& rEvent)
{
	const wxObject*    pObject    = rEvent.GetEventObject();
	const wxClassInfo* pClassInfo = pObject->GetClassInfo();
	const wxChar*      pClassName = pClassInfo->GetClassName();

	if (pClassName == L"ImageViewer")
	{
		ImageViewer* image = wxDynamicCast(pObject, ImageViewer);
		m_pFrame->SetSelectedImageViewer(image);
	}
	else
	{
		//wxLogMessage("Click!");
	}

	rEvent.Skip();
}

BEGIN_EVENT_TABLE(TagginApp, wxApp)
	EVT_LEFT_DOWN(TagginApp::OnClick)
END_EVENT_TABLE()

bool TagginApp::OnInit()
{
	bool bRet = false;

	/* Must run before the main frame (and thus FilesPanel) is built, so
	   wxImage::LoadFile in ImageViewer::SetImage can decode PNG/JPEG/WebP/etc. */
	wxInitAllImageHandlers();

	TagManager::instance().LoadAllFromDatabase();

	m_pFrame = new TagginFrame(this->GetTopWindow());

	bRet = m_pFrame->Show();

	return bRet;
}

wxIMPLEMENT_APP(TagginApp);

