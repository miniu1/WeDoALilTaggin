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
#include <wx/combobox.h>
#include <wx/stc/stc.h>
#include <wx/dnd.h>
#include <wx/settings.h>
#include <wx/utils.h>
#include <wx/weakref.h>
#include <wx/button.h>

#include <algorithm>
#include <vector>
#include <string>
#include <fstream>
#include <direct.h>
#include <format>

#include "Top.h"
#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"
#include "File.h"

#include "DeepDanbooru.h"

#include "TagManager.h"

/* SQLite Includes */
#include "sqlite3.h"

/* ========================================================================= */
/* ================================ Defines ================================ */
/* ========================================================================= */
#define LOGERR()

#define NEW_SCOPE


#define GUI_APP_TITLE        "Taggin"
#define GUI_NO_PARENT_WINDOW NULL

#if defined(_WIN32) || defined(WIN32)
	#define POPEN  _popen
	#define PCLOSE _pclose

#elif defined(__unix__)
	#define POPEN  popen
	#define PCLOSE pclose

#endif

#define TAGGING_DATABASE_FILEPATH "C:\\Users\\nil\\Documents\\Programming\\programs\\C\\WeDoALilTaggin\\Tags.db"

#define BUFFER_SIZE 128

/* Matches prior default window dimensions; frame cannot shrink below this. */
#define TAGGIN_FRAME_MIN_SIZE_DIM_PX   512
/* Wrapped thumbnail tiles: narrower panel → fewer tiles per row, wider → more. */
#define FILES_PANEL_THUMB_MIN_LENGTH_PX 112
/* Outer cell = image box + symmetric margin (matches former wxSizer wxALL spacing). */
#define FILES_PANEL_THUMB_CELL_MARGIN_PX 5
#define FILES_PANEL_THUMB_CELL_STRIDE_PX \
	(FILES_PANEL_THUMB_MIN_LENGTH_PX + 2 * FILES_PANEL_THUMB_CELL_MARGIN_PX)

#define DEEPDANBOORU_ROOT_DIR "G:\\DeepDanbooru\\"
#undef DEEPDANBOORU_PROJECT_NAME "MyFirstProject"
#define DEEPDANBOORU_PROJECT_NAME "deepdanbooru-v3-20211112-sgd-e28"

#define DEEPDANBOORU_DATABASE_TABLE_NAME "posts"
#define DEEPDANBOORU_DATABASE_SELECT_SQL_QUERY(filename_no_ext) "SELECT * FROM " DEEPDANBOORU_DATABASE_TABLE_NAME " WHERE md5='" + filename_no_ext + "';"

#define DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH DEEPDANBOORU_ROOT_DIR PATH_DELIMITOR DEEPDANBOORU_PROJECT_NAME PATH_DELIMITOR "tags.txt"
#define DEEPDANBOORU_DATABASE_FILEPATH "C:\\Users\\nil\\PycharmProjects\\ai_adven\\train\\test.db"

#define PYTHON_PATH "G:\\SD\\stable-diffusion-webui\\venv\\Scripts\\python.exe"


#define NEW_TAGS_FILEPATH "new_tags.txt"
#define NEW_FILES_FILEPATH "new_files.txt"

using namespace std;

/* ========================================================================= */
/* ================================ Enums ================================== */
/* ========================================================================= */

enum GUI_IDS
{
	GUI_ADD_TAG_BUTTON_ID = wxID_LAST + 1,
	GUI_ADD_ATTR_BUTTON_ID,
	GUI_ADD_ENTITY_BUTTON_ID,
	GUI_SAVE_NEW_ATTRIBUTE_BUTTON_ID,
	GUI_CANCEL_NEW_ATTRIBUTE_BUTTON_ID,
	GUI_ID_ATTR_NAME_INPUT,
	GUI_ID_ATTR_VALUES_INPUT,
	GUI_ID_ENTITY_ADD_ATTR,
	GUI_ID_TAG_ENTER,
	GUI_ID_INTERROGATE_BTN_PRESS,
	GUI_ID_TAG_CREATION_FORM_ADD_SUGGESTED_TAG,
	GUI_ID_TAG_CREATION_FORM_REMOVE_TAG,
	GUI_ID_TAG_CREATION_FORM_EDIT_TAG,
	GUI_ID_TAG_CREATION_FORM_ADD_ALL_SUGGESTED_TAGS,
	GUI_ID_TRAIN_DEEPDANBOORU,
	GUI_REMOVE_TAG_BUTTON_ID,
	GUI_ID_FILES_PANEL_PAGE_PREV,
	GUI_ID_FILES_PANEL_PAGE_NEXT
};

enum GUI_FILE_COMMANDS
{
	GUI_ID_ADD_FILE = 1,
	GUI_ID_ADD_TAG,
	GUI_ID_ADD_ATTRIBUTE,
	GUI_ID_ADD_ENTITY
};

/* ========================================================================= */
/* ================================ Globals ================================ */
/* ========================================================================= */
CDeepDanbooruManager DeepDanbooruMgr;

/* ========================================================================= */
/* ============================== Prototypes =============================== */
/* ========================================================================= */
bool DeepDanbooruDoesTagExist(RTag tag);
void LoadAllFilesFromDatabase(void);

void RecordNewTag(PTag pTag);

void SaveTagToDatabase(Tag* pTag);
bool SaveAttrToDatabase(Attr* pAttr);
bool SaveEntityToDatabase(Entity* pEntity);
bool DoesEntityExistInDatabase(Entity* pEntity);
bool SaveFileToDatabase(File* pFile);
bool SaveFileTagsToDatabase(File* pFile);
bool RemoveFileTagFromDatabase(File* pFile, PTag pTag);
bool DeleteFileFromDatabase(File* pFile);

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
   path used cmd.exe implicitly; we run "cmd.exe /C \"…\"" with inner quotes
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

		SaveTagToDatabase(pTag);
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
class ImageViewer : public wxPanel
{
	DECLARE_DYNAMIC_CLASS(ImageViewer);

private:
	PFile    m_pFile;
	wxImage  m_image;
	wxBitmap bitmapImg;
	bool     m_bSelected;

public:
	ImageViewer(wxWindow* parent);
	ImageViewer();

	void PaintEvent(wxPaintEvent& event);
	void PaintNow();
	void Render(wxDC& dc);
	void OnSize(wxSizeEvent& event);
	void OnKeyPressed(wxKeyEvent& event);
	void OnClick(wxMouseEvent& rEvent);

	void SetImage(wxString filename, wxBitmapType format);
	void SetFile(PFile newFile);
	PFile GetFile();

	/** When true, a highlight border is drawn (only one panel viewer should be selected at a time). */
	void SetSelected(bool bSelected);
	bool IsSelected() const { return m_bSelected; }

	DECLARE_EVENT_TABLE();
};

IMPLEMENT_DYNAMIC_CLASS(ImageViewer, wxPanel);

BEGIN_EVENT_TABLE(ImageViewer, wxPanel)

	EVT_PAINT(ImageViewer::PaintEvent)
	EVT_SIZE(ImageViewer::OnSize)

END_EVENT_TABLE()

ImageViewer::ImageViewer(wxWindow* parent) : wxPanel(parent), m_bSelected(false)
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
class Thumbnail : public wxPanel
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
: wxPanel(parent)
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
/* ===================== FilesPanel selection observers ==================== */
/* ========================================================================= */
class FilesPanel;

/** Which logical UI subject to subscribe to via TagginFrame::RegisterObserver / UnregisterObserver. */
enum class ObserverRegistrationTarget
{
	kFilesThumbnailSelection,
};

class IFilesPanelObserver
{
public:
	virtual ~IFilesPanelObserver() {}

	virtual void OnFilesPanelSelectionChanged(ImageViewer* selectedViewer) = 0;
};

/* ========================================================================= */
/* =============================== FilesPanel ============================== */
/* ========================================================================= */
class FilesPanel : public wxPanel
{
public:
	FilesPanel(wxWindow* parent);
	FilesPanel();

	void PaintEvent(wxPaintEvent& event);
	void PaintNow();
	void Render(wxDC& dc);
	void OnSize(wxSizeEvent& event);

	void OnMouse(wxMouseEvent& rEvent);
	void OnClick(wxMouseEvent& rEvent);
	void OnEnter(wxMouseEvent& rEvent);
	void OnFilesPanelPagePrev(wxCommandEvent& rEvent);
	void OnFilesPanelPageNext(wxCommandEvent& rEvent);

	/** @return true if the file was added as a new thumbnail. */
	bool AddFile(PFile pFile);
	bool DoesFileExist(const File* pFile);

	/** At most one image viewer in this panel is selected; used for the highlight border. */
	void SetSelectedImageViewer(ImageViewer* pViewer);

	ImageViewer* GetSelectedImageViewer() const { return m_pSelectedImageViewer; }

	void AddSelectionObserver(IFilesPanelObserver* pObserver);
	void RemoveSelectionObserver(IFilesPanelObserver* pObserver);

	/** Confirmation + DB unlink + TagManager/UI update. Uses dialogParent for the modal dialog. */
	bool RequestDeleteSelectedFile(wxWindow* dialogParent);

private:
	void RemoveImageViewer(ImageViewer* pView);
	void LayoutThumbnailGrid();
	void NotifySelectionObservers();
	void ApplyThumbnailPageChange();
	void UpdateFilesPanelPageNavControls();
	/** Thumbnail count that fits in the thumb area at its current size (at least 1). */
	unsigned GetThumbnailGridPageCapacity() const;
	/** @return true if pViewer is one of our thumbnails and falls on the current grid page. */
	bool IsImageViewerSelectable(ImageViewer* pViewer) const;

	wxStaticText* m_pText;
	wxButton*     m_pPrevPageBtn;
	wxButton*     m_pNextPageBtn;
	wxPanel*      m_pThumbArea;
	std::vector<ImageViewer*> m_Images;
	std::vector<IFilesPanelObserver*> m_selectionObservers;
	wxBoxSizer*   m_pRootSizer;
	ImageViewer*  m_pSelectedImageViewer;

	unsigned int m_nCurrentPage;

	DECLARE_EVENT_TABLE();
};


FilesPanel::FilesPanel(wxWindow* parent) : wxPanel(parent), m_pThumbArea(NULL),
	m_pPrevPageBtn(NULL), m_pNextPageBtn(NULL),
	m_pSelectedImageViewer(NULL), m_nCurrentPage(0)
{
	m_pText = new wxStaticText(this, wxID_ANY, "Files");
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);
	m_pPrevPageBtn = new wxButton(this, GUI_ID_FILES_PANEL_PAGE_PREV, "Prev");
	m_pNextPageBtn = new wxButton(this, GUI_ID_FILES_PANEL_PAGE_NEXT, "Next");
	m_pThumbArea = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
		wxTAB_TRAVERSAL);
	m_pRootSizer = new wxBoxSizer(wxVERTICAL);
	m_pRootSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pRootSizer->Add(m_pThumbArea, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 5);
	wxBoxSizer* const pPageNavSizer = new wxBoxSizer(wxHORIZONTAL);
	pPageNavSizer->Add(m_pPrevPageBtn, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, 5);
	pPageNavSizer->Add(m_pNextPageBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT | wxTOP | wxBOTTOM, 5);
	m_pRootSizer->Add(pPageNavSizer, 0, wxALIGN_LEFT | wxLEFT | wxRIGHT | wxBOTTOM, 5);
	SetSizer(m_pRootSizer);

	for (int i = 0; i < TagManager::instance().files().size(); i++)
	{
		AddFile(TagManager::instance().files()[i]);
	}
	LayoutThumbnailGrid();
}

FilesPanel::FilesPanel() : FilesPanel(NULL)
{

}

void FilesPanel::Render(wxDC& dc)
{

}

void FilesPanel::PaintEvent(wxPaintEvent& event)
{
	wxPaintDC dc(this);
	Render(dc);
}

void FilesPanel::PaintNow()
{
	wxClientDC dc(this);
	Render(dc);
}

void FilesPanel::OnSize(wxSizeEvent& event)
{
	Layout();
	LayoutThumbnailGrid();
	Refresh();
	event.Skip();
}

unsigned FilesPanel::GetThumbnailGridPageCapacity() const
{
	if (m_pThumbArea == NULL)
	{
		return 1u;
	}
	const int nStride = FILES_PANEL_THUMB_CELL_STRIDE_PX;
	wxSize ThumbnailAreaSize = m_pThumbArea->GetClientSize();
	int nAvailW = ThumbnailAreaSize.GetWidth();
	int nAvailH = ThumbnailAreaSize.GetHeight();
	if (nAvailW < 1)
	{
		nAvailW = nStride;
	}
	if (nAvailH < 1)
	{
		nAvailH = nStride;
	}
	const int nCols = std::max(1, nAvailW / nStride);
	const unsigned nRows = static_cast<unsigned>(std::max(1, nAvailH / nStride));
	return static_cast<unsigned>(nCols) * nRows;
}

void FilesPanel::LayoutThumbnailGrid()
{
	if (NULL == m_pThumbArea)
	{
		UpdateFilesPanelPageNavControls();
		return;
	}

	const unsigned nNumImages = (unsigned)m_Images.size();
	if (nNumImages == 0)
	{
		UpdateFilesPanelPageNavControls();
		return;
	}

	const int nStride = FILES_PANEL_THUMB_CELL_STRIDE_PX;
	const unsigned nNumImagesPerPage = GetThumbnailGridPageCapacity();
	wxSize ThumbnailAreaSize = m_pThumbArea->GetClientSize();
	int nAvailW = ThumbnailAreaSize.GetWidth();
	if (nAvailW < 1)
	{
		nAvailW = nStride;
	}
	const int nCols = std::max(1, nAvailW / nStride);
	const unsigned ucols = (unsigned)nCols;

	if (m_nCurrentPage > ((nNumImages + nNumImagesPerPage - 1) / nNumImagesPerPage))
	{
		m_nCurrentPage = 0;
	}
	const unsigned pageStart = m_nCurrentPage * nNumImagesPerPage;
	const unsigned nOnThisPage = (pageStart >= nNumImages) ? 0u : std::min(nNumImagesPerPage, nNumImages - pageStart);
	for (unsigned j = 0; j < nNumImages; ++j)
	{
		const bool bOnPage = (j >= pageStart && j < pageStart + nOnThisPage);
		if (!bOnPage)
		{
			m_Images[j]->Show(false);
		}
	}
	for (unsigned i = 0; i < nOnThisPage; ++i)
	{
		const unsigned row = i / ucols;
		const unsigned col = i % ucols;
		const int x = static_cast<int>(col * (unsigned)nStride);
		const int y = static_cast<int>(row * (unsigned)nStride);
		ImageViewer* const p = m_Images[pageStart + i];
		p->SetSize(x, y, nStride, nStride);
		p->Show(true);
	}
	UpdateFilesPanelPageNavControls();
}

void FilesPanel::UpdateFilesPanelPageNavControls()
{
	if (m_pPrevPageBtn == NULL || m_pNextPageBtn == NULL)
	{
		return;
	}
	const unsigned nNumImages = (unsigned)m_Images.size();
	bool bEnablePrev = false;
	bool bEnableNext = false;
	if (nNumImages > 0u)
	{
		const unsigned nCap = GetThumbnailGridPageCapacity();
		if (nCap > 0u)
		{
			const unsigned nPages = (nNumImages + nCap - 1u) / nCap;
			if (nPages > 1u)
			{
				bEnablePrev = (m_nCurrentPage > 0u);
				bEnableNext = (m_nCurrentPage + 1u < nPages);
			}
		}
	}
	m_pPrevPageBtn->Enable(bEnablePrev);
	m_pNextPageBtn->Enable(bEnableNext);
}

void FilesPanel::ApplyThumbnailPageChange()
{
	Layout();
	LayoutThumbnailGrid();
	Refresh();
	if (m_pSelectedImageViewer != NULL && !IsImageViewerSelectable(m_pSelectedImageViewer))
	{
		const unsigned nCap = GetThumbnailGridPageCapacity();
		const unsigned nNumImages = (unsigned)m_Images.size();
		const unsigned pageStart = m_nCurrentPage * nCap;
		if (pageStart < nNumImages)
		{
			SetSelectedImageViewer(m_Images[pageStart]);
		}
		else
		{
			SetSelectedImageViewer(NULL);
		}
	}
}

void FilesPanel::OnFilesPanelPagePrev(wxCommandEvent& rEvent)
{
	(void)rEvent;
	const unsigned nNumImages = (unsigned)m_Images.size();
	if (nNumImages > 0u && m_nCurrentPage > 0u)
	{
		--m_nCurrentPage;
		ApplyThumbnailPageChange();
	}
}

void FilesPanel::OnFilesPanelPageNext(wxCommandEvent& rEvent)
{
	(void)rEvent;
	const unsigned nNumImages = (unsigned)m_Images.size();
	if (nNumImages > 0u)
	{
		const unsigned nCap = GetThumbnailGridPageCapacity();
		if (nCap > 0u)
		{
			const unsigned nPages = (nNumImages + nCap - 1u) / nCap;
			if (m_nCurrentPage + 1u < nPages)
			{
				++m_nCurrentPage;
				ApplyThumbnailPageChange();
			}
		}
	}
}

void FilesPanel::OnMouse(wxMouseEvent& rEvent)
{
	wxLogMessage("Mouse event!");
}

void FilesPanel::OnClick(wxMouseEvent& rEvent)
{
	wxLogMessage("Clicked!");
	wxObject* object = rEvent.GetEventObject();
	wxClassInfo* classInfo = object->GetClassInfo();
	if (object->IsKindOf(GetClassInfo()))
	{
		wxLogMessage("Clicked on FilesPanel!");
	}
}

void FilesPanel::OnEnter(wxMouseEvent& rEvent)
{
	wxLogMessage("Entered!");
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

bool FilesPanel::DoesFileExist(const File* pFile)
{
	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL");
		return false;
	}

	for (size_t i = 0; i < m_Images.size(); i++)
	{
		ImageViewer* pView = m_Images[i];
		if (NULL == pView)
		{
			continue;
		}
		const PFile pShown = pView->GetFile();
		if (NULL == pShown)
		{
			continue;
		}
		if (pShown == pFile || *pShown == *pFile)
		{
			return true;
		}
	}

	return false;
}

void FilesPanel::AddSelectionObserver(IFilesPanelObserver* pObserver)
{
	if (NULL == pObserver)
	{
		return;
	}
	const auto it =
		std::find(m_selectionObservers.begin(), m_selectionObservers.end(), pObserver);
	if (it == m_selectionObservers.end())
	{
		m_selectionObservers.push_back(pObserver);
	}
}

void FilesPanel::RemoveSelectionObserver(IFilesPanelObserver* pObserver)
{
	if (NULL == pObserver)
	{
		return;
	}
	const auto it =
		std::find(m_selectionObservers.begin(), m_selectionObservers.end(), pObserver);
	if (it != m_selectionObservers.end())
	{
		m_selectionObservers.erase(it);
	}
}

void FilesPanel::NotifySelectionObservers()
{
	for (size_t i = 0; i < m_selectionObservers.size(); ++i)
	{
		IFilesPanelObserver* const pObs = m_selectionObservers[i];
		if (NULL != pObs)
		{
			pObs->OnFilesPanelSelectionChanged(m_pSelectedImageViewer);
		}
	}
}

bool FilesPanel::IsImageViewerSelectable(ImageViewer* pViewer) const
{
	bool bSelectable = false;
	if (pViewer != NULL && m_pThumbArea != NULL)
	{
		const auto it = std::find(m_Images.begin(), m_Images.end(), pViewer);
		if (it != m_Images.end())
		{
			const unsigned nIdx = static_cast<unsigned>(it - m_Images.begin());
			const unsigned nNumImages = static_cast<unsigned>(m_Images.size());
			if (nNumImages > 0)
			{
				const unsigned nNumImagesPerPage = GetThumbnailGridPageCapacity();
				unsigned nPage = m_nCurrentPage;
				if (nPage > ((nNumImages + nNumImagesPerPage - 1) / nNumImagesPerPage))
				{
					nPage = 0;
				}
				const unsigned pageStart = nPage * nNumImagesPerPage;
				if (pageStart < nNumImages)
				{
					const unsigned nOnThisPage =
						std::min(nNumImagesPerPage, nNumImages - pageStart);
					bSelectable = (nIdx >= pageStart && nIdx < pageStart + nOnThisPage);
				}
			}
		}
	}
	return bSelectable;
}

void FilesPanel::SetSelectedImageViewer(ImageViewer* pViewer)
{
	if (m_pSelectedImageViewer == pViewer)
	{
		return;
	}
	if (pViewer != NULL && !IsImageViewerSelectable(pViewer))
	{
		return;
	}
	if (m_pSelectedImageViewer != NULL)
	{
		m_pSelectedImageViewer->SetSelected(false);
	}
	m_pSelectedImageViewer = pViewer;
	if (m_pSelectedImageViewer != NULL)
	{
		m_pSelectedImageViewer->SetSelected(true);
		m_pSelectedImageViewer->SetFocus();
	}
	NotifySelectionObservers();
}

void FilesPanel::RemoveImageViewer(ImageViewer* pView)
{
	if (pView == NULL)
	{
		return;
	}
	const auto it = std::find(m_Images.begin(), m_Images.end(), pView);
	if (it == m_Images.end())
	{
		return;
	}
	if (m_pSelectedImageViewer == pView)
	{
		m_pSelectedImageViewer = NULL;
	}
	m_Images.erase(it);
	pView->Destroy();
	Layout();
	LayoutThumbnailGrid();
	Refresh();
}

bool FilesPanel::AddFile(PFile pFile)
{
	bool bAdded = false;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL");
	}
	else if (DoesFileExist(pFile))
	{
		wxLogDebug("File already on panel - not adding");
	}
	else
	{
		// Show a little thumbnail for the image
		ImageViewer* imageView = new ImageViewer(m_pThumbArea);
		{
			const wxSize cellSize(
				FILES_PANEL_THUMB_CELL_STRIDE_PX,
				FILES_PANEL_THUMB_CELL_STRIDE_PX);
			imageView->SetMinSize(cellSize);
			imageView->SetSize(cellSize);
		}
		imageView->SetFile(pFile);
		// TODO: would like to determine file type and pass that in if there's any value in doing so
		imageView->SetImage(pFile->GetFilePath(), wxBITMAP_TYPE_ANY);
		imageView->Show(false);
		m_pThumbArea->Layout();
		m_Images.push_back(imageView);
		Layout();
		{
			const unsigned cap = GetThumbnailGridPageCapacity();
			if (cap > 0u)
			{
				m_nCurrentPage = static_cast<unsigned>(m_Images.size() - 1u) / cap;
			}
		}
		LayoutThumbnailGrid();
		Refresh();
		Update();

		SetSelectedImageViewer(imageView);

		if (SaveFileToDatabase(pFile))
		{
			// TODO: ideally a callback is used to notify the deepdanbooru manager that a new file was added.
			// When a new file is added, want to remember it to a file so 
			// that when a user wishes to train their deepdanbooru model 
			// with their new files, it can be done so easily by reading 
			// the file
			FILE* pNewFilesTextFile = fopen(NEW_FILES_FILEPATH, "a");
			if (NULL == pNewFilesTextFile)
			{
				wxLogError("Failed to open file: %s", NEW_FILES_FILEPATH);
			}
			else
			{
				fprintf(pNewFilesTextFile, "%s\n", pFile->GetFilePath().c_str());
				fclose(pNewFilesTextFile);
			}

			// Also want to simply add this to a list in memory so that 
			// we don't have to read from a file when training is to be done
			DeepDanbooruMgr.AddNewFile(pFile);
		}

		bAdded = true;
	}

	return bAdded;
}

BEGIN_EVENT_TABLE(FilesPanel, wxPanel)
	EVT_PAINT(FilesPanel::PaintEvent)
	EVT_SIZE(FilesPanel::OnSize)
	EVT_BUTTON(GUI_ID_FILES_PANEL_PAGE_PREV, FilesPanel::OnFilesPanelPagePrev)
	EVT_BUTTON(GUI_ID_FILES_PANEL_PAGE_NEXT, FilesPanel::OnFilesPanelPageNext)
END_EVENT_TABLE()


/* ========================================================================= */
/* ============================ TagCreationForm ============================ */
/* ========================================================================= */
/**
 * This class represents a specialized wxDialog object which is responsible for displaying 
 * the tag creation form to the user.
 */
class TagCreationForm : public wxDialog
{
public:
	         TagCreationForm();
	         TagCreationForm(wxWindow* pParent, PFile pSelectedFile);

	wxString GetInputTagValueAtIndex(int nIndex);
	int      GetNumInputTagValues(void);

	/**
	 * This handler captures the enter key press while the tag input box is selected 
	 * and moves the entered text over to the list box containing the selected file's total tags
	 */
	void     OnTagEnter(wxCommandEvent& rEvent);

	/**
	 * This handler captures a press of the Interrogate button and performs a CLIP interrogation of 
	 * the selected file for its keywords/tags. Upon receiving the response from the CLIP, the tags 
	 * returned will populate the list of suggested tags box
	 */
	void     OnInterrogateBtnPress(wxCommandEvent& rEvent);

	void     OnAddSuggestedTagBtnPress(wxCommandEvent& rEvent);

	void     OnRemoveTagBtnPress(wxCommandEvent& rEvent);

	void     OnEditTagBtnPress(wxCommandEvent& rEvent);

	void     OnAddAllSuggestedTagsBtnPress(wxCommandEvent& rEvent);

private:
	wxSizer* m_pDiagSizer;
		wxSizer* m_pTagInputSizer;
			wxStaticText* m_pTagInputLabel;
			wxTextCtrl* m_pTagInput;

		wxSizer* m_pTagsListSizer;
			wxSizer* m_pSuggestedTagsListSizer;
				wxStaticText* m_pSuggestedTagsListLabel;
				wxListBox* m_pSuggestedTagsList;
				wxButton* m_pInterrogateBtn;

			wxSizer* m_pTagsManipulatorBtnSizer;
				wxButton* m_pAddSuggestedTagBtn;
				wxButton* m_pRemoveTagBtn;
				wxButton* m_pEditTagBtn;
				wxButton* m_pAddAllSuggestedTagsBtn;

			wxSizer* m_pFileTagsListSizer;
				wxStaticText* m_pFileTagsListLabel;
				wxListBox* m_pFileTagsList;

		wxSizer* m_pButtonsSizer;

	PFile m_pSelectedFile;

	bool m_bInterrogationInProgress;
		
	void AddSuggestedTagByIdx(int nIdx);

	DECLARE_EVENT_TABLE();
};

BEGIN_EVENT_TABLE(TagCreationForm, wxDialog)
	EVT_TEXT_ENTER(GUI_ID_TAG_ENTER, TagCreationForm::OnTagEnter)
	EVT_BUTTON(GUI_ID_INTERROGATE_BTN_PRESS, TagCreationForm::OnInterrogateBtnPress)
	EVT_BUTTON(GUI_ID_TAG_CREATION_FORM_ADD_SUGGESTED_TAG, TagCreationForm::OnAddSuggestedTagBtnPress)
	EVT_BUTTON(GUI_ID_TAG_CREATION_FORM_REMOVE_TAG, TagCreationForm::OnRemoveTagBtnPress)
	EVT_BUTTON(GUI_ID_TAG_CREATION_FORM_ADD_ALL_SUGGESTED_TAGS, TagCreationForm::OnAddAllSuggestedTagsBtnPress)
END_EVENT_TABLE()

TagCreationForm::TagCreationForm(wxWindow* pParent, PFile pSelectedFile) : wxDialog(pParent, wxID_ANY, "Create Tag")
{
	m_pSelectedFile = pSelectedFile;
	m_bInterrogationInProgress = false;

	/* ==================== Tag Input ====================*/
	m_pTagInputSizer = new wxBoxSizer(wxHORIZONTAL);
	m_pTagInputLabel = new wxStaticText(this, wxID_ANY, "Enter new tag:");
	m_pTagInput = new wxTextCtrl(this, GUI_ID_TAG_ENTER, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);

	wxArrayString options;
	for (int i = 0; i < TagManager::instance().tags().size(); i++)
	{
		options.Add(TagManager::instance().tags().at(i)->getName());
	}
	m_pTagInput->AutoComplete(options);


	m_pTagInputSizer->Add(m_pTagInputLabel, 0, wxALL, 5);
	m_pTagInputSizer->Add(m_pTagInput, 1, wxEXPAND | wxALL, 5);


	/* ==================== Suggested Tags ====================*/
	m_pSuggestedTagsListSizer = new wxBoxSizer(wxVERTICAL);
	m_pSuggestedTagsListLabel = new wxStaticText(this, wxID_ANY, "Suggested Tags");
	m_pSuggestedTagsList = new wxListBox(this, wxID_ANY);
	m_pInterrogateBtn = new wxButton(this, GUI_ID_INTERROGATE_BTN_PRESS, "Interrogate");

	

	m_pSuggestedTagsListSizer->Add(m_pSuggestedTagsListLabel, 0, wxBOTTOM | wxALIGN_CENTER, 2);
	m_pSuggestedTagsListSizer->Add(m_pSuggestedTagsList, 1, wxGROW);
	m_pSuggestedTagsListSizer->Add(m_pInterrogateBtn, 0, wxGROW);

	/* ==================== Tag Manipulators ====================*/
	m_pTagsManipulatorBtnSizer = new wxBoxSizer(wxVERTICAL);
	m_pAddSuggestedTagBtn = new wxButton(this, GUI_ID_TAG_CREATION_FORM_ADD_SUGGESTED_TAG, "Add Tag [->]");
	m_pRemoveTagBtn = new wxButton(this, GUI_ID_TAG_CREATION_FORM_REMOVE_TAG, "Remove Tag [X]");
	m_pEditTagBtn = new wxButton(this, GUI_ID_TAG_CREATION_FORM_EDIT_TAG, "Edit Tag");
	m_pAddAllSuggestedTagsBtn = new wxButton(this, GUI_ID_TAG_CREATION_FORM_ADD_ALL_SUGGESTED_TAGS, "Add All");

	m_pTagsManipulatorBtnSizer->Add(m_pAddSuggestedTagBtn, 0, wxGROW);
	m_pTagsManipulatorBtnSizer->Add(m_pRemoveTagBtn, 0, wxGROW);
	m_pTagsManipulatorBtnSizer->Add(m_pEditTagBtn, 0, wxGROW);
	m_pTagsManipulatorBtnSizer->Add(m_pAddAllSuggestedTagsBtn, 0, wxGROW);

	/* ==================== File Tags ====================*/
	m_pFileTagsListSizer = new wxBoxSizer(wxVERTICAL);
	m_pFileTagsListLabel = new wxStaticText(this, wxID_ANY, "File tags");
	m_pFileTagsList = new wxListBox(this, wxID_ANY);

	m_pFileTagsListSizer->Add(m_pFileTagsListLabel, 0, wxBOTTOM | wxALIGN_CENTER, 2);
	m_pFileTagsListSizer->Add(m_pFileTagsList, 1, wxGROW);


	/* ==================== Tags List ====================*/
	m_pTagsListSizer = new wxBoxSizer(wxHORIZONTAL);
	m_pTagsListSizer->Add(m_pSuggestedTagsListSizer, 1, wxGROW | wxALL, 5);
	m_pTagsListSizer->Add(m_pTagsManipulatorBtnSizer, 1, wxGROW | wxALL, 5);
	m_pTagsListSizer->Add(m_pFileTagsListSizer, 1, wxGROW | wxALL, 5);


	/* ==================== Buttons ====================*/
	m_pButtonsSizer = CreateButtonSizer(wxOK | wxCANCEL);


	/* ==================== Dialog ====================*/
	m_pDiagSizer = new wxBoxSizer(wxVERTICAL);
	m_pDiagSizer->Add(m_pTagInputSizer, 0, wxALIGN_CENTER);
	m_pDiagSizer->Add(m_pTagsListSizer, 1, wxALIGN_CENTER);
	m_pDiagSizer->Add(m_pButtonsSizer, 0, wxALIGN_RIGHT);

	SetSizer(m_pDiagSizer);
	Fit();
}

void TagCreationForm::AddSuggestedTagByIdx(int nIdx)
{
	if (NULL == m_pFileTagsList)
	{
		wxLogError("Tags list is NULL!");
	}
	else if (nIdx < 0 || nIdx >= m_pSuggestedTagsList->GetCount())
	{
		// maybe make a debug print here
		wxLogError("Invalid index passed in");
	}
	else
	{
		const wxString selectedTagValue = m_pSuggestedTagsList->GetString(nIdx);
		if (m_pFileTagsList->FindString(selectedTagValue) == wxNOT_FOUND)
		{
			m_pFileTagsList->Append(selectedTagValue);
		}
	}
}

void TagCreationForm::OnTagEnter(wxCommandEvent& rEvent)
{
	if ((NULL != m_pTagInput) && (NULL != m_pFileTagsList))
	{
		m_pFileTagsList->Append(m_pTagInput->GetValue());
		m_pTagInput->Clear();
		m_pFileTagsList->Refresh();
		m_pTagInput->Refresh();
	}
	rEvent.Skip();
}

void TagCreationForm::OnInterrogateBtnPress(wxCommandEvent& rEvent)
{
	if (NULL != m_pSelectedFile)
	{
		// TODO: run this in its own thread - it takes a while to process and freezes up the client
		//wxArrayString suggestedTagsArray = InterrogateCLIPOnImage(m_pSelectedFile);
		wxArrayString suggestedTagsArray = DeepDanbooruInterrogateCLIPOnImage(m_pSelectedFile);
		if (suggestedTagsArray.size() > 0)
		{
			m_pSuggestedTagsList->InsertItems(suggestedTagsArray, 0);
		}
	}
}

void TagCreationForm::OnAddSuggestedTagBtnPress(wxCommandEvent& rEvent)
{
	if (NULL == m_pSuggestedTagsList)
	{
		wxLogError("List of suggested tags is NULL");
	}
	else
	{
		const int nSelectedTagIdx = m_pSuggestedTagsList->GetSelection();
		if (nSelectedTagIdx < 0 || nSelectedTagIdx >= m_pSuggestedTagsList->GetCount())
		{
			wxLogError(
				"Index of selected suggested tag (%d) falls out of bounds [0, %d]", 
				nSelectedTagIdx, 
				m_pSuggestedTagsList->GetCount() - 1
			);
		}
		else
		{
			AddSuggestedTagByIdx(nSelectedTagIdx);
		}
	}
}

void TagCreationForm::OnRemoveTagBtnPress(wxCommandEvent& rEvent)
{
	
	if (NULL == m_pFileTagsList)
	{
		wxLogError("List of file tags is NULL");
	}
	else
	{
		const int nSelectedTagIdx = m_pFileTagsList->GetSelection();
		if (nSelectedTagIdx < 0 || nSelectedTagIdx >= m_pFileTagsList->GetCount())
		{
			wxLogError(
				"Index of selected file tag (%d) falls out of bounds [0, %d]",
				nSelectedTagIdx,
				m_pFileTagsList->GetCount() - 1
			);
		}
		else
		{
			m_pFileTagsList->Delete(nSelectedTagIdx);
		}
	}
}

void TagCreationForm::OnEditTagBtnPress(wxCommandEvent& rEvent)
{

}

void TagCreationForm::OnAddAllSuggestedTagsBtnPress(wxCommandEvent& rEvent)
{
	if (NULL == m_pSuggestedTagsList)
	{
		wxLogError("List of suggested tags box is NULL");
	}
	else
	{
		for (int i = 0; i < m_pSuggestedTagsList->GetCount(); i++)
		{
			AddSuggestedTagByIdx(i);
		}
	}
}

wxString TagCreationForm::GetInputTagValueAtIndex(int nIndex)
{
	wxString attrValRet;

	if ((NULL != m_pFileTagsList) && (nIndex >= 0) && (nIndex < m_pFileTagsList->GetCount()))
	{
		attrValRet = m_pFileTagsList->GetString(nIndex);
	}

	return attrValRet;
}

int TagCreationForm::GetNumInputTagValues(void)
{
	int nNumAttrsRet = -1;

	if (NULL != m_pFileTagsList)
	{
		nNumAttrsRet = m_pFileTagsList->GetCount();
	}

	return nNumAttrsRet;
}

/* ========================================================================= */
/* ============================= FileTagsPanel ============================= */
/* ========================================================================= */
class FileTagsPanel : public wxPanel
{
	DECLARE_DYNAMIC_CLASS(FilesTagPanel);

public:
	FileTagsPanel();
	FileTagsPanel(wxWindow* pParent);

	void OnSize(wxSizeEvent& rEvent);

	void OnAddTagBtnClick(wxCommandEvent& rEvent);
	void OnRemoveTagBtnClick(wxCommandEvent& rEvent);

	void SetSelectedFile(PFile pFile);
	void PopulateTags(PFile pFile);

private:
	PFile m_pSelectedFile;
	wxButton* m_pAddTagBtn;
	wxButton* m_pRemoveTagBtn;
	wxSizer* m_pSizer;
	wxListBox* m_pTagsList;
	wxStaticText* m_pText;

	DECLARE_EVENT_TABLE();
};

IMPLEMENT_DYNAMIC_CLASS(FileTagsPanel, wxPanel);

BEGIN_EVENT_TABLE(FileTagsPanel, wxPanel)
	EVT_SIZE(FileTagsPanel::OnSize)
	EVT_BUTTON(GUI_ADD_TAG_BUTTON_ID, FileTagsPanel::OnAddTagBtnClick)
	EVT_BUTTON(GUI_REMOVE_TAG_BUTTON_ID, FileTagsPanel::OnRemoveTagBtnClick)
END_EVENT_TABLE()

FileTagsPanel::FileTagsPanel() : FileTagsPanel(NULL)
{

}

FileTagsPanel::FileTagsPanel(wxWindow* pParent) : wxPanel(pParent)
{
	m_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pText = new wxStaticText(this, wxID_ANY, "Tags");
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);
	m_pTagsList = new wxListBox(this, wxID_ANY);
	m_pAddTagBtn    = new wxButton(this, GUI_ADD_TAG_BUTTON_ID, "Add Tag");
	m_pRemoveTagBtn = new wxButton(this, GUI_REMOVE_TAG_BUTTON_ID, "Remove Tag");
	wxBoxSizer* pTagButtonsSizer = new wxBoxSizer(wxHORIZONTAL);
	pTagButtonsSizer->Add(m_pAddTagBtn, 0, wxRIGHT, 4);
	pTagButtonsSizer->Add(m_pRemoveTagBtn, 0);
	m_pSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pSizer->Add(m_pTagsList, 1, wxGROW);
	m_pSizer->Add(pTagButtonsSizer, 0, wxALIGN_LEFT);
	SetSizer(m_pSizer);

	Layout();
	Refresh();
	Update();
}

void FileTagsPanel::SetSelectedFile(PFile file)
{
	m_pSelectedFile = file;
}

#define STRNCMP_MATCH_OK 0
#define ARRAY_ELEMENT_COUNT(a) (sizeof(a) / sizeof(a[0]))
#define REMOVE_NEWLINE_FROM_END_OF_STR(s) if (s[strnlen(s, ARRAY_ELEMENT_COUNT(s)) - 1] == '\n') \
{ \
	s[strnlen(s, ARRAY_ELEMENT_COUNT(s)) - 1] = '\0'; \
} 

bool DeepDanbooruDoesTagExist(Tag* pTag)
{
	bool bTagFound = false;

	if (NULL == pTag)
	{
		wxLogError("Incoming tag is NULL");
	}
	else
	{
		// TODO: just use streams instead
		FILE* pDeepDanbooruTagsFile = fopen(DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH, "a+");
		if (pDeepDanbooruTagsFile == NULL)
		{
			wxLogError("Failed to open file [%s] for appending!", DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH);
		}
		else
		{
			char pszTagsBuffer[BUFFER_SIZE];
			// TODO: Could simply check if the tag exists in the program's list of tags, would have 
			// to make sure that if a tag is added to this list then it was also added to the tags.txt
			// file.
			// Check to see if the new tags exist in the DeepDanbooru's tags.txt file
			while (fgets(pszTagsBuffer, sizeof(pszTagsBuffer), pDeepDanbooruTagsFile))
			{
				REMOVE_NEWLINE_FROM_END_OF_STR(pszTagsBuffer);
				if (strncmp(pszTagsBuffer, pTag->getName().c_str(), ARRAY_ELEMENT_COUNT(pszTagsBuffer)) == STRNCMP_MATCH_OK)
				{
					bTagFound = true;
					break;
				}
			}

			fclose(pDeepDanbooruTagsFile);
		}
	}

	return bTagFound;
}

void DeepDanbooruAddTagtoTagsTextFile(PTag pTag)
{
	if (NULL == pTag)
	{
		wxLogError("Incoming tag is NULL");
	}
	else
	{
		std::fstream tagsFile(DEEPDANBOORU_PROJECT_TAGS_TXT_FILEPATH);
		std::string sTags;

		tagsFile >> sTags;
		if (sTags.at(sTags.size() - 1) != '\n')
		{
			tagsFile << '\n';
		}
		tagsFile << pTag->getName() << '\n';
	}
}

/**
 * Adds a new tag entry in the tags.txt file in the deepdanbooru project directory
 * WARNING: in doing so will change the dimension of the model for the project
 */
void DeepDanbooruAddTagToTagsTextFileIfNotExist(PTag pTag)
{
	if (!DeepDanbooruDoesTagExist(pTag))
	{
		DeepDanbooruAddTagtoTagsTextFile(pTag);
	}
}

void DeepDanbooruAddAllNewFilesToDatabase(const std::string& rNewFilesListFilePath)
{
	FILE* pNewFilesTextFile = POPEN(rNewFilesListFilePath.c_str(), "r");
	if (NULL == pNewFilesTextFile)
	{
		wxLogError(
			"Failed to open file [%s] containing all new files", 
			rNewFilesListFilePath
		);
	}
	else
	{
		char pszFilePathBuffer[BUFFER_SIZE];
		while (fgets(pszFilePathBuffer, ARRAY_ELEMENT_COUNT(pszFilePathBuffer), pNewFilesTextFile))
		{

		}
	}
}

void DeepDanbooruAddFileToDatabase(PFile pFile)
{
	//       anymore. This will be done on some explicit action to train the CLIP model
	// Need to make sure that the tags added to the file here are also added to the DeepDanbooru database
	sqlite3* pDeepDanbooruDb = NULL;
	const std::string sFilePath = pFile->GetFilePath();
	const std::string sFileName = sFilePath.substr(sFilePath.rfind(PATH_DELIMITOR) + 1);
	const std::string sFileNameOnly = sFileName.substr(0, sFileName.rfind("."));
	const std::string sSqlStatement = "SELECT * FROM posts WHERE md5 = '" + sFileNameOnly + "';";
	struct sqlite3_stmt* pSelectStatement = NULL;
	int nRet = RET_OK;
	if (sqlite3_open(DEEPDANBOORU_DATABASE_FILEPATH, &pDeepDanbooruDb) != SQLITE_OK)
	{
		wxLogError("Failed to open DeepDanbooru database file (%s)", DEEPDANBOORU_DATABASE_FILEPATH);
	}
	else if ((nRet = sqlite3_prepare_v2(pDeepDanbooruDb, sSqlStatement.c_str(), -1, &pSelectStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("Failed to prepare sql statement: %d", nRet);
	}
	else
	{
		// Concatenate all tags into a single string
		// This is needed because the deepdanbooru database 
		// requires all tags to be entered as a single string, 
		// delimited by spaces
		const std::vector<PTag>& rFileTags = pFile->getTags();
		std::string sAllNewTags = "";
		const int nNumTags = rFileTags.size();
		for (int i = 0; i < nNumTags; i++)
		{
			sAllNewTags += rFileTags[i]->getName() + 
				(i < (nNumTags - 1) ? + " " : "");
		}

		if (sqlite3_step(pSelectStatement) == SQLITE_ROW)
		{
			const std::string sUpdateStatement = "UPDATE posts "
				"SET tag_string = tag_string + ' " + sAllNewTags
				 + "' WHERE md5 = '" + sFileNameOnly + "';";
			wxLogDebug("Record found");
			sqlite3_exec(
				pDeepDanbooruDb,
				sUpdateStatement.c_str(),
				NULL,
				NULL,
				NULL
			);
		}
		else
		{
			wxLogDebug("Record not found");
			sqlite3_reset(pSelectStatement);

			const std::string sFileExtOnly = sFileName.substr(
				sFileName.rfind(".") + 1
			);
			const std::string sInsertStatement = "INSERT INTO posts "
				"(md5, file_ext, tag_string, tag_count_general) VALUES "
				"('" + sFileNameOnly + "', '" + sFileExtOnly + "', '" + 
				sAllNewTags + "', '1');";
			sqlite3_exec(
				pDeepDanbooruDb,
				sInsertStatement.c_str(),
				NULL,
				NULL,
				NULL
			);
		}
	}
	
	sqlite3_finalize(pSelectStatement);

	if (NULL != pDeepDanbooruDb)
	{
		sqlite3_close(pDeepDanbooruDb);
	}
}

void FileTagsPanel::OnAddTagBtnClick(wxCommandEvent& rEvent)
{
	if (NULL == m_pSelectedFile)
	{
		wxLogError("There is no selected file - Cannot add tag to non-existent file!");
	}
	else
	{
		// Create a new form to help the user add new tags to the file.
		// Upon creation of TagCreationForm, it will automatically 
		// be displayed.
		TagCreationForm* pTagCreateDiag = new TagCreationForm(this, m_pSelectedFile);
		const int nCommand = pTagCreateDiag->ShowModal();
		// Pressing Cancel on the dialog box will return an empty string
		if (wxID_OK == nCommand)
		{
			bool bTagFound = false;
			wxArrayString sNewTags;
			wxString sTagValue;
			Tag* pTag = NULL;
			for (int i = 0; i < pTagCreateDiag->GetNumInputTagValues(); i++)
			{
				sTagValue = pTagCreateDiag->GetInputTagValueAtIndex(i);
				if (sTagValue != wxEmptyString)
				{
					pTag = CreateTag(sTagValue.ToStdString());
					if (NULL == pTag)
					{
						wxLogError("%s: Failed to create tag for value %s", __FUNCTION__, sTagValue);
					}
					else
					{
						m_pSelectedFile->addTag(pTag);

						// Also record new tags
						// TODO: Could simply check if the tag exists in the program's list of tags, would have 
						// to make sure that if a tag is added to this list then it was also added to the tags.txt
						// file.
						// Check to see if the new tags exist in the DeepDanbooru's tags.txt file
						// TODO: This doesn't work, check the file instead.
						bTagFound = (GetTag(pTag) != NULL);
						if (!bTagFound)
						{
							// Write the new tags to a file, will later be used to train the CLIP model
							RecordNewTag(pTag);
						}

						bTagFound = DeepDanbooruMgr.DoesTagExist(pTag);
						if (!bTagFound)
						{
							DeepDanbooruMgr.AddNewTag(pTag);
						}
					}
				}
			}
			// Need to create an entry in the database for the file's tag as well
			SaveFileTagsToDatabase(m_pSelectedFile);

			PopulateTags(m_pSelectedFile);
		}

		pTagCreateDiag->Destroy();
	}

	rEvent.Skip();
}

void FileTagsPanel::OnRemoveTagBtnClick(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL == m_pSelectedFile)
	{
		wxLogError("There is no selected file — cannot remove a tag.");
	}
	else
	{
		const int nSel = m_pTagsList->GetSelection();
		if (nSel == wxNOT_FOUND)
		{
			wxLogWarning("Select a tag in the list to remove it.");
		}
		else
		{
			const std::vector<PTag>& tags = m_pSelectedFile->getTags();
			if (nSel < 0 || nSel >= (int)tags.size())
			{
				wxLogError("Tag selection is out of range.");
			}
			else
			{
				PTag pTag = tags.at(nSel);
				if (NULL == pTag)
				{
					wxLogError("Tag is NULL at selected index.");
				}
				else
				{
					m_pSelectedFile->removeTag(pTag);
					if (!RemoveFileTagFromDatabase(m_pSelectedFile, pTag))
					{
						wxLogError(
							"Tag was removed from the file in memory, but removing it from the database failed."
						);
					}
					PopulateTags(m_pSelectedFile);
				}
			}
		}
	}
}

void RecordNewTag(PTag pTag)
{
	std::ofstream newTagsFile(NEW_TAGS_FILEPATH);
	newTagsFile << pTag << "\n";
}

void FileTagsPanel::PopulateTags(PFile file)
{
	m_pTagsList->Clear();
	if (NULL == file)
	{
		return;
	}

	wxArrayString tagsArray;
	const std::vector<PTag> tags = file->getTags();
	for (int i = 0; i < tags.size(); i++)
	{
		tagsArray.Add(tags.at(i)->getName());
	}

	if (tagsArray.size() > 0)
	{
		m_pTagsList->InsertItems(tagsArray, 0);
	}
}

void FileTagsPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}


/* ========================================================================= */
/* ========================== CreateAttributeForm ========================== */
/* ========================================================================= */

class AttributeCreationForm : public wxDialog
{
public:
	AttributeCreationForm();
	AttributeCreationForm(wxWindow* pParent);

	wxString GetInputAttrName(void);
	wxString GetInputAttrValueAtIndex(int nIndex);
	int      GetNumInputAttrValues(void);

private:
	wxTextCtrl* m_pAttrNameInput;
	wxStyledTextCtrl* m_pAttrValuesInput;

	wxSizer* m_pDiagSizer;
	wxSizer* m_pAttrInputSizer;
	wxSizer* m_pButtonsSizer;
};

AttributeCreationForm::AttributeCreationForm(wxWindow* pParent) : wxDialog(pParent, wxID_ANY, "Create Attribute")
{
	m_pAttrNameInput = new wxTextCtrl(this, GUI_ID_ATTR_NAME_INPUT, "Enter Attribute Name...");
	m_pAttrValuesInput = new wxStyledTextCtrl(this, GUI_ID_ATTR_VALUES_INPUT, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE);

	wxArrayString options;
	for (int i = 0; i < TagManager::instance().tags().size(); i++)
	{
		options.Add(TagManager::instance().tags().at(i)->getName());
	}
	m_pAttrValuesInput->AutoComplete(options);

	m_pDiagSizer = new wxBoxSizer(wxVERTICAL);
	m_pAttrInputSizer = new wxBoxSizer(wxHORIZONTAL);

	m_pAttrInputSizer->Add(m_pAttrNameInput, 1, wxGROW | wxLEFT | wxTOP | wxBOTTOM, 10);
	m_pAttrInputSizer->Add(m_pAttrValuesInput, 1, wxGROW | wxRIGHT | wxTOP | wxBOTTOM, 10);

	m_pButtonsSizer = CreateButtonSizer(wxOK | wxCANCEL);

	m_pDiagSizer->Add(m_pAttrInputSizer, 1, wxALIGN_CENTER);
	m_pDiagSizer->Add(m_pButtonsSizer, 1, wxALIGN_RIGHT);

	SetSizer(m_pDiagSizer);
}

wxString AttributeCreationForm::GetInputAttrName(void)
{
	wxString attrNameRet;

	if (NULL != m_pAttrNameInput)
	{
		attrNameRet = m_pAttrNameInput->GetValue();
	}

	return attrNameRet;
}

wxString AttributeCreationForm::GetInputAttrValueAtIndex(int nIndex)
{
	wxString attrValRet;

	if ((NULL != m_pAttrValuesInput) && (nIndex >= 0) && (nIndex < m_pAttrValuesInput->GetNumberOfLines()))
	{
		attrValRet = m_pAttrValuesInput->GetLineText(nIndex);
	}

	return attrValRet;
}

int AttributeCreationForm::GetNumInputAttrValues(void)
{
	int nNumAttrsRet = -1;

	if (NULL != m_pAttrValuesInput)
	{
		nNumAttrsRet = m_pAttrValuesInput->GetNumberOfLines();
	}

	return nNumAttrsRet;
}


/* ========================================================================= */
/* ========================== FileAttributesPanel ========================== */
/* ========================================================================= */
class FileAttributesPanel : public wxPanel
{
public:
	FileAttributesPanel(wxWindow* pParent);

	void OnSize(wxSizeEvent& rEvent);

	void OnAddAttrBtnClick(wxCommandEvent& rEvent);

	void SetSelectedFile(PFile pFile);
	void PopulateAttributes(PFile pFile);

private:
	PFile m_pSelectedFile;
	wxButton* m_pAddAttrBtn;
	wxSizer* m_pSizer;
	wxListBox* m_pAttrsList;
	wxStaticText* m_pText;

	AttributeCreationForm* m_pAttrForm;

	void OnSaveNewAttrBtnClick(wxCommandEvent& rEvent);
	void OnCancelNewAttrBtnClick(wxCommandEvent& rEvent);

	DECLARE_EVENT_TABLE();
};

BEGIN_EVENT_TABLE(FileAttributesPanel, wxPanel)
	EVT_SIZE(FileAttributesPanel::OnSize)
	EVT_BUTTON(GUI_ADD_ATTR_BUTTON_ID, FileAttributesPanel::OnAddAttrBtnClick)
END_EVENT_TABLE()

FileAttributesPanel::FileAttributesPanel(wxWindow* pParent) : wxPanel(pParent)
{
	m_pAttrForm = NULL;

	m_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pText = new wxStaticText(this, wxID_ANY, "Attributes");
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);
	m_pAttrsList = new wxListBox(this, wxID_ANY);
	m_pAddAttrBtn = new wxButton(this, GUI_ADD_ATTR_BUTTON_ID, "Add Attribute");
	m_pSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pSizer->Add(m_pAttrsList, 1, wxGROW);
	m_pSizer->Add(m_pAddAttrBtn);
	SetSizer(m_pSizer);

	Layout();
	Refresh();
	Update();
}

void FileAttributesPanel::SetSelectedFile(PFile file)
{
	m_pSelectedFile = file;
}

void FileAttributesPanel::OnAddAttrBtnClick(wxCommandEvent& rEvent)
{
	if (NULL != m_pSelectedFile)
	{
		m_pAttrForm = new AttributeCreationForm(this);

		if (m_pAttrForm->ShowModal() == wxID_OK)
		{
			PTag pAttrName = CreateTag(m_pAttrForm->GetInputAttrName().ToStdString());
			// TODO: Check if the attribute name already exists, if so then suggest it but don't force
			std::vector<PTag> attrValues;

			// First gather all of the attribute values and put them into a vector
			// The attribute values (which are wxStrings) will be converted to Tag* objects and 
			// will be added to the global list of tags.
			for (int i = 0; i < m_pAttrForm->GetNumInputAttrValues(); i++)
			{
				attrValues.push_back(CreateTag(m_pAttrForm->GetInputAttrValueAtIndex(i).ToStdString()));
			}

			PAttr pNewAttribute = CreateAttribute(new Attribute(pAttrName, attrValues));
			m_pSelectedFile->addAttribute(pNewAttribute);
			PopulateAttributes(m_pSelectedFile);
		}

		m_pAttrForm->Destroy();
		m_pAttrForm = NULL;
	}

	rEvent.Skip();
}

void FileAttributesPanel::PopulateAttributes(PFile file)
{
	m_pAttrsList->Clear();
	if (NULL == file)
	{
		return;
	}

	wxArrayString attrsArray;
	const std::vector<PAttr> attrs = file->getAttributes();
	wxString attrStr;
	PAttr attr;
	for (int i = 0; i < attrs.size(); i++)
	{
		attr = attrs.at(i);
		attrStr = attr->getName()->getName() + " : ";
		for (int q = 0; q < attr->getVals().size(); q++)
		{
			attrStr += attr->getVals().at(q)->getName();
			if (q != (attr->getVals().size() - 1))
			{
				attrStr += ", ";
			}
		}
		attrsArray.Add(attrStr);
	}

	if (!attrsArray.IsEmpty())
	{
		m_pAttrsList->InsertItems(attrsArray, 0);
	}
}

void FileAttributesPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}

/* ========================================================================= */
/* =========================== FileEntitiesPanel =========================== */
/* ========================================================================= */
class FileEntitiesPanel : public wxPanel
{
	DECLARE_DYNAMIC_CLASS(FileEntitiesPanel);

public:
	FileEntitiesPanel(wxWindow* pParent);
	FileEntitiesPanel();

	void OnSize(wxSizeEvent& rEvent);

	void OnAddEntityBtnClick(wxCommandEvent& rEvent);

	PFile GetSelectedFile(void);
	void SetSelectedFile(PFile pFile);
	void PopulateEntities(PFile pFile);

	//void OnEntityCreateAttr(wxCommandEvent& rEvent);

private:
	PFile m_pSelectedFile;
	wxButton* m_pAddEntityBtn;
	wxSizer* m_pSizer;
	wxListBox* m_pEntitiesList;
	wxStaticText* m_pText;

	AttributeCreationForm* m_pAttrForm;

	DECLARE_EVENT_TABLE();
};

IMPLEMENT_DYNAMIC_CLASS(FileEntitiesPanel, wxPanel);

BEGIN_EVENT_TABLE(FileEntitiesPanel, wxPanel)
	EVT_SIZE(FileEntitiesPanel::OnSize)
	EVT_BUTTON(GUI_ADD_ENTITY_BUTTON_ID, FileEntitiesPanel::OnAddEntityBtnClick)
END_EVENT_TABLE()

FileEntitiesPanel::FileEntitiesPanel() : FileEntitiesPanel(NULL)
{

}

FileEntitiesPanel::FileEntitiesPanel(wxWindow* pParent) : wxPanel(pParent)
{
	m_pSizer = new wxBoxSizer(wxVERTICAL);
	m_pText = new wxStaticText(this, wxID_ANY, "Entities");
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);
	m_pEntitiesList = new wxListBox(this, wxID_ANY);
	m_pAddEntityBtn = new wxButton(this, GUI_ADD_ENTITY_BUTTON_ID, "Add Entity");
	m_pSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pSizer->Add(m_pEntitiesList, 1, wxGROW);
	m_pSizer->Add(m_pAddEntityBtn);
	SetSizer(m_pSizer);

	Layout();
	Refresh();
	Update();
}

PFile FileEntitiesPanel::GetSelectedFile(void)
{
	return m_pSelectedFile;
}

void FileEntitiesPanel::SetSelectedFile(PFile file)
{
	m_pSelectedFile = file;
}

void OnEntityCreateAttr(wxCommandEvent& rEvent)
{
	// TODO: Avoid dynamic casts
	FileEntitiesPanel* pThis = wxDynamicCast(wxDynamicCast(rEvent.GetEventObject(), wxDialog)->GetParentForModalDialog(), FileEntitiesPanel);
	if (NULL != pThis->GetSelectedFile())
	{
		AttributeCreationForm* pAttrForm = new AttributeCreationForm(pThis);

		if (pAttrForm->ShowModal() == wxID_OK)
		{
			PTag pAttrName = CreateTag(pAttrForm->GetInputAttrName().ToStdString());
			// Check if the attribute name already exists, if so then suggest it but don't force
			std::vector<PTag> attrValues;

			for (int i = 0; i < pAttrForm->GetNumInputAttrValues(); i++)
			{
				attrValues.push_back(CreateTag(pAttrForm->GetInputAttrValueAtIndex(i).ToStdString()));
			}

			// TODO: consider passing in a reference or pointer instead
			PAttr pNewAttribute = new Attribute(pAttrName, attrValues);
			pThis->GetSelectedFile()->addAttribute(pNewAttribute);
			pThis->PopulateEntities(pThis->GetSelectedFile());
		}

		pAttrForm->Destroy();
		pAttrForm = NULL;
	}
}

void FileEntitiesPanel::OnAddEntityBtnClick(wxCommandEvent& rEvent)
{
	if (NULL != m_pSelectedFile)
	{
		wxSizer* pDiagSizer = new wxBoxSizer(wxVERTICAL);
		wxDialog* pEntityFormDiag = new wxDialog(this, wxID_ANY, "Create Entity", wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);

		/*============== Entity Name ==============*/
		wxSizer* pAttrNameSizer = new wxBoxSizer(wxHORIZONTAL);
		wxStaticText* pEntityNameText = new wxStaticText(pEntityFormDiag, wxID_ANY, "Enter Entity Name:");
		wxTextCtrl* pEntityNameInput = new wxTextCtrl(pEntityFormDiag, wxID_ANY);
		wxArrayString options;
		const std::vector<PEntity> pFileEntities = m_pSelectedFile->getEntities();
		PEntity pCurrentEntity = NULL;
		options.Add("test1"); 
		options.Add("test2");
		options.Add("test3");
		for (int i = 0; i < pFileEntities.size(); i++)
		{
			pCurrentEntity = pFileEntities.at(i);
			options.Add(pCurrentEntity->getAttribute("name")->getVals().front()->getName());
		}
		//pEntityNameInput->Insert(options, 0);
		pEntityNameInput->AutoComplete(options);
		pAttrNameSizer->Add(pEntityNameText, 0, wxLEFT | wxTOP | wxBOTTOM, 10);
		pAttrNameSizer->Add(pEntityNameInput, 1, wxGROW | wxALL, 10);

		/*============== Entity Tags ==============*/
		wxSizer* pTagsInputSizer = new wxBoxSizer(wxVERTICAL);
		wxStaticText* pTagsLabel = new wxStaticText(pEntityFormDiag, wxID_ANY, "Tags");
		wxFont font = pTagsLabel->GetFont();
		font.SetPointSize(12);
		pTagsLabel->SetFont(font);
		wxTextCtrl* pEntityTagsInput = new wxTextCtrl(pEntityFormDiag, wxID_ANY, "Enter Tags here", wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE);
		pTagsInputSizer->Add(pTagsLabel, 0, wxBOTTOM, 5);
		pTagsInputSizer->Add(pEntityTagsInput, 1, wxGROW);

		/*============== Entity Attributes ==============*/
		//wxDialog* pEntityAttrsInput =
		wxSizer* pAttrInputSizer = new wxBoxSizer(wxVERTICAL);
		wxStaticText* pAttrsLabel = new wxStaticText(pEntityFormDiag, wxID_ANY, "Attributes");
		font = pAttrsLabel->GetFont();
		font.SetPointSize(12);
		pAttrsLabel->SetFont(font);
		wxTextCtrl* pAttrNames = new wxTextCtrl(pEntityFormDiag, wxID_ANY, wxEmptyString, wxDefaultPosition, wxDefaultSize, wxTE_MULTILINE);
		pAttrNames->SetEditable(false);
		wxButton* pAttrCreateBtn = new wxButton(pEntityFormDiag, GUI_ID_ENTITY_ADD_ATTR, "Create Attribute");
		//Bind(wxEVT_BUTTON, &OnEntityCreateAttr, pEntityFormDiag, GUI_ID_ENTITY_ADD_ATTR);
		//wxButton* pCancelBtn = new wxButton(pEntityFormDiag, wxCANCEL, "Cancel");
		//wxButton* pSaveBtn = new wxButton(pEntityFormDiag, wxOK, "Save");
		
		//wxSizer* pButtonSizer = new wxBoxSizer(wxHORIZONTAL);
		pAttrInputSizer->Add(pAttrsLabel, 0, wxLEFT, 5);
		pAttrInputSizer->Add(pAttrNames, 1, wxGROW);
		pAttrInputSizer->Add(pAttrCreateBtn, 0, wxRIGHT | wxTOP | wxBOTTOM, 10);
		//pButtonSizer->Add(pCancelBtn, 1, wxEXPAND | wxALL, 5);
		//pButtonSizer->Add(pSaveBtn, 1, wxEXPAND | wxALL, 5);

		/*============== Entity Sub-Entities ==============*/
		// TODO: Complete

		wxSizer* pButtonSizer2 = pEntityFormDiag->CreateButtonSizer(wxOK | wxCANCEL);

		pDiagSizer->Add(pAttrNameSizer, 0, wxGROW);
		pDiagSizer->Add(pTagsInputSizer, 0, wxGROW);
		pDiagSizer->Add(pAttrInputSizer, 0, wxGROW);
		pDiagSizer->Add(pButtonSizer2, 0, wxALIGN_RIGHT);
		pEntityFormDiag->SetSizer(pDiagSizer);
		Layout();
		pDiagSizer->Fit(pEntityFormDiag);

		bool bExitDialog = false;
		while (!bExitDialog)
		{
			int nCommand = pEntityFormDiag->ShowModal();
			if (nCommand == wxID_OK)
			{
				PEntity pNewEntity = new Entity();

				// Gather tags
				for (int i = 0; i < pEntityTagsInput->GetNumberOfLines(); i++)
				{
					pNewEntity->addTag(new Tag(pEntityTagsInput->GetLineText(i).ToStdString()));
				}

				// Gather attributes
				// probably not much to do aside from entity name, implcitly added using the Add Attribute button
				pNewEntity->addAttribute(new Attribute("name", pEntityNameInput->GetValue().ToStdString()));

				// Gather sub entities
				// TODO:
				m_pSelectedFile->addEntity(pNewEntity);
				PopulateEntities(m_pSelectedFile);
				pEntityFormDiag->Destroy();
				bExitDialog = true;
			}
			else if (nCommand == GUI_ID_ENTITY_ADD_ATTR)
			{
				//pEntityFormDiag->Destroy();
				
			}
			else
			{
				pEntityFormDiag->Destroy();
				bExitDialog = true;
			}
		}
		
	}
	rEvent.Skip();
}

void FileEntitiesPanel::PopulateEntities(PFile file)
{
	m_pEntitiesList->Clear();
	if (NULL == file)
	{
		return;
	}

	wxArrayString EntityNamesArray;
	const std::vector<PEntity> entities = file->getEntities();
	for (int i = 0; i < entities.size(); i++)
	{
		EntityNamesArray.Add(entities.at(i)->getAttribute("name")->getVals().front()->getName());
	}

	if (EntityNamesArray.size() > 0)
	{
		m_pEntitiesList->InsertItems(EntityNamesArray, 0);
	}
}

void FileEntitiesPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}

class FileInfoPanel;

/* ========================================================================= */
/* ============================== TagginFrame ============================== */
/* ========================================================================= */
class TagginFrame : public wxFrame
{
public:
	TagginFrame(wxWindow* parent);
	ImageViewer* GetImageViewer();

	void SetTagInfoBasedOnFile(File* pFile);
	void SetSelectedImageViewer(ImageViewer* pViewer);

	/** Same as a successful File -> Add File for one path (used from menu and drag-and-drop). */
	void AddFileFromPath(const wxString& path);

	void RegisterObserver(IFilesPanelObserver* observer, ObserverRegistrationTarget target);
	void UnregisterObserver(IFilesPanelObserver* observer, ObserverRegistrationTarget target);

private:
	void OnAddFile           (wxCommandEvent& rEvent);
	void OnExit              (wxCommandEvent& rEvent);
	void OnAbout             (wxCommandEvent& rEvent);
	void OnClick             (wxMouseEvent&   rEvent);
	void OnEnter             (wxMouseEvent&   rEvent);
	void OnTrainDeepDanbooru (wxCommandEvent& rEvent);
	void OnCharHook          (wxKeyEvent&     rEvent);

	ImageViewer*   m_pImagePanel;

	FilesPanel*    m_pFilesPanel;
	wxWeakRef<FilesPanel> m_weakFilesPanel;
	FileInfoPanel* m_pTagsPanel;
};

/* Drop target must live after TagginFrame is complete so it can call AddFileFromPath. */
class TagginFileDropTarget : public wxFileDropTarget
{
public:
	explicit TagginFileDropTarget(TagginFrame* pFrame) : m_pFrame(pFrame) {}

	bool OnDropFiles(wxCoord x, wxCoord y, const wxArrayString& filenames) override
	{
		if (NULL == m_pFrame)
		{
			return false;
		}
		for (size_t i = 0; i < filenames.GetCount(); i++)
		{
			m_pFrame->AddFileFromPath(filenames[i]);
		}
		return true;
	}

private:
	TagginFrame* m_pFrame;
};

void TagginFrame::RegisterObserver(
	IFilesPanelObserver* observer,
	ObserverRegistrationTarget target)
{
	if (NULL == observer)
	{
		return;
	}

	switch (target)
	{
	case ObserverRegistrationTarget::kFilesThumbnailSelection:
	{
		FilesPanel* const fp = m_weakFilesPanel.get();
		if (NULL != fp)
		{
			fp->AddSelectionObserver(observer);
			observer->OnFilesPanelSelectionChanged(fp->GetSelectedImageViewer());
		}
	}
		break;
	default:
		break;
	}
}

void TagginFrame::UnregisterObserver(
	IFilesPanelObserver* observer,
	ObserverRegistrationTarget target)
{
	if (NULL == observer)
	{
		return;
	}

	switch (target)
	{
	case ObserverRegistrationTarget::kFilesThumbnailSelection:
	{
		FilesPanel* const fp = m_weakFilesPanel.get();
		if (NULL != fp)
		{
			fp->RemoveSelectionObserver(observer);
		}
	}
		break;
	default:
		break;
	}
}

ImageViewer* TagginFrame::GetImageViewer()
{
	return m_pImagePanel;
}

/* ========================================================================= */
/* ============================= FileInfoPanel ============================= */
/* ========================================================================= */
class FileInfoPanel : public wxPanel, public IFilesPanelObserver
{
public:
	FileInfoPanel(wxFrame* pParent);
	virtual ~FileInfoPanel();

	void PaintEvent(wxPaintEvent& event);
	void PaintNow();
	void Render(wxDC& dc);
	void OnSize(wxSizeEvent& event);

	void OnAddTagBtnClick(wxCommandEvent& rEvent);

	void AddTag(PTag tag);
	void AddAttr(PAttr attr);
	void AddEntity(PEntity entity);

	void DisplayTagsInfoBasedOnFile(PFile pFile);

	void SetSelectedFile(PFile pFile);

	void OnFilesPanelSelectionChanged(ImageViewer* selectedViewer) wxOVERRIDE;

private:
	wxStaticText* m_pText;

	wxSizer* m_pSizer;

	wxListBox* m_pTagsList;
	wxListBox* m_pAttrsList;
	wxListBox* m_pEntitiesList;

	FileTagsPanel* m_pTagsPanel;
	FileAttributesPanel* m_pAttrsPanel;
	FileEntitiesPanel* m_pEntitiesPanel;

	PFile m_pSelectedFile;

	DECLARE_EVENT_TABLE();
};

BEGIN_EVENT_TABLE(FileInfoPanel, wxPanel)

	EVT_PAINT(FileInfoPanel::PaintEvent)
	EVT_SIZE(FileInfoPanel::OnSize)
	//EVT_BUTTON(GUI_ADD_TAG_BUTTON_ID, FileInfoPanel::OnAddTagBtnClick)

END_EVENT_TABLE()

void FileInfoPanel::OnFilesPanelSelectionChanged(ImageViewer* selectedViewer)
{
	PFile pFile = NULL;
	if (NULL != selectedViewer)
	{
		pFile = selectedViewer->GetFile();
	}
	DisplayTagsInfoBasedOnFile(pFile);
}

void FileInfoPanel::SetSelectedFile(PFile pFile)
{
	m_pSelectedFile = pFile;
	m_pTagsPanel->SetSelectedFile(pFile);
	m_pAttrsPanel->SetSelectedFile(pFile);
	m_pEntitiesPanel->SetSelectedFile(pFile);
}

void FileInfoPanel::OnAddTagBtnClick(wxCommandEvent& rEvent)
{
	if (NULL != m_pSelectedFile)
	{
		wxString tagValue = wxGetTextFromUser("Enter tag");
		PTag tag = new Tag(tagValue.ToStdString());
		m_pSelectedFile->addTag(tag);
		DisplayTagsInfoBasedOnFile(m_pSelectedFile);
	}
	rEvent.Skip();
}

void FileInfoPanel::DisplayTagsInfoBasedOnFile(PFile pFile)
{
	if (NULL == pFile)
	{
		SetSelectedFile(NULL);
		m_pTagsPanel->PopulateTags(NULL);
		m_pAttrsPanel->PopulateAttributes(NULL);
		m_pEntitiesPanel->PopulateEntities(NULL);
	}
	else
	{
		SetSelectedFile(pFile);
		m_pTagsPanel->PopulateTags(pFile);
		m_pAttrsPanel->PopulateAttributes(pFile);
		m_pEntitiesPanel->PopulateEntities(pFile);
	}
}

void FileInfoPanel::Render(wxDC& dc)
{
}

void FileInfoPanel::PaintEvent(wxPaintEvent& event)
{
	wxPaintDC dc(this);
	Render(dc);
}

void FileInfoPanel::PaintNow()
{
	wxClientDC dc(this);
	Render(dc);
}

void FileInfoPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}

void FileInfoPanel::AddTag(PTag tag)
{

}

void FileInfoPanel::AddAttr(PAttr attr)
{

}

void FileInfoPanel::AddEntity(PEntity entity)
{

}

FileInfoPanel::FileInfoPanel(wxFrame* pParent)
	: wxPanel(pParent)
{
	m_pSizer = new wxBoxSizer(wxVERTICAL);

	m_pTagsPanel = new FileTagsPanel(this);
	m_pAttrsPanel = new FileAttributesPanel(this);
	m_pEntitiesPanel = new FileEntitiesPanel(this);

	m_pSizer->Add(m_pTagsPanel, 1, wxGROW);
	m_pSizer->Add(m_pAttrsPanel, 1, wxGROW);
	m_pSizer->Add(m_pEntitiesPanel, 1, wxGROW);

	SetSizer(m_pSizer);

	TagginFrame* const pFrame = static_cast<TagginFrame*>(pParent);
	pFrame->RegisterObserver(this, ObserverRegistrationTarget::kFilesThumbnailSelection);

	Layout();
	Refresh();
	Update();
}

FileInfoPanel::~FileInfoPanel()
{
	TagginFrame* const pFrame = static_cast<TagginFrame*>(GetParent());
	if (NULL != pFrame)
	{
		pFrame->UnregisterObserver(this, ObserverRegistrationTarget::kFilesThumbnailSelection);
	}
}

bool FilesPanel::RequestDeleteSelectedFile(wxWindow* dialogParent)
{
	bool bRemoved = false;

	if (NULL != m_pSelectedImageViewer)
	{
		PFile pFile = m_pSelectedImageViewer->GetFile();
		if (NULL == pFile)
		{
			wxLogWarning("Selected thumbnail has no file.");
		}
		else
		{
			const wxString pathMsg = wxString::FromUTF8(pFile->GetFilePath());
			const wxString msg =
				"Remove this file from the catalog?\n\n" + pathMsg +
				"\n\nThe file row and all tag, attribute, and entity links for this file will be "
				"removed from the database. Existing tags, attributes, and entities are not deleted.";
			wxMessageDialog dlg(
				dialogParent,
				msg,
				"Confirm remove file",
				wxYES_NO | wxNO_DEFAULT | wxICON_QUESTION
			);

			if (dlg.ShowModal() == wxID_YES)
			{
				if (!DeleteFileFromDatabase(pFile))
				{
					wxLogError("Could not remove the file from the database.");
				}
				else
				{
					ImageViewer* pView = m_pSelectedImageViewer;
					RemoveImageViewer(pView);

					if (!TagManager::instance().removeFile(pFile))
					{
						wxLogError("Removed from database but failed to unregister the file in memory.");
					}
					else
					{
						if (m_Images.empty())
						{
							NotifySelectionObservers();
						}
						else
						{
							m_nCurrentPage = 0;
							LayoutThumbnailGrid();
							SetSelectedImageViewer(m_Images[0]);
						}

						bRemoved = true;
					}
				}
			}
		}
	}

	return bRemoved;
}

void TagginFrame::SetTagInfoBasedOnFile(File* pFile)
{
	m_pTagsPanel->SetSelectedFile(pFile);
	m_pTagsPanel->DisplayTagsInfoBasedOnFile(pFile);
}

void TagginFrame::SetSelectedImageViewer(ImageViewer* pViewer)
{
	FilesPanel* const fp = m_weakFilesPanel.get();
	if (NULL != fp)
	{
		fp->SetSelectedImageViewer(pViewer);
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
	if (path.empty())
	{
		return;
	}

	File* pFile = new File();
	pFile->SetFilePath(path.ToStdString());
	// TODO: don't touch the global list here, ideally a callback is used to notify that a file was added.
	TagManager::instance().addFile(pFile);
	FilesPanel* const fp = m_weakFilesPanel.get();
	if (NULL != fp)
	{
		fp->AddFile(pFile);
	}
}

void TagginFrame::OnAddFile(wxCommandEvent& rEvent)
{
	wxLogMessage("Tag!");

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
	bool bSkipEvent = true;

	const int key = rEvent.GetKeyCode();
	if (key == WXK_DELETE || key == WXK_NUMPAD_DELETE)
	{
		wxWindow* focus = wxWindow::FindFocus();
		FilesPanel* const fp = m_weakFilesPanel.get();
		if (NULL != fp)
		{
			const bool bFocusInFilesColumn =
				(NULL != focus)
				&& (fp->IsDescendant(focus) || (focus == fp));
			if (
				bFocusInFilesColumn
				&& fp->RequestDeleteSelectedFile(this))
			{
				bSkipEvent = false;
			}
		}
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
	std::vector<PFile>* pNewFiles = DeepDanbooruMgr.GetNewFiles();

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
	std::vector<PTag>* pNewTags = DeepDanbooruMgr.GetNewTags();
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

	wxMenu* pMenuFile = new wxMenu();
	pMenuFile->Append(GUI_ID_ADD_FILE, "&Add File");
	pMenuFile->AppendSeparator();
	pMenuFile->Append(wxID_EXIT);

	wxMenu* pMenuTrain = new wxMenu();
	pMenuTrain->Append(GUI_ID_TRAIN_DEEPDANBOORU, "&Train DeepDanbooru");
	
	wxMenu* pMenuHelp = new wxMenu();
	pMenuHelp->Append(wxID_ABOUT);

	wxMenuBar* pMenuBar = new wxMenuBar();
	pMenuBar->Append(pMenuFile, "&File");
	pMenuBar->Append(pMenuTrain, "&Train");
	pMenuBar->Append(pMenuHelp, "&Help");

	SetMenuBar(pMenuBar);

	CreateStatusBar();
	SetStatusText("We do a lil' Taggin");

	Bind(wxEVT_MENU, &TagginFrame::OnAddFile, this, GUI_ID_ADD_FILE);
	Bind(wxEVT_MENU, &TagginFrame::OnTrainDeepDanbooru, this, GUI_ID_TRAIN_DEEPDANBOORU);
	Bind(wxEVT_MENU, &TagginFrame::OnAbout, this, wxID_ABOUT);
	Bind(wxEVT_MENU, &TagginFrame::OnExit, this, wxID_EXIT);
	Bind(wxEVT_CHAR_HOOK, &TagginFrame::OnCharHook, this);

	wxSizer* pSizer = new wxBoxSizer(wxHORIZONTAL);

	m_pFilesPanel = new FilesPanel(this);
	m_weakFilesPanel = m_pFilesPanel;
	m_pTagsPanel = new FileInfoPanel(this);

	pSizer->Add(m_pFilesPanel, 1, wxGROW);
	pSizer->Add(m_pTagsPanel, 1, wxGROW);

	SetSizer(pSizer);

	m_pFilesPanel->Show();
	m_pTagsPanel->Show();

	/* Child windows get hit-testing first; set targets on the main content areas. */
	m_pFilesPanel->SetDropTarget(new TagginFileDropTarget(this));
	m_pTagsPanel->SetDropTarget(new TagginFileDropTarget(this));
	SetDropTarget(new TagginFileDropTarget(this));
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

	LoadAllFilesFromDatabase();

	m_pFrame = new TagginFrame(this->GetTopWindow());

	bRet = m_pFrame->Show();

	return bRet;
}

wxIMPLEMENT_APP(TagginApp);

#define SQLITE_PREPARE_FLAGS_NONE                      -1

#define SQL_TABLE_TAGS_ID_COL_IDX                       0
#define SQL_TABLE_TAGS_NAME_COL_IDX                     1

#define SQL_TABLE_ATTRIBUTES_ID_COL_IDX                 0
#define SQL_TABLE_ATTRIBUTES_NAME_TAG_ID_COL_IDX        1

#define SQL_TABLE_ATTRIBUTE_VALUES_ATTRIBUTE_ID_COL_IDX 0
#define SQL_TABLE_ATTRIBUTE_VALUES_VALUE_TAG_ID_COL_IDX 1

#define SQL_TABLE_ENTITIES_ID_COL_IDX                   0

#define SQL_TABLE_FILES_ID_COL_IDX                      0
#define SQL_TABLE_FILES_FILEPATH_COL_IDX                1
void LoadAllFilesFromDatabase(void)
{
	int           nRet                                = RET_OK;
	sqlite3*      pDatabase                           = NULL;
	sqlite3_stmt* pSelecFilesStatement                = NULL;
	sqlite3_stmt* pSelectTagsStatement                = NULL;
	sqlite3_stmt* pSelectAttrsStatement               = NULL;
	sqlite3_stmt* pSelectEntitiesStatement            = NULL;
	char          szSqlSelectAllTags[BUFFER_SIZE]     = { "\0" };
	char          szSqlSelectAllAttrs[BUFFER_SIZE]    = { "\0" };
	char          szSqlSelectAllEntities[BUFFER_SIZE] = { "\0" };
	char          szSqlSelectAllFiles[BUFFER_SIZE]    = { "\0" };

	snprintf(
		szSqlSelectAllTags,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllTags),
		"SELECT id, val FROM tags;"
	);

	snprintf(
		szSqlSelectAllAttrs,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllAttrs),
		"SELECT id, name_tag_id FROM attributes;"
	);

	snprintf(
		szSqlSelectAllEntities,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
		"SELECT id FROM entities;"
	);

	snprintf(
		szSqlSelectAllFiles,
		ARRAY_ELEMENT_COUNT(szSqlSelectAllFiles),
		"SELECT id, filepath FROM files;"
	);

	if (sqlite3_open(TAGGING_DATABASE_FILEPATH, &pDatabase) != SQLITE_OK)
	{
		wxLogError("%s: Failed to open database file (%s)", __FUNCTION__, TAGGING_DATABASE_FILEPATH);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllTags, SQLITE_PREPARE_FLAGS_NONE, &pSelectTagsStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("%s: Failed to prepare sql statement for tags: %d", __FUNCTION__, nRet);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllAttrs, SQLITE_PREPARE_FLAGS_NONE, &pSelectAttrsStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("%s: Failed to prepare sql statement for attributes: %d", __FUNCTION__, nRet);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, SQLITE_PREPARE_FLAGS_NONE, &pSelectEntitiesStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("%s: Failed to prepare sql statement for entities: %d", __FUNCTION__, nRet);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllFiles, SQLITE_PREPARE_FLAGS_NONE, &pSelecFilesStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("%s: Failed to prepare sql statement for files: %d", __FUNCTION__, nRet);
	}
	else
	{
		Tag*          pTag               = NULL;
		Attr*         pAttr              = NULL;
		Entity*       pEntity            = NULL;
		File*         pFile              = NULL;

		sqlite3_stmt* pAttrVals          = NULL;
		sqlite3_stmt* pEntityTags        = NULL;
		sqlite3_stmt* pEntityAttrs       = NULL;
		sqlite3_stmt* pEntitySubEntities = NULL;
		sqlite3_stmt* pFileTags          = NULL;
		sqlite3_stmt* pFileAttrs         = NULL;
		sqlite3_stmt* pFileEntities      = NULL;

		bool          bValidAttr         = true;
		bool          bValidEntity       = true;
		bool          bValidFile         = true;

		// Load all tags first
		while (sqlite3_step(pSelectTagsStatement) == SQLITE_ROW)
		{
			const int nTagId = sqlite3_column_int(pSelectTagsStatement, SQL_TABLE_TAGS_ID_COL_IDX);
			const unsigned char* pszTagName = sqlite3_column_text(pSelectTagsStatement, SQL_TABLE_TAGS_NAME_COL_IDX);

			if ((nTagId >= 0) && (pszTagName != NULL))
			{
				pTag = new Tag(nTagId, pszTagName);
				TagManager::instance().addTag(pTag);
			}
		}

		// Then load all attributes
		while (sqlite3_step(pSelectAttrsStatement) == SQLITE_ROW)
		{
			// This part requires querying all value tags based on the current name tag
			const int nAttrId    = sqlite3_column_int(pSelectAttrsStatement, SQL_TABLE_ATTRIBUTES_ID_COL_IDX);
			const int nNameTagId = sqlite3_column_int(pSelectAttrsStatement, SQL_TABLE_ATTRIBUTES_NAME_TAG_ID_COL_IDX);

			if (nAttrId < 0)
			{
				wxLogError("ID returned for attribute [%d] was negative!", nAttrId);
			}
			else if (nNameTagId < 0)
			{
				wxLogError("ID returned for name_tag_id [%d] was negative!", nNameTagId);
			}
			else
			{
				Tag* pNameTag = NULL;

				pNameTag = GetTagById(nNameTagId);
				if (NULL == pNameTag)
				{
					wxLogError("Failed to find Tag object for name_tag_id %d", nNameTagId);
					bValidAttr = false;
				}
				else
				{
					pAttr = new Attr();
					bValidAttr = true;
				
					pAttr->SetId(nAttrId);
					pAttr->setName(pNameTag);

					snprintf(
						szSqlSelectAllAttrs,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllAttrs),
						"SELECT value_tag_id FROM attribute_values WHERE attribute_id = %d;",
						nAttrId
					);

					if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllAttrs, -1, &pAttrVals, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement: %d", nRet);
						bValidAttr = false;
					}
					else
					{
						Tag* pValueTag = NULL;

						// Step through all corresponding value_tag_ids, grab the actual tag object address from the 
						// list of allTags in memory using the value_tag_id
						while (sqlite3_step(pAttrVals) == SQLITE_ROW)
						{
							const int nValueTagId = sqlite3_column_int(pAttrVals, 0);

							if (nValueTagId < 0)
							{
								wxLogError("ID returned for value_tag_id [%d] was negative!", nValueTagId);
								bValidAttr = false;
							}
							else
							{
								pValueTag = GetTagById(nValueTagId);

								if (NULL == pValueTag)
								{
									wxLogError("Failed to find Tag object for value_tag_id %d", nValueTagId);
									bValidAttr = false;
								}
								else
								{
									pAttr->addVal(pValueTag);
								}
							}
						}

						sqlite3_finalize(pAttrVals);
						pAttrVals = NULL;

						if (!bValidAttr && (NULL != pAttr))
						{
							delete pAttr;
							pAttr = NULL;
						}
						else
						{
							TagManager::instance().addAttribute(pAttr);
						}
					}
				}
			}
		}

		// Load all entities
		// Need to first load entity's tags and attributes first, then load their sub-entities after they've all been created.
		while (sqlite3_step(pSelectEntitiesStatement) == SQLITE_ROW)
		{
			const int nEntityId = sqlite3_column_int(pSelectEntitiesStatement, SQL_TABLE_FILES_ID_COL_IDX);

			if (nEntityId < 0)
			{
				wxLogError("ID returned for entity [%d] was negative!", nEntityId);
			}
			else
			{
				// TODO: make constructor with id param
				pEntity = new Entity();
				pEntity->SetId(nEntityId);

				bValidEntity = true;

				// Grab all contained tags first
				snprintf(
					szSqlSelectAllEntities,
					ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
					"SELECT tag_id FROM entity_tags WHERE entity_id = %d;",
					nEntityId
				);

				if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, -1, &pEntityTags, NULL)) != SQLITE_OK)
				{
					wxLogError("Failed to prepare sql statement: %d", nRet);
					bValidEntity = false;
				}
				else
				{
					Tag* pEntityTag = NULL;

					while (sqlite3_step(pEntityTags) == SQLITE_ROW)
					{
						const int nTagId = sqlite3_column_int(pEntityTags, 0);

						if (nTagId < 0)
						{
							wxLogError("ID returned for tag [%d] was negative!", nTagId);
							bValidEntity = false;
						}
						else
						{
							pEntityTag = GetTagById(nTagId);
							if (NULL == pEntityTag)
							{
								wxLogError("GetTagById() returned NULL unexpectedly for ID [%d]!", nTagId);
								bValidEntity = false;
							}
							else
							{
								pEntity->addTag(pEntityTag);
							}
						}
					}

					sqlite3_finalize(pEntityTags);
					pEntityTags = NULL;
				}

				if (bValidEntity)
				{
					// Load all contained attributes next
					snprintf(
						szSqlSelectAllEntities,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
						"SELECT attribute_id FROM entity_attributes WHERE entity_id = %d;",
						nEntityId
					);

					if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, -1, &pEntityAttrs, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement: %d", nRet);
						bValidEntity = false;
					}
					else
					{
						Attr* pEntityAttr = NULL;

						while (sqlite3_step(pEntityAttrs) == SQLITE_ROW)
						{
							const int nAttrId = sqlite3_column_int(pEntityAttrs, 0);

							if (nAttrId < 0)
							{
								wxLogError("ID returned for attribute [%d] was negative!", nAttrId);
								bValidEntity = false;
							}
							else
							{
								pEntityAttr = GetAttrById(nAttrId);
								if (NULL == pEntityAttr)
								{
									wxLogError("GetAttrById() returned NULL unexpectedly for ID [%d]!", nAttrId);
									bValidEntity = false;
								}
								else
								{
									pEntity->addAttribute(pEntityAttr);
								}
							}
						}
					}

					sqlite3_finalize(pEntityAttrs);
					pEntityAttrs = NULL;
				}

				if (!bValidEntity && (NULL != pEntity))
				{
					delete pEntity;
					pEntity = NULL;
				}
				else
				{
					TagManager::instance().addEntity(pEntity);
				}
			}
		}

		// Load all sub entities for each entity now since all entities have been created and loaded to memory
		sqlite3_finalize(pSelectEntitiesStatement);
		pSelectEntitiesStatement = NULL;

		snprintf(
			szSqlSelectAllEntities,
			ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
			"SELECT id FROM entities;"
		);

		if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, -1, &pSelectEntitiesStatement, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare sql statement: %d", nRet);
		}
		else
		{
			while (sqlite3_step(pSelectEntitiesStatement) == SQLITE_ROW)
			{
				const int nEntityId = sqlite3_column_int(pSelectEntitiesStatement, SQL_TABLE_FILES_ID_COL_IDX);

				pEntity = GetEntityById(nEntityId);
				if (NULL == pEntity)
				{
					wxLogError("GetEntityById() returned NULL unexpectedly for ID [%d]!", nEntityId);
				}
				else
				{
					// Load all contained sub entities
					snprintf(
						szSqlSelectAllEntities,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
						"SELECT sub_entity_id FROM entity_sub_entities WHERE entity_id = %d;",
						nEntityId
					);

					if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, -1, &pEntitySubEntities, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement: %d", nRet);
					}
					else
					{
						Entity* pSubEntity = NULL;
						while (sqlite3_step(pEntitySubEntities) == SQLITE_ROW)
						{
							const int nSubEntityId = sqlite3_column_int(pEntitySubEntities, 0);

							pSubEntity = GetEntityById(nSubEntityId);
							if (NULL == pSubEntity)
							{
								wxLogError("GetEntityById() returned NULL unexpectedly for ID [%d]!", nSubEntityId);
							}
							else
							{
								pEntity->addSubEntity(pSubEntity);
							}
						}

						sqlite3_finalize(pEntitySubEntities);
						pEntitySubEntities = NULL;
					}
				}
			}
		}

		// Finally load all files
		while (sqlite3_step(pSelecFilesStatement) == SQLITE_ROW)
		{
			const int nFileId = sqlite3_column_int(pSelecFilesStatement, SQL_TABLE_FILES_ID_COL_IDX);
			const unsigned char* pszFilePath = sqlite3_column_text(
				pSelecFilesStatement,
				SQL_TABLE_FILES_FILEPATH_COL_IDX
			);

			if (nFileId < 0)
			{
				wxLogError("ID returned for file [%d] was negative!", nFileId);
			}
			else if (pszFilePath == NULL)
			{
				wxLogError("Missing filepath for file id [%d]!", nFileId);
			}
			else
			{
				pFile      = new File(nFileId, pszFilePath);
				bValidFile = true;

				// Grab all contained tags first
				snprintf(
					szSqlSelectAllFiles,
					ARRAY_ELEMENT_COUNT(szSqlSelectAllFiles),
					"SELECT tag_id FROM file_tags WHERE file_id = %d;",
					nFileId
				);

				if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllFiles, -1, &pFileTags, NULL)) != SQLITE_OK)
				{
					wxLogError("Failed to prepare sql statement: %d", nRet);
					bValidFile = false;
				}
				else
				{
					Tag* pFileTag = NULL;

					while (sqlite3_step(pFileTags) == SQLITE_ROW)
					{
						const int nTagId = sqlite3_column_int(pFileTags, 0);

						if (nTagId < 0)
						{
							wxLogError("ID returned for tag_id [%d] was negative!", nTagId);
							bValidFile = false;
						}
						else
						{
							pFileTag = GetTagById(nTagId);
							if (NULL == pFileTag)
							{
								wxLogError("GetTagById() returned NULL unexpectedly for ID [%d]!", nTagId);
								bValidFile = false;
							}
							else
							{
								pFile->addTag(pFileTag);
							}
						}
					}

					sqlite3_finalize(pFileTags);
					pFileTags = NULL;
				}

				if (bValidFile)
				{
					// Load all contained attributes next
					snprintf(
						szSqlSelectAllFiles,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllFiles),
						"SELECT attribute_id FROM file_attributes WHERE file_id = %d;",
						nFileId
					);

					if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllFiles, -1, &pFileAttrs, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement: %d", nRet);
						bValidFile = false;
					}
					else
					{
						Attr* pFileAttr = NULL;

						while (sqlite3_step(pFileAttrs) == SQLITE_ROW)
						{
							const int nAttrId = sqlite3_column_int(pFileAttrs, 0);

							if (nAttrId < 0)
							{
								wxLogError("ID returned for attribute_id [%d] was negative!", nAttrId);
								bValidFile = false;
							}
							else
							{
								pFileAttr = GetAttrById(nAttrId);
								if (NULL == pFileAttr)
								{
									wxLogError("GetAttrById() returned NULL unexpectedly for ID [%d]!", nAttrId);
									bValidFile = false;
								}
								else
								{
									pFile->addAttribute(pFileAttr);
								}
							}
						}
					}

					sqlite3_finalize(pFileAttrs);
					pFileAttrs = NULL;
				}

				if (bValidFile)
				{
					// Load all contained entities next
					snprintf(
						szSqlSelectAllFiles,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllFiles),
						"SELECT entity_id FROM file_entities WHERE file_id = %d;",
						nFileId
					);

					if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllFiles, -1, &pFileEntities, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement: %d", nRet);
						bValidFile = false;
					}
					else
					{
						Entity* pFileEntity = NULL;

						while (sqlite3_step(pFileEntities) == SQLITE_ROW)
						{
							const int nEntityId = sqlite3_column_int(pFileEntities, 0);

							if (nEntityId < 0)
							{
								wxLogError("ID returned for entity_id [%d] was negative!", nEntityId);
								bValidFile = false;
							}
							else
							{
								pFileEntity = GetEntityById(nEntityId);
								if (NULL == pFileEntity)
								{
									wxLogError("GetEntityById() returned NULL unexpectedly for ID [%d]!", nEntityId);
									bValidFile = false;
								}
								else
								{
									pFile->addEntity(pFileEntity);
								}
							}
						}
					}

					sqlite3_finalize(pFileEntities);
					pFileEntities = NULL;
				}

				if (!bValidFile && (NULL != pFile))
				{
					delete pFile;
					pFile = NULL;
				}
				else
				{
					TagManager::instance().addFile(pFile);
				}
			}
		}

		sqlite3_finalize(pSelecFilesStatement);
		pSelecFilesStatement = NULL;
		sqlite3_finalize(pSelectEntitiesStatement);
		pSelectEntitiesStatement = NULL;
		sqlite3_finalize(pSelectAttrsStatement);
		pSelectAttrsStatement = NULL;
		sqlite3_finalize(pSelectTagsStatement);
		pSelectTagsStatement = NULL;
	}

	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}
}

void LoadAllTagsFromDatabase(void)
{

}

void LoadAllAttrsFromDatabase(void)
{

}

void LoadAllEntitiesFromDatabase(void)
{

}

void SaveTagToDatabase(Tag* pTag)
{
	sqlite3*      pTagsDatabase               = NULL;
	sqlite3_stmt* pSqlStmt                    = NULL;
	const char*   pszDatabaseFilePath         = TAGGING_DATABASE_FILEPATH;
	int           nSqlite3Ret                 = SQLITE_ERROR;

	if (NULL == pTag)
	{
		wxLogError("Incoming tag is NULL!");
	}
	else if (sqlite3_open(pszDatabaseFilePath, &pTagsDatabase) != SQLITE_OK)
	{
		wxLogError("Failed to open database file (%s)", pszDatabaseFilePath);
	}
	else
	{
		const std::string sName      = pTag->getName();
		static const char szSelect[] = "SELECT id FROM tags WHERE val = ?;";

		if ((nSqlite3Ret = sqlite3_prepare_v2(pTagsDatabase, szSelect, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare tag lookup: %d", nSqlite3Ret);
		}
		else if (
			(nSqlite3Ret = sqlite3_bind_text(
				pSqlStmt,
				1,
				sName.c_str(),
				(int)sName.length(),
				SQLITE_STATIC
			)) != SQLITE_OK
		)
		{
			wxLogError("Failed to bind tag name for lookup: %d", nSqlite3Ret);
		}
		else
		{
			nSqlite3Ret = sqlite3_step(pSqlStmt);
			if (nSqlite3Ret == SQLITE_ROW)
			{
				pTag->SetId(static_cast<ENTITY_ID_T>(sqlite3_column_int(pSqlStmt, 0)));
				wxLogDebug("Tag [%s] already in database (id = %d)", sName.c_str(), (int)pTag->GetId());
			}
			else if (nSqlite3Ret != SQLITE_DONE)
			{
				wxLogError("sqlite3_step() failed on tag lookup: %d", nSqlite3Ret);
			}
			else
			{
				sqlite3_finalize(pSqlStmt);
				pSqlStmt = NULL;

				static const char szInsert[] = "INSERT INTO tags (val) VALUES (?);";
				if ((nSqlite3Ret = sqlite3_prepare_v2(pTagsDatabase, szInsert, -1, &pSqlStmt, NULL)) != SQLITE_OK)
				{
					wxLogError("Failed to prepare tag insert: %d", nSqlite3Ret);
				}
				else if (
					(nSqlite3Ret = sqlite3_bind_text(
						pSqlStmt,
						1,
						sName.c_str(),
						(int)sName.length(),
						SQLITE_STATIC
					)) != SQLITE_OK
				)
				{
					wxLogError("Failed to bind tag name for insert: %d", nSqlite3Ret);
				}
				else if ((nSqlite3Ret = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
				{
					wxLogError("Failed to execute tag insert: %d", nSqlite3Ret);
				}
				else
				{
					pTag->SetId(static_cast<ENTITY_ID_T>(sqlite3_last_insert_rowid(pTagsDatabase)));
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}

}

bool SaveAttrToDatabase(Attr* pAttr)
{
	bool          bRet                    = false;
	sqlite3*      pDatabase               = NULL;
	sqlite3_stmt* pSqlStmt                = NULL;
	const char*   pszDatabaseFilePath     = TAGGING_DATABASE_FILEPATH;
	int           nSqlite3Ret             = SQLITE_ERROR;

	if (NULL == pAttr)
	{
		wxLogError("Incoming attribute is NULL!");
	}
	else if (NULL == pAttr->getName())
	{
		wxLogError("Attribute has no name tag!");
	}
	else
	{
		PTag pNameT = pAttr->getName();
		if (static_cast<int>(pNameT->GetId()) <= INVALID_ID)
		{
			SaveTagToDatabase(pNameT);
		}
		if (static_cast<int>(pNameT->GetId()) <= INVALID_ID)
		{
			wxLogError("Attribute name tag could not be persisted.");
		}
		else
		{
			const std::vector<PTag>& rVals     = pAttr->getVals();
			bool                     bTagsOk = true;
			for (size_t t = 0; t < rVals.size(); t++)
			{
				PTag pVal = rVals[t];
				if (NULL == pVal)
				{
					continue;
				}
				if (static_cast<int>(pVal->GetId()) <= INVALID_ID)
				{
					SaveTagToDatabase(pVal);
				}
				if (static_cast<int>(pVal->GetId()) <= INVALID_ID)
				{
					wxLogError("Value tag at index [%d] could not be persisted.", (int)t);
					bTagsOk = false;
					break;
				}
			}
			if (bTagsOk)
			{
				if (sqlite3_open(pszDatabaseFilePath, &pDatabase) != SQLITE_OK)
				{
					wxLogError("Failed to open database file (%s)", pszDatabaseFilePath);
				}
				else
				{
					const int nNameTagId = static_cast<int>(pNameT->GetId());
					static const char szSelect[] = "SELECT id FROM attributes WHERE name_tag_id = ?;";

					if ((nSqlite3Ret = sqlite3_prepare_v2(pDatabase, szSelect, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare attribute lookup: %d", nSqlite3Ret);
					}
					else if ((nSqlite3Ret = sqlite3_bind_int(pSqlStmt, 1, nNameTagId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind name_tag_id: %d", nSqlite3Ret);
					}
					else
					{
						nSqlite3Ret = sqlite3_step(pSqlStmt);
						if (nSqlite3Ret == SQLITE_ROW)
						{
							pAttr->SetId(
								static_cast<ENTITY_ID_T>(sqlite3_column_int(pSqlStmt, 0))
							);
							wxLogDebug("Attribute for name_tag_id [%d] already in database (id = %d)", nNameTagId, (int)pAttr->GetId());
							sqlite3_finalize(pSqlStmt);
							pSqlStmt = NULL;
							bRet     = true;
						}
						else if (nSqlite3Ret != SQLITE_DONE)
						{
							wxLogError("sqlite3_step() failed on attribute lookup: %d", nSqlite3Ret);
						}
						else
						{
							sqlite3_finalize(pSqlStmt);
							pSqlStmt = NULL;

							static const char szInsert[] = "INSERT INTO attributes (name_tag_id) VALUES (?);";
							if ((nSqlite3Ret = sqlite3_prepare_v2(pDatabase, szInsert, -1, &pSqlStmt, NULL)) != SQLITE_OK)
							{
								wxLogError("Failed to prepare attribute insert: %d", nSqlite3Ret);
							}
							else if ((nSqlite3Ret = sqlite3_bind_int(pSqlStmt, 1, nNameTagId)) != SQLITE_OK)
							{
								wxLogError("Failed to bind name_tag_id for insert: %d", nSqlite3Ret);
							}
							else if ((nSqlite3Ret = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
							{
								wxLogError("Failed to execute attribute insert: %d", nSqlite3Ret);
							}
							else
							{
								const sqlite3_int64 nAttrRowId = sqlite3_last_insert_rowid(pDatabase);
								pAttr->SetId(static_cast<ENTITY_ID_T>(nAttrRowId));

								sqlite3_finalize(pSqlStmt);
								pSqlStmt = NULL;

								static const char szValIns[] =
									"INSERT INTO attribute_values (attribute_id, value_tag_id) VALUES (?, ?);";
								if ((nSqlite3Ret = sqlite3_prepare_v2(pDatabase, szValIns, -1, &pSqlStmt, NULL)) != SQLITE_OK)
								{
									wxLogError("Failed to prepare attribute_values insert: %d", nSqlite3Ret);
								}
								else
								{
									bool                     bValuesOk = true;
									const std::vector<PTag>& rVals     = pAttr->getVals();

									for (size_t i = 0; i < rVals.size(); i++)
									{
										PTag pValTag = rVals[i];
										if (NULL == pValTag)
										{
											wxLogError("Attribute value tag is NULL at index [%d]", (int)i);
											bValuesOk = false;
											break;
										}
										if (static_cast<int>(pValTag->GetId()) <= INVALID_ID)
										{
											wxLogError(
												"Value tag at index [%d] is not persisted; save tags first.",
												(int)i
											);
											bValuesOk = false;
											break;
										}
										if ((nSqlite3Ret = sqlite3_bind_int64(pSqlStmt, 1, nAttrRowId)) != SQLITE_OK)
										{
											wxLogError("Failed to bind attribute_id: %d", nSqlite3Ret);
											bValuesOk = false;
											break;
										}
										if (
											(nSqlite3Ret = sqlite3_bind_int(
												pSqlStmt,
												2,
												static_cast<int>(pValTag->GetId())
											)) != SQLITE_OK
										)
										{
											wxLogError("Failed to bind value_tag_id: %d", nSqlite3Ret);
											bValuesOk = false;
											break;
										}
										nSqlite3Ret = sqlite3_step(pSqlStmt);
										if (nSqlite3Ret != SQLITE_DONE)
										{
											wxLogError("Failed to insert attribute_values row: %d", nSqlite3Ret);
											bValuesOk = false;
											break;
										}
										nSqlite3Ret = sqlite3_reset(pSqlStmt);
										if (nSqlite3Ret != SQLITE_OK)
										{
											wxLogError("sqlite3_reset failed: %d", nSqlite3Ret);
											bValuesOk = false;
											break;
										}
									}

									if (bValuesOk)
									{
										bRet = true;
									}
								}
							}
						}
					}

					if (NULL != pSqlStmt)
					{
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
					}
				}
			}
		}
	}

	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}

	return bRet;
}

bool SaveEntityToDatabase(Entity* pEntity)
{
	bool          bRet                    = false;
	sqlite3*      pDatabase               = NULL;
	sqlite3_stmt* pSqlStmt                = NULL;
	const char*   pszDatabaseFilePath     = TAGGING_DATABASE_FILEPATH;
	int           nSqlite3Ret             = SQLITE_ERROR;

	if (NULL == pEntity)
	{
		wxLogError("Incoming entity is NULL!");
	}
	else if (DoesEntityExistInDatabase(pEntity))
	{
		bRet = true;
	}
	else if (sqlite3_open(pszDatabaseFilePath, &pDatabase) != SQLITE_OK)
	{
		wxLogError("Failed to open database file (%s)", pszDatabaseFilePath);
	}
	else
	{
		static const char szInsert[] = "INSERT INTO entities DEFAULT VALUES;";

		if ((nSqlite3Ret = sqlite3_prepare_v2(pDatabase, szInsert, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare entity insert: %d", nSqlite3Ret);
		}
		else if ((nSqlite3Ret = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
		{
			wxLogError("Failed to execute entity insert: %d", nSqlite3Ret);
		}
		else
		{
			pEntity->SetId(static_cast<ENTITY_ID_T>(sqlite3_last_insert_rowid(pDatabase)));
			bRet = true;
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pDatabase)
	{
		sqlite3_close(pDatabase);
	}

	return bRet;
}

bool DoesEntityExistInDatabase(Entity* pEntity)
{
	sqlite3* pDatabase     = NULL;
	bool     bEntityExists = false;

	if (NULL == pEntity)
	{
		wxLogError("Entity is NULL");
	}
	else
	{
		const std::string sSelectEntity = "SELECT * FROM entities "
			"WHERE id = '" + std::to_string(pEntity->GetId()) + "';";
		sqlite3_stmt* pSelectStatement = NULL;
		int nSqlRet = SQLITE_ERROR;
		if (sqlite3_open(TAGGING_DATABASE_FILEPATH, &pDatabase) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s)",
				TAGGING_DATABASE_FILEPATH
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pDatabase,
			sSelectEntity.c_str(), -1, &pSelectStatement, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare sql statement: [%s] | Error code = %d", sSelectEntity, nSqlRet);
		}
		else if (((nSqlRet = sqlite3_step(pSelectStatement)) != SQLITE_DONE) && (nSqlRet != SQLITE_ROW))
		{
			wxLogError("Invalid SQL return code: [%d]", nSqlRet);
		}
		else
		{
			bEntityExists = (nSqlRet == SQLITE_ROW);
		}
	}

	return bEntityExists;
}

bool SaveFileEntitiesToDatabase(File* pFile)
{
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = TAGGING_DATABASE_FILEPATH;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else
	{
		const std::string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare file lookup: %d", nSqlRet);
		}
		else if (
			(nSqlRet = sqlite3_bind_text(
				pSqlStmt,
				1,
				sFilePath.c_str(),
				(int)sFilePath.length(),
				SQLITE_STATIC
			)) != SQLITE_OK
		)
		{
			wxLogError("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_ROW)
		{
			if (nSqlRet == SQLITE_DONE)
			{
				wxLogInfo("File does not exist in database; save the file row first.");
			}
			else
			{
				wxLogError("File lookup failed: invalid SQL return code [%d]", nSqlRet);
			}
		}
		else
		{
			const int nFileId = sqlite3_column_int(pSqlStmt, 0);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if (nFileId <= INVALID_ID)
			{
				wxLogError("Invalid file id read from database [%d]", nFileId);
			}
			else
			{
				const std::vector<PEntity>& entities = pFile->getEntities();
				bRet = true;

				static const char szSelectEntity[]   = "SELECT id FROM entities WHERE id = ?;";
				static const char szInsertFileEntity[] =
					"INSERT INTO file_entities (file_id, entity_id) VALUES (?, ?);";

				for (int i = 0; i < (int)entities.size(); i++)
				{
					Entity* pCurrentEntity = entities.at(i);
					if (NULL == pCurrentEntity)
					{
						wxLogError("Entity is NULL at index [%d]!", i);
						bRet = false;
						continue;
					}

					const int nCurrentEntityId = static_cast<int>(pCurrentEntity->GetId());
					if (nCurrentEntityId <= INVALID_ID)
					{
						wxLogError("Invalid entity id at index [%d]!", i);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectEntity, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare entity lookup: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nCurrentEntityId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind entity id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}

					nSqlRet = sqlite3_step(pSqlStmt);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;

					if (nSqlRet != SQLITE_ROW)
					{
						wxLogError(
							"Entity (ID = %d) does not exist in database at index [%d]",
							nCurrentEntityId,
							i
						);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFileEntity, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare file_entities insert: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind file_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentEntityId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind entity_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}

					nSqlRet = sqlite3_step(pSqlStmt);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;

					if (nSqlRet != SQLITE_DONE)
					{
						wxLogError("Failed to add file's entity to database, error code = %d", nSqlRet);
						bRet = false;
					}
					else
					{
						wxLogInfo("Successfully added file's entity to database");
					}
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}

	return bRet;
}

/**
 * Saves all attributes for the file to the SQL tags database.
 */
bool SaveFileAttributesToDatabase(File* pFile)
{
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = TAGGING_DATABASE_FILEPATH;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else
	{
		const string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare sql statement: %d", nSqlRet);
		}
		else if (
			(nSqlRet = sqlite3_bind_text(
				pSqlStmt,
				1,
				sFilePath.c_str(),
				(int)sFilePath.length(),
				SQLITE_STATIC
			)) != SQLITE_OK
		)
		{
			wxLogError("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_ROW)
		{
			wxLogError(
				"The file does not exist in the database, you probably didn't mean to call this function. return code: [%d]",
				nSqlRet
			);
		}
		else
		{
			const int nFileId = sqlite3_column_int(pSqlStmt, 0);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if (nFileId <= INVALID_ID)
			{
				wxLogError("Invalid file id read from database [%d]", nFileId);
			}
			else
			{
				const vector<PAttr>& attrs = pFile->getAttributes();
				bRet                       = true;

				static const char szInsertFileAttr[] =
					"INSERT INTO file_attributes (file_id, attribute_id) VALUES (?, ?);";

				for (int i = 0; i < (int)attrs.size(); i++)
				{
					Attr* pCurrentAttr = attrs.at(i);
					if (NULL == pCurrentAttr)
					{
						wxLogError("Attribute is NULL at index [%d]!", i);
						bRet = false;
						continue;
					}

					/* Path is on `File` / `files.filepath` only, not as an attribute. */
					{
						PTag pNameTag = pCurrentAttr->getName();
						if (NULL != pNameTag && pNameTag->getName() == "filepath")
						{
							continue;
						}
					}

					/* SaveAttrToDatabase is idempotent (SELECT then INSERT for `attributes` only
					   when missing), but skip it if this attribute and all of its tags already
					   have valid ids from a prior load or save. */
					{
						bool bNeedAttrSave = false;
						if (static_cast<int>(pCurrentAttr->GetId()) <= INVALID_ID)
						{
							bNeedAttrSave = true;
						}
						else
						{
							PTag pN = pCurrentAttr->getName();
							if (NULL == pN || static_cast<int>(pN->GetId()) <= INVALID_ID)
							{
								bNeedAttrSave = true;
							}
						}
						if (!bNeedAttrSave)
						{
							const std::vector<PTag>& rV = pCurrentAttr->getVals();
							for (size_t vi = 0; vi < rV.size(); vi++)
							{
								PTag pV = rV[vi];
								if (NULL != pV && static_cast<int>(pV->GetId()) <= INVALID_ID)
								{
									bNeedAttrSave = true;
									break;
								}
							}
						}
						if (bNeedAttrSave && !SaveAttrToDatabase(pCurrentAttr))
						{
							wxLogError(
								"Could not persist attribute (and its tags) at index [%d] before file link.",
								i
							);
							bRet = false;
							continue;
						}
					}

					const int nCurrentAttrId = static_cast<int>(pCurrentAttr->GetId());
					if (nCurrentAttrId <= INVALID_ID)
					{
						wxLogError("Invalid attribute id at index [%d] after save.", i);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFileAttr, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare file_attributes insert: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind file_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentAttrId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind attribute_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}

					nSqlRet = sqlite3_step(pSqlStmt);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;

					if (nSqlRet != SQLITE_DONE)
					{
						wxLogError("Failed to add file's attribute to database, error code = %d", nSqlRet);
						bRet = false;
					}
					else
					{
						wxLogInfo("Successfully added file's attribute to database");
					}
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}

	return bRet;
}

/**
 * Deletes `files` row (by filepath lookup) plus all `file_tags`, `file_attributes`, and `file_entities`
 * rows for that file. Does not delete tags, attributes, or entities globally.
 */
bool DeleteFileFromDatabase(File* pFile)
{
	int           nSqlRet            = SQLITE_ERROR;
	sqlite3*      pTagsDatabase      = NULL;
	sqlite3_stmt* pSqlStmt           = NULL;
	const char*   szDatabaseFilePath = TAGGING_DATABASE_FILEPATH;
	bool          bRet               = false;

	if (NULL == pFile)
	{
		wxLogError("DeleteFileFromDatabase: file pointer is NULL");
		return false;
	}

	const std::string sFilePath = pFile->GetFilePath();

	if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
	{
		wxLogError(
			"Failed to open database (%s): %d",
			szDatabaseFilePath,
			nSqlRet
		);
		return false;
	}

	nSqlRet = sqlite3_exec(pTagsDatabase, "BEGIN IMMEDIATE;", NULL, NULL, NULL);
	if (nSqlRet != SQLITE_OK)
	{
		wxLogError("BEGIN TRANSACTION failed: %d", nSqlRet);
		sqlite3_close(pTagsDatabase);
		return false;
	}

	static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";
	if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
	{
		wxLogError("Failed to prepare filepath lookup for delete: %d", nSqlRet);
		sqlite3_exec(pTagsDatabase, "ROLLBACK;", NULL, NULL, NULL);
		sqlite3_close(pTagsDatabase);
		return false;
	}
	if (
		(nSqlRet = sqlite3_bind_text(
			pSqlStmt,
			1,
			sFilePath.c_str(),
			(int)sFilePath.length(),
			SQLITE_STATIC
		)) != SQLITE_OK
	)
	{
		wxLogError("Failed to bind filepath for delete: %d", nSqlRet);
		sqlite3_finalize(pSqlStmt);
		sqlite3_exec(pTagsDatabase, "ROLLBACK;", NULL, NULL, NULL);
		sqlite3_close(pTagsDatabase);
		return false;
	}

	nSqlRet = sqlite3_step(pSqlStmt);
	if (nSqlRet != SQLITE_ROW)
	{
		sqlite3_finalize(pSqlStmt);
		pSqlStmt = NULL;
		sqlite3_exec(pTagsDatabase, "COMMIT;", NULL, NULL, NULL);
		sqlite3_close(pTagsDatabase);
		return true;
	}

	const int nFileId = sqlite3_column_int(pSqlStmt, 0);
	sqlite3_finalize(pSqlStmt);
	pSqlStmt = NULL;

	if (nFileId <= INVALID_ID)
	{
		sqlite3_exec(pTagsDatabase, "ROLLBACK;", NULL, NULL, NULL);
		sqlite3_close(pTagsDatabase);
		return false;
	}

	static const char* const kDeleteStmts[] = {
		"DELETE FROM file_tags WHERE file_id = ?;",
		"DELETE FROM file_attributes WHERE file_id = ?;",
		"DELETE FROM file_entities WHERE file_id = ?;",
		"DELETE FROM files WHERE id = ?;"
	};

	bRet = true;
	for (size_t i = 0; i < sizeof(kDeleteStmts) / sizeof(kDeleteStmts[0]); i++)
	{
		if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, kDeleteStmts[i], -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("DeleteFileFromDatabase: prepare failed (%zu): %d", i, nSqlRet);
			bRet = false;
			break;
		}
		if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
		{
			wxLogError("DeleteFileFromDatabase: bind failed (%zu): %d", i, nSqlRet);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
			bRet = false;
			break;
		}
		nSqlRet = sqlite3_step(pSqlStmt);
		sqlite3_finalize(pSqlStmt);
		pSqlStmt = NULL;
		if (nSqlRet != SQLITE_DONE)
		{
			wxLogError("DeleteFileFromDatabase: step failed (%zu): %d", i, nSqlRet);
			bRet = false;
			break;
		}
	}

	if (bRet)
	{
		sqlite3_exec(pTagsDatabase, "COMMIT;", NULL, NULL, NULL);
	}
	else
	{
		sqlite3_exec(pTagsDatabase, "ROLLBACK;", NULL, NULL, NULL);
	}

	if (NULL != pSqlStmt)
	{
		sqlite3_finalize(pSqlStmt);
	}

	sqlite3_close(pTagsDatabase);

	return bRet;
}

/**
 * Removes one (file_id, tag_id) row from `file_tags` only. Does not delete the tag from `tags`.
 */
bool RemoveFileTagFromDatabase(File* pFile, PTag pTag)
{
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = TAGGING_DATABASE_FILEPATH;
	bool          bRet                 = false;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else if (NULL == pTag)
	{
		wxLogError("Incoming tag is NULL!");
	}
	else
	{
		const int nFileId = static_cast<int>(pFile->GetId());
		const int nTagId  = static_cast<int>(pTag->GetId());
		if (nFileId <= INVALID_ID || nTagId <= INVALID_ID)
		{
			/* No persisted ids — no junction row to delete. */
			return true;
		}

		static const char szDeleteFileTag[] =
			"DELETE FROM file_tags WHERE file_id = ? AND tag_id = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szDeleteFileTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare file_tags delete: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
		{
			wxLogError("Failed to bind file_id: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nTagId)) != SQLITE_OK)
		{
			wxLogError("Failed to bind tag_id: %d", nSqlRet);
		}
		else
		{
			nSqlRet = sqlite3_step(pSqlStmt);
			if (nSqlRet != SQLITE_DONE)
			{
				wxLogError("file_tags delete failed, error code = %d", nSqlRet);
			}
			else
			{
				wxLogInfo("Removed file_tags link (file_id=%d, tag_id=%d)", nFileId, nTagId);
				bRet = true;
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}

		if (NULL != pTagsDatabase)
		{
			sqlite3_close(pTagsDatabase);
			pTagsDatabase = NULL;
		}
	}

	return bRet;
}

/**
 * Inserts into file_tags for each in-memory file tag. Requires a files row
 * (matched by `File::GetFilePath()` / `files.filepath`) and that each tag id exists in tags.
 */
bool SaveFileTagsToDatabase(File* pFile)
{
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = TAGGING_DATABASE_FILEPATH;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else
	{
		const string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare file lookup: %d", nSqlRet);
		}
		else if (
			(nSqlRet = sqlite3_bind_text(
				pSqlStmt,
				1,
				sFilePath.c_str(),
				(int)sFilePath.length(),
				SQLITE_STATIC
			)) != SQLITE_OK
		)
		{
			wxLogError("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_ROW)
		{
			wxLogError(
				"File does not exist in database; save the file row first. Error code = %d",
				nSqlRet
			);
		}
		else
		{
			const int nFileId = sqlite3_column_int(pSqlStmt, 0);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if (nFileId <= INVALID_ID)
			{
				wxLogError("Invalid file id read from database [%d]", nFileId);
			}
			else
			{
				wxLogInfo("Attempting to add all tags for file [%s] to database", sFilePath);

				const std::vector<PTag>& tags = pFile->getTags();
				bRet                          = true;

				static const char szSelectTag[]    = "SELECT id FROM tags WHERE id = ?;";
				static const char szInsertFileTag[] =
					"INSERT INTO file_tags (file_id, tag_id) VALUES (?, ?);";

				for (int i = 0; i < (int)tags.size(); i++)
				{
					Tag* pCurrentTag = tags.at(i);
					if (NULL == pCurrentTag)
					{
						wxLogError("%s: Tag is NULL at index [%d]!", __FUNCTION__, i);
						bRet = false;
						continue;
					}

					const int nCurrentTagId = static_cast<int>(pCurrentTag->GetId());
					if (nCurrentTagId <= INVALID_ID)
					{
						wxLogError(
							"%s: tag id invalid at index [%d] (persist tags first).",
							__FUNCTION__,
							i
						);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare tag lookup: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nCurrentTagId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind tag id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}

					nSqlRet = sqlite3_step(pSqlStmt);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;

					if (nSqlRet != SQLITE_ROW)
					{
						wxLogError(
							"Tag (ID = %d) does not exist in database at index [%d]",
							nCurrentTagId,
							i
						);
						bRet = false;
						continue;
					}

					if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFileTag, -1, &pSqlStmt, NULL)) != SQLITE_OK)
					{
						wxLogError("Failed to prepare file_tags insert: %d", nSqlRet);
						bRet = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 1, nFileId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind file_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}
					if ((nSqlRet = sqlite3_bind_int(pSqlStmt, 2, nCurrentTagId)) != SQLITE_OK)
					{
						wxLogError("Failed to bind tag_id: %d", nSqlRet);
						sqlite3_finalize(pSqlStmt);
						pSqlStmt = NULL;
						bRet     = false;
						continue;
					}

					nSqlRet = sqlite3_step(pSqlStmt);
					sqlite3_finalize(pSqlStmt);
					pSqlStmt = NULL;

					if (nSqlRet != SQLITE_DONE)
					{
						wxLogError("Failed to add file's tag to database, error code = %d", nSqlRet);
						bRet = false;
					}
					else
					{
						wxLogInfo("Successfully added file's tag to database");
					}
				}
			}
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}

	return bRet;
}

bool SaveFileToDatabase(File* pFile)
{
	bool          bRet                 = false;
	int           nSqlRet              = SQLITE_ERROR;
	sqlite3*      pTagsDatabase        = NULL;
	sqlite3_stmt* pSqlStmt             = NULL;
	const char*   szDatabaseFilePath   = TAGGING_DATABASE_FILEPATH;

	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL!");
	}
	else
	{
		const std::string sFilePath = pFile->GetFilePath();
		static const char szSelectFile[] = "SELECT id FROM files WHERE filepath = ?;";

		wxLogDebug("Attempting to add file [%s] to database", sFilePath);

		if ((nSqlRet = sqlite3_open(szDatabaseFilePath, &pTagsDatabase)) != SQLITE_OK)
		{
			wxLogError(
				"Failed to open main database file (%s), error code = %d",
				szDatabaseFilePath,
				nSqlRet
			);
		}
		else if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szSelectFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
		{
			wxLogError("Failed to prepare file lookup: %d", nSqlRet);
		}
		else if (
			(nSqlRet = sqlite3_bind_text(
				pSqlStmt,
				1,
				sFilePath.c_str(),
				(int)sFilePath.length(),
				SQLITE_STATIC
			)) != SQLITE_OK
		)
		{
			wxLogError("Failed to bind filepath: %d", nSqlRet);
		}
		else if ((nSqlRet = sqlite3_step(pSqlStmt)) == SQLITE_ROW)
		{
			const int nFileId = sqlite3_column_int(pSqlStmt, 0);
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			if (nFileId > INVALID_ID)
			{
				pFile->SetId(static_cast<ENTITY_ID_T>(nFileId));
			}
			//wxLogInfo("File already exists in database");
			bRet = true;
		}
		else if (nSqlRet == SQLITE_DONE)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;

			static const char szInsertFile[] = "INSERT INTO files (filepath) VALUES (?);";

			if ((nSqlRet = sqlite3_prepare_v2(pTagsDatabase, szInsertFile, -1, &pSqlStmt, NULL)) != SQLITE_OK)
			{
				wxLogError("Failed to prepare file insert: %d", nSqlRet);
			}
			else if (
				(nSqlRet = sqlite3_bind_text(
					pSqlStmt,
					1,
					sFilePath.c_str(),
					(int)sFilePath.length(),
					SQLITE_STATIC
				)) != SQLITE_OK
			)
			{
				wxLogError("Failed to bind filepath for insert: %d", nSqlRet);
			}
			else if ((nSqlRet = sqlite3_step(pSqlStmt)) != SQLITE_DONE)
			{
				wxLogError("Failed to add file to database, error code = %d", nSqlRet);
			}
			else
			{
				wxLogInfo("Successfully added file to database");
				pFile->SetId(static_cast<ENTITY_ID_T>(sqlite3_last_insert_rowid(pTagsDatabase)));

				const bool bTags  = SaveFileTagsToDatabase(pFile);
				const bool bAttrs = SaveFileAttributesToDatabase(pFile);
				const bool bEnts  = SaveFileEntitiesToDatabase(pFile);
				bRet = bTags && bAttrs && bEnts;
				if (!bRet)
				{
					wxLogError(
						"File row was inserted but one or more of tags / attributes / entities link saves failed."
					);
				}
			}

			if (NULL != pSqlStmt)
			{
				sqlite3_finalize(pSqlStmt);
				pSqlStmt = NULL;
			}
		}
		else
		{
			wxLogError("File lookup failed: %d", nSqlRet);
		}

		if (NULL != pSqlStmt)
		{
			sqlite3_finalize(pSqlStmt);
			pSqlStmt = NULL;
		}
	}

	if (NULL != pTagsDatabase)
	{
		sqlite3_close(pTagsDatabase);
	}

	return bRet;
}