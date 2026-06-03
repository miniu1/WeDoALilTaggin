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
#include "SearchWidgets.h"
#include "TagManager.h"

/* ========================================================================= */
/* ================================ Defines ================================ */
/* ========================================================================= */
#define LOGERR()

#define NEW_SCOPE


#define GUI_APP_TITLE        "Taggin"
#define GUI_NO_PARENT_WINDOW NULL

#define BUFFER_SIZE 128

/* Matches prior default window dimensions; frame cannot shrink below this. */
#define TAGGIN_FRAME_MIN_SIZE_DIM_PX   512
/* Wrapped thumbnail tiles: narrower panel → fewer tiles per row, wider → more. */
#define FILES_PANEL_THUMB_MIN_LENGTH_PX 112
/* Outer cell = image box + symmetric margin (matches former wxSizer wxALL spacing). */
#define FILES_PANEL_THUMB_CELL_MARGIN_PX 5
#define FILES_PANEL_THUMB_CELL_STRIDE_PX \
	(FILES_PANEL_THUMB_MIN_LENGTH_PX + 2 * FILES_PANEL_THUMB_CELL_MARGIN_PX)

#define DEEPDANBOORU_DATABASE_TABLE_NAME "posts"
#define DEEPDANBOORU_DATABASE_SELECT_SQL_QUERY(filename_no_ext) "SELECT * FROM " DEEPDANBOORU_DATABASE_TABLE_NAME " WHERE md5='" + filename_no_ext + "';"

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
	GUI_ID_FILES_PANEL_PAGE_NEXT,
	GUI_ID_FILES_PANEL_FILTER,
	GUI_ID_FILE_TAGS_QUICK_INPUT
};

enum GUI_FILE_COMMANDS
{
	GUI_ID_ADD_FILE = 1,
	GUI_ID_ADD_TAG,
	GUI_ID_ADD_ATTRIBUTE,
	GUI_ID_ADD_ENTITY
};

/* ========================================================================= */
/* ============================== Prototypes =============================== */
/* ========================================================================= */
void RecordNewTag(PTag pTag);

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
/* Defined far below; FilesPanel only needs the pointer type for its inline
   filter search bar member, so a forward declaration is enough. */
class SearchBarPanel;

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
/* ============================ FilterIconButton =========================== */
/* ========================================================================= */
/* Small custom button that paints a filter-funnel glyph and fires a
   wxEVT_BUTTON when clicked, just like a wxButton. We draw it ourselves so
   the icon is consistent across platforms and themes (wxArtProvider has no
   stock filter art) and so we get fine-grained control over hover / pressed
   visual states. */
class FilterIconButton : public wxControl
{
public:
	FilterIconButton(wxWindow* pParent, wxWindowID nId)
		: wxControl(pParent, nId, wxDefaultPosition, wxSize(24, 24), wxBORDER_NONE),
		  m_bHovered(false), m_bPressed(false)
	{
		SetBackgroundStyle(wxBG_STYLE_PAINT);
		SetMinSize(wxSize(24, 24));
		SetCursor(wxCursor(wxCURSOR_HAND));
		SetToolTip(wxT("Filter"));

		Bind(wxEVT_PAINT,        &FilterIconButton::OnPaint,    this);
		Bind(wxEVT_LEFT_DOWN,    &FilterIconButton::OnLeftDown, this);
		Bind(wxEVT_LEFT_UP,      &FilterIconButton::OnLeftUp,   this);
		Bind(wxEVT_ENTER_WINDOW, &FilterIconButton::OnEnter,    this);
		Bind(wxEVT_LEAVE_WINDOW, &FilterIconButton::OnLeave,    this);
	}

private:
	void OnPaint(wxPaintEvent& /*rEvent*/)
	{
		// TODO: load an icon file instead for filter symbol
		wxAutoBufferedPaintDC dc(this);
		dc.SetBackground(wxBrush(GetParent()->GetBackgroundColour()));
		dc.Clear();

		const wxSize sz = GetClientSize();

		/* Hover / pressed background pill so the user gets feedback when
		   interacting with the icon. */
		if (m_bHovered || m_bPressed)
		{
			const wxColour cHi = m_bPressed
				? wxColour(180, 180, 200)
				: wxColour(220, 220, 235);
			dc.SetBrush(wxBrush(cHi));
			dc.SetPen(*wxTRANSPARENT_PEN);
			dc.DrawRoundedRectangle(0, 0, sz.GetWidth(), sz.GetHeight(), 3);
		}

		/* Funnel: trapezoid on top narrowing to a stem at the bottom. All
		   coords are derived from the client size so the icon scales if the
		   button is given a different size. */
		const int nPad      = 4;
		const int nStemHalf = std::max(2, (sz.GetWidth() - 2 * nPad) / 8);
		const int nTop      = nPad;
		const int nBot      = sz.GetHeight() - nPad;
		const int nMid      = sz.GetHeight() / 2;
		const int nLeft     = nPad;
		const int nRight    = sz.GetWidth() - nPad;
		const int nStemL    = sz.GetWidth() / 2 - nStemHalf;
		const int nStemR    = sz.GetWidth() / 2 + nStemHalf;

		wxPoint pts[6];
		pts[0] = wxPoint(nLeft,  nTop);
		pts[1] = wxPoint(nRight, nTop);
		pts[2] = wxPoint(nStemR, nMid);
		pts[3] = wxPoint(nStemR, nBot);
		pts[4] = wxPoint(nStemL, nBot);
		pts[5] = wxPoint(nStemL, nMid);

		dc.SetPen(wxPen(wxColour(60, 60, 60), 1));
		dc.SetBrush(wxBrush(wxColour(90, 110, 160)));
		dc.DrawPolygon(6, pts);
	}

	void OnLeftDown(wxMouseEvent& /*rEvent*/)
	{
		m_bPressed = true;
		CaptureMouse();
		Refresh();
	}

	void OnLeftUp(wxMouseEvent& rEvent)
	{
		const bool bWasPressed = m_bPressed;
		m_bPressed = false;
		if (HasCapture())
		{
			ReleaseMouse();
		}
		Refresh();
		/* Only treat this as a click when the press completed inside the
		   button (matches native button semantics). */
		const wxRect rcClient(GetClientSize());
		if (bWasPressed && rcClient.Contains(rEvent.GetPosition()))
		{
			wxCommandEvent click(wxEVT_BUTTON, GetId());
			click.SetEventObject(this);
			GetEventHandler()->ProcessEvent(click);
		}
	}

	void OnEnter(wxMouseEvent& /*rEvent*/) { m_bHovered = true;  Refresh(); }
	void OnLeave(wxMouseEvent& /*rEvent*/) { m_bHovered = false; Refresh(); }

	bool m_bHovered;
	bool m_bPressed;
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
	void OnFilterIconClicked(wxCommandEvent& rEvent);
	/** Click on FilesPanel/thumb-area background (i.e. anywhere in the
	    files area that is NOT an ImageViewer) clears the selection and
	    notifies observers so the file info panel reflects "no selection". */
	void OnDeselectClick(wxMouseEvent& rEvent);
	/** Arrow-key navigation across the visible (filtered) image grid.
	    Auto-paginates when the target lands on another page.
	    @return true when the key was an arrow key (caller should swallow the
	            event so default focus traversal does not run). */
	bool HandleThumbnailNavKey(wxKeyEvent& rEvent);

	/** @return true if the file was added as a new thumbnail. */
	bool AddFile(PFile pFile);
	bool DoesFileExist(const File* pFile);

	/** Rebuilds the thumbnail grid from TagManager::files(). Used after
	    Undo / Redo and any other catalog mutation that bypasses AddFile.
	    Selection is dropped (the previously-selected File may have been
	    deleted), and observers are notified so the file info panel
	    reflects "no selection". */
	void RefreshThumbnailsFromCatalog();

	/** At most one image viewer in this panel is selected; used for the highlight border. */
	void SetSelectedImageViewer(ImageViewer* pViewer);

	ImageViewer* GetSelectedImageViewer() const { return m_pSelectedImageViewer; }

	/** Select the thumbnail backing pFile, if it is currently on the
	    visible (filtered + paginated) page. No-op when pFile is NULL or
	    not in m_Images. Returns true when a selection was made. */
	bool SelectFile(PFile pFile);

	/** Replace the current search filter. Pass an empty filter (default-constructed)
	    to clear any active criteria. Triggers a re-layout so the grid reflects
	    the new visible subset. */
	void SetSearchFilter(const SearchFilter& rFilter);
	const SearchFilter& GetSearchFilter() const       { return m_SearchFilter; }

	void AddSelectionObserver(IFilesPanelObserver* pObserver);
	void RemoveSelectionObserver(IFilesPanelObserver* pObserver);

	/** Confirmation + DB unlink + TagManager/UI update. Uses dialogParent for the modal dialog. */
	bool RequestDeleteSelectedFile(wxWindow* dialogParent);

private:
	/** Builds an ImageViewer for pFile, registers it with m_Images, and
	    binds key navigation. Does NOT select, page-flip, layout, save to
	    DB, or touch history - callers handle whichever of those they need. */
	ImageViewer* CreateThumbnailFor(PFile pFile);
	void RemoveImageViewer(ImageViewer* pView);
	void LayoutThumbnailGrid();
	void NotifySelectionObservers();
	void ApplyThumbnailPageChange();
	void UpdateFilesPanelPageNavControls();
	/* Lazy-builds m_pInlineSearchBar inside the toolbar. Defined out-of-line
	   below SearchBarPanel so the constructor here can stay header-clean. */
	void BuildInlineSearchBar();
	/** wxEVT_KEY_DOWN entry point; delegates to HandleThumbnailNavKey. */
	void OnNavKey(wxKeyEvent& rEvent);
	/** Thumbnail count that fits in the thumb area at its current size (at least 1). */
	unsigned GetThumbnailGridPageCapacity() const;
	/** @return true if pViewer is one of our thumbnails and falls on the current grid page. */
	bool IsImageViewerSelectable(ImageViewer* pViewer) const;
	/** Subset of m_Images that match m_SearchFilter (in their original order). */
	std::vector<ImageViewer*> GetVisibleImageViewers() const;

	wxStaticText*     m_pText;
	wxPanel*          m_pToolbar;
	FilterIconButton* m_pFilterIcon;
	SearchBarPanel*   m_pInlineSearchBar;
	bool              m_bInlineSearchVisible;
	wxButton*         m_pPrevPageBtn;
	wxStaticText*     m_pPageCounter;
	wxButton*         m_pNextPageBtn;
	wxPanel*          m_pThumbArea;
	std::vector<ImageViewer*> m_Images;
	std::vector<IFilesPanelObserver*> m_selectionObservers;
	wxBoxSizer*   m_pRootSizer;
	ImageViewer*  m_pSelectedImageViewer;
	SearchFilter  m_SearchFilter;

	unsigned int m_nCurrentPage;

	DECLARE_EVENT_TABLE();
};


FilesPanel::FilesPanel(wxWindow* parent) : wxPanel(parent),
	m_pText(NULL), m_pToolbar(NULL), m_pFilterIcon(NULL),
	m_pInlineSearchBar(NULL), m_bInlineSearchVisible(false),
	m_pPrevPageBtn(NULL), m_pPageCounter(NULL), m_pNextPageBtn(NULL),
	m_pThumbArea(NULL),
	m_pSelectedImageViewer(NULL), m_nCurrentPage(0)
{
	m_pText = new wxStaticText(this, wxID_ANY, "Files");
	wxFont font = m_pText->GetFont();
	font.SetPointSize(16);
	m_pText->SetFont(font);

	/* Thin toolbar row that sits between the "Files" title and the
	   thumbnail grid. Currently it only hosts the filter icon, but it is
	   structured as a separate panel so future actions (sort, view mode,
	   etc.) can be dropped in without disturbing the rest of the layout. */
	m_pToolbar = new wxPanel(this, wxID_ANY);
	m_pFilterIcon = new FilterIconButton(m_pToolbar, GUI_ID_FILES_PANEL_FILTER);
	wxBoxSizer* const pToolbarSizer = new wxBoxSizer(wxHORIZONTAL);
	pToolbarSizer->Add(m_pFilterIcon, 0, wxALIGN_CENTER_VERTICAL | wxALL, 2);
	m_pToolbar->SetSizer(pToolbarSizer);

	m_pPrevPageBtn = new wxButton(this, GUI_ID_FILES_PANEL_PAGE_PREV, "Prev");
	m_pPageCounter = new wxStaticText(this, wxID_ANY, wxT("-"));
	m_pNextPageBtn = new wxButton(this, GUI_ID_FILES_PANEL_PAGE_NEXT, "Next");
	m_pThumbArea = new wxPanel(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
		wxTAB_TRAVERSAL);
	/* Make the thumb area focusable so it can receive arrow-key events
	   after the user deselects with a click on its empty space. */
	m_pThumbArea->SetCanFocus(true);

	/* Click on either the FilesPanel itself (its own gutter regions) or on
	   the thumb area's empty space (between/around thumbnails) is treated
	   as a deselect. Clicks that land on an ImageViewer never reach these
	   handlers because the child window receives the event first. */
	this->Bind(wxEVT_LEFT_DOWN,        &FilesPanel::OnDeselectClick, this);
	m_pThumbArea->Bind(wxEVT_LEFT_DOWN, &FilesPanel::OnDeselectClick, this);
	/* Arrow-key handler is bound in three places so it fires regardless of
	   what currently has focus inside the files area: the thumb area
	   (after a deselect click) gets one binding here, and each ImageViewer
	   gets its own binding in AddFile(). */
	m_pThumbArea->Bind(wxEVT_KEY_DOWN,  &FilesPanel::OnNavKey,        this);

	m_pRootSizer = new wxBoxSizer(wxVERTICAL);
	m_pRootSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pRootSizer->Add(m_pToolbar, 0, wxEXPAND | wxLEFT | wxRIGHT, 5);
	m_pRootSizer->Add(m_pThumbArea, 1, wxEXPAND | wxLEFT | wxRIGHT | wxTOP, 5);
	wxBoxSizer* const pPageNavSizer = new wxBoxSizer(wxHORIZONTAL);
	pPageNavSizer->Add(m_pPrevPageBtn, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, 5);
	pPageNavSizer->Add(m_pPageCounter, 0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, 5);
	pPageNavSizer->Add(m_pNextPageBtn, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT | wxTOP | wxBOTTOM, 5);
	m_pRootSizer->Add(pPageNavSizer, 0, wxALIGN_LEFT | wxLEFT | wxRIGHT | wxBOTTOM, 5);
	SetSizer(m_pRootSizer);

	/* Startup: build thumbnails for every catalog file WITHOUT going through
	   AddFile. AddFile is the user-driven add path - it re-saves to the DB,
	   logs to NEW_FILES_FILEPATH, registers the file with the DeepDanbooru
	   manager, and records a HistoryManager entry. None of those side
	   effects belong here, where we are simply mirroring rows that the DB
	   already contains. (Going through AddFile was why Undo was clickable
	   on launch - every loaded file ended up on the history stack.) */
	const std::vector<PFile>& catalog = TagManager::instance().files();
	for (size_t i = 0; i < catalog.size(); ++i)
	{
		if (NULL != catalog[i])
		{
			CreateThumbnailFor(catalog[i]);
		}
	}
	LayoutThumbnailGrid();

	/* SearchBarPanel's full definition is below this point in the
	   translation unit; the call is fine because the function body is also
	   defined later (after SearchBarPanel is complete). */
	BuildInlineSearchBar();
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

std::vector<ImageViewer*> FilesPanel::GetVisibleImageViewers() const
{
	std::vector<ImageViewer*> out;
	out.reserve(m_Images.size());
	if (m_SearchFilter.IsEmpty())
	{
		out = m_Images;
		return out;
	}
	for (size_t i = 0; i < m_Images.size(); ++i)
	{
		ImageViewer* const pV = m_Images[i];
		if (NULL == pV)
		{
			continue;
		}
		if (SearchEngine::MatchesFile(pV->GetFile(), m_SearchFilter))
		{
			out.push_back(pV);
		}
	}
	return out;
}

void FilesPanel::SetSearchFilter(const SearchFilter& rFilter)
{
	m_SearchFilter = rFilter;
	m_nCurrentPage = 0u;
	LayoutThumbnailGrid();
	Refresh();
	Update();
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
	/* Hide everything first; the loop below shows only those on the current
	   page of the filtered subset. */
	for (size_t i = 0; i < m_Images.size(); ++i)
	{
		if (NULL != m_Images[i])
		{
			m_Images[i]->Show(false);
		}
	}

	if (NULL == m_pThumbArea)
	{
		UpdateFilesPanelPageNavControls();
		return;
	}

	const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
	const unsigned nNumImages = (unsigned)rVisible.size();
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
	const unsigned nTotalPages = (nNumImages + nNumImagesPerPage - 1) / nNumImagesPerPage;

	if (m_nCurrentPage >= nTotalPages)
	{
		m_nCurrentPage = 0;
	}
	const unsigned pageStart = m_nCurrentPage * nNumImagesPerPage;
	const unsigned nOnThisPage = (pageStart >= nNumImages) ? 0u : std::min(nNumImagesPerPage, nNumImages - pageStart);
	for (unsigned i = 0; i < nOnThisPage; ++i)
	{
		const unsigned row = i / ucols;
		const unsigned col = i % ucols;
		const int x = static_cast<int>(col * (unsigned)nStride);
		const int y = static_cast<int>(row * (unsigned)nStride);
		ImageViewer* const p = rVisible[pageStart + i];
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
	const unsigned nNumImages = (unsigned)GetVisibleImageViewers().size();
	bool bEnablePrev = false;
	bool bEnableNext = false;
	unsigned nPages = 0u;
	if (nNumImages > 0u)
	{
		const unsigned nCap = GetThumbnailGridPageCapacity();
		if (nCap > 0u)
		{
			nPages = (nNumImages + nCap - 1u) / nCap;
			if (nPages > 1u)
			{
				bEnablePrev = (m_nCurrentPage > 0u);
				bEnableNext = (m_nCurrentPage + 1u < nPages);
			}
		}
	}
	if (m_pPageCounter != NULL)
	{
		wxString pageLabel;
		if (nNumImages == 0u || nPages == 0u)
		{
			pageLabel = wxT("-");
		}
		else
		{
			const unsigned nDisplayPage = m_nCurrentPage + 1u;
			pageLabel = wxString::Format(wxT("%u / %u"), nDisplayPage, nPages);
		}
		m_pPageCounter->SetLabel(pageLabel);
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
		/* Selection is restricted to the filtered, currently-visible page so
		   thumbnails hidden by the search filter cannot become selected. */
		const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
		const auto it = std::find(rVisible.begin(), rVisible.end(), pViewer);
		if (it != rVisible.end())
		{
			const unsigned nIdx = static_cast<unsigned>(it - rVisible.begin());
			const unsigned nNumImages = static_cast<unsigned>(rVisible.size());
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

bool FilesPanel::SelectFile(PFile pFile)
{
	if (NULL == pFile)
	{
		return false;
	}
	const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
	for (size_t i = 0; i < rVisible.size(); ++i)
	{
		if (NULL != rVisible[i] && rVisible[i]->GetFile() == pFile)
		{
			SetSelectedImageViewer(rVisible[i]);
			return GetSelectedImageViewer() == rVisible[i];
		}
	}
	return false;
}

void FilesPanel::OnDeselectClick(wxMouseEvent& rEvent)
{
	if (m_pSelectedImageViewer != NULL)
	{
		SetSelectedImageViewer(NULL);
	}
	/* Park focus on the thumb area so a subsequent arrow-key press still
	   reaches our nav handler (otherwise focus would stay on the now-
	   deselected ImageViewer or move to whatever child happened to be
	   under the click). */
	if (m_pThumbArea != NULL)
	{
		m_pThumbArea->SetFocus();
	}
	rEvent.Skip();
}

bool FilesPanel::HandleThumbnailNavKey(wxKeyEvent& rEvent)
{
	const int nCode = rEvent.GetKeyCode();
	if (nCode != WXK_LEFT  && nCode != WXK_RIGHT
	 && nCode != WXK_UP    && nCode != WXK_DOWN)
	{
		return false;
	}

	const std::vector<ImageViewer*> rVisible = GetVisibleImageViewers();
	const int nTotal = static_cast<int>(rVisible.size());
	if (nTotal <= 0)
	{
		return true;
	}

	/* No selection yet - first arrow press picks the first visible image
	   (jumping to page 0 if needed). Useful right after a deselect click. */
	if (m_pSelectedImageViewer == NULL)
	{
		if (m_nCurrentPage != 0u)
		{
			m_nCurrentPage = 0u;
			Layout();
			LayoutThumbnailGrid();
			Refresh();
		}
		SetSelectedImageViewer(rVisible[0]);
		return true;
	}

	const auto it = std::find(rVisible.begin(), rVisible.end(), m_pSelectedImageViewer);
	if (it == rVisible.end())
	{
		/* Selected image is no longer in the visible set (e.g. filter
		   changed since selection); recover by selecting the first one. */
		SetSelectedImageViewer(rVisible[0]);
		return true;
	}
	const int nCurIdx = static_cast<int>(it - rVisible.begin());

	/* Column count must match LayoutThumbnailGrid so vertical moves land
	   on the thumbnail directly above/below the current one. */
	const int nStride = FILES_PANEL_THUMB_CELL_STRIDE_PX;
	int nAvailW = nStride;
	if (NULL != m_pThumbArea)
	{
		const int nW = m_pThumbArea->GetClientSize().GetWidth();
		if (nW >= 1)
		{
			nAvailW = nW;
		}
	}
	const int nCols = std::max(1, nAvailW / nStride);

	int nNewIdx = nCurIdx;
	switch (nCode)
	{
		case WXK_LEFT:  nNewIdx = nCurIdx - 1;     break;
		case WXK_RIGHT: nNewIdx = nCurIdx + 1;     break;
		case WXK_UP:    nNewIdx = nCurIdx - nCols; break;
		case WXK_DOWN:  nNewIdx = nCurIdx + nCols; break;
	}

	if (nNewIdx < 0 || nNewIdx >= nTotal)
	{
		/* Out of range - swallow the key so default focus navigation does
		   not move focus elsewhere. */
		return true;
	}

	/* Auto-paginate: if the target lands on a different page, switch
	   pages first so the new selection ends up visible. We deliberately
	   bypass ApplyThumbnailPageChange here because that helper resets
	   selection to the first thumbnail of the new page on its own. */
	const unsigned nCap = GetThumbnailGridPageCapacity();
	const unsigned nNewPage =
		(nCap > 0u) ? (static_cast<unsigned>(nNewIdx) / nCap) : 0u;
	if (nNewPage != m_nCurrentPage)
	{
		m_nCurrentPage = nNewPage;
		Layout();
		LayoutThumbnailGrid();
		Refresh();
	}

	SetSelectedImageViewer(rVisible[nNewIdx]);
	return true;
}

void FilesPanel::OnNavKey(wxKeyEvent& rEvent)
{
	if (!HandleThumbnailNavKey(rEvent))
	{
		rEvent.Skip();
	}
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

ImageViewer* FilesPanel::CreateThumbnailFor(PFile pFile)
{
	if (NULL == pFile || NULL == m_pThumbArea)
	{
		return NULL;
	}
	ImageViewer* const imageView = new ImageViewer(m_pThumbArea);
	const wxSize cellSize(
		FILES_PANEL_THUMB_CELL_STRIDE_PX,
		FILES_PANEL_THUMB_CELL_STRIDE_PX);
	imageView->SetMinSize(cellSize);
	imageView->SetSize(cellSize);
	imageView->SetFile(pFile);
	// TODO: would like to determine file type and pass that in if there's any value in doing so
	imageView->SetImage(pFile->GetFilePath(), wxBITMAP_TYPE_ANY);
	imageView->Show(false);
	/* Route arrow-key presses on this thumbnail through FilesPanel's
	   navigation logic. Bind here (instead of in ImageViewer's own ctor)
	   so the navigation code stays inside FilesPanel where it has full
	   access to grid layout, paging, and selection state. */
	imageView->Bind(wxEVT_KEY_DOWN, &FilesPanel::OnNavKey, this);
	m_Images.push_back(imageView);
	return imageView;
}

void FilesPanel::RefreshThumbnailsFromCatalog()
{
	/* Selection is dropped first because the previously-selected File*
	   may have been deleted by the catalog mutation that triggered this
	   refresh (e.g. an Undo of a FileAdded). Reading from a dangling
	   pointer below would be undefined behaviour. */
	m_pSelectedImageViewer = NULL;

	for (size_t i = 0; i < m_Images.size(); ++i)
	{
		if (NULL != m_Images[i])
		{
			m_Images[i]->Destroy();
		}
	}
	m_Images.clear();

	const std::vector<PFile>& catalog = TagManager::instance().files();
	for (size_t i = 0; i < catalog.size(); ++i)
	{
		if (NULL != catalog[i])
		{
			CreateThumbnailFor(catalog[i]);
		}
	}

	m_nCurrentPage = 0u;
	if (NULL != m_pThumbArea)
	{
		m_pThumbArea->Layout();
	}
	Layout();
	LayoutThumbnailGrid();
	Refresh();
	NotifySelectionObservers();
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
		ImageViewer* const imageView = CreateThumbnailFor(pFile);
		if (NULL == imageView)
		{
			return false;
		}
		m_pThumbArea->Layout();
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

		if (TagManager::instance().SaveFileToDatabase(pFile))
		{
			/* Record the addition only after the DB row exists (so the
			   snapshot captures a valid file id, which Undo uses to look
			   the file back up via TagManager::getFileById). */
			HistoryManager::instance().RecordFileAdded(pFile);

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
			CDeepDanbooruManager::instance().AddNewFile(pFile);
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
	EVT_BUTTON(GUI_ID_FILES_PANEL_FILTER,    FilesPanel::OnFilterIconClicked)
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
	void OnTagQuickInputEnter(wxCommandEvent& rEvent);

	void SetSelectedFile(PFile pFile);
	void PopulateTags(PFile pFile);

private:
	void RefreshTagInputAutocomplete();

	PFile m_pSelectedFile;
	wxButton* m_pAddTagBtn;
	wxButton* m_pRemoveTagBtn;
	wxSizer* m_pSizer;
	wxListBox* m_pTagsList;
	wxTextCtrl* m_pTagInput;
	wxStaticText* m_pText;

	DECLARE_EVENT_TABLE();
};

IMPLEMENT_DYNAMIC_CLASS(FileTagsPanel, wxPanel);

BEGIN_EVENT_TABLE(FileTagsPanel, wxPanel)
	EVT_SIZE(FileTagsPanel::OnSize)
	EVT_BUTTON(GUI_ADD_TAG_BUTTON_ID, FileTagsPanel::OnAddTagBtnClick)
	EVT_BUTTON(GUI_REMOVE_TAG_BUTTON_ID, FileTagsPanel::OnRemoveTagBtnClick)
	EVT_TEXT_ENTER(GUI_ID_FILE_TAGS_QUICK_INPUT, FileTagsPanel::OnTagQuickInputEnter)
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
	m_pTagInput = new wxTextCtrl(
		this,
		GUI_ID_FILE_TAGS_QUICK_INPUT,
		wxEmptyString,
		wxDefaultPosition,
		wxDefaultSize,
		wxTE_PROCESS_ENTER);
	RefreshTagInputAutocomplete();
	m_pAddTagBtn    = new wxButton(this, GUI_ADD_TAG_BUTTON_ID, "Add Tag");
	m_pRemoveTagBtn = new wxButton(this, GUI_REMOVE_TAG_BUTTON_ID, "Remove Tag");
	wxBoxSizer* pTagButtonsSizer = new wxBoxSizer(wxHORIZONTAL);
	pTagButtonsSizer->Add(m_pAddTagBtn, 0, wxRIGHT, 4);
	pTagButtonsSizer->Add(m_pRemoveTagBtn, 0);
	m_pSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pSizer->Add(m_pTagsList, 1, wxGROW);
	m_pSizer->Add(new wxStaticLine(this), 0, wxEXPAND | wxLEFT | wxRIGHT | wxTOP | wxBOTTOM, 3);
	m_pSizer->Add(m_pTagInput, 0, wxGROW | wxLEFT | wxRIGHT | wxBOTTOM);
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

void FileTagsPanel::RefreshTagInputAutocomplete()
{
	if (NULL == m_pTagInput)
	{
		return;
	}
	wxArrayString options;
	for (int i = 0; i < (int)TagManager::instance().tags().size(); i++)
	{
		options.Add(TagManager::instance().tags().at(i)->getName());
	}
	m_pTagInput->AutoComplete(options);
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

						bTagFound = CDeepDanbooruManager::instance().DoesTagExist(pTag);
						if (!bTagFound)
						{
							CDeepDanbooruManager::instance().AddNewTag(pTag);
						}
					}
				}
			}
			// Need to create an entry in the database for the file's tag as well
			TagManager::instance().SaveFileTagsToDatabase(m_pSelectedFile);

			PopulateTags(m_pSelectedFile);
		}

		pTagCreateDiag->Destroy();
	}

	rEvent.Skip();
}

void FileTagsPanel::OnTagQuickInputEnter(wxCommandEvent& rEvent)
{
	(void)rEvent;
	wxString sTagValue = m_pTagInput->GetValue();
	sTagValue.Trim(true);
	sTagValue.Trim(false);
	if (sTagValue.IsEmpty())
	{
		return;
	}
	if (NULL == m_pSelectedFile)
	{
		wxLogError("There is no selected file - Cannot add tag to non-existent file!");
		return;
	}
	const std::string sNew = sTagValue.ToStdString();
	const std::vector<PTag>& rFileTags = m_pSelectedFile->getTags();
	for (size_t i = 0; i < rFileTags.size(); ++i)
	{
		const PTag pExisting = rFileTags[i];
		if (NULL != pExisting && pExisting->getName() == sNew)
		{
			wxLogWarning("That tag is already on this file.");
			m_pTagInput->Clear();
			return;
		}
	}

	Tag* pTag = CreateTag(sNew);
	if (NULL == pTag)
	{
		wxLogError("%s: Failed to create tag for value %s", __FUNCTION__, sTagValue);
	}
	else
	{
		m_pSelectedFile->addTag(pTag);

		bool bTagFound = (GetTag(pTag) != NULL);
		if (!bTagFound)
		{
			RecordNewTag(pTag);
		}

		bTagFound = CDeepDanbooruManager::instance().DoesTagExist(pTag);
		if (!bTagFound)
		{
			CDeepDanbooruManager::instance().AddNewTag(pTag);
		}

		TagManager::instance().SaveFileTagsToDatabase(m_pSelectedFile);
		PopulateTags(m_pSelectedFile);
	}
}

void FileTagsPanel::OnRemoveTagBtnClick(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (NULL == m_pSelectedFile)
	{
		wxLogError("There is no selected file - cannot remove a tag.");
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
					if (!TagManager::instance().RemoveFileTagFromDatabase(m_pSelectedFile, pTag))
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
		if (NULL != m_pTagInput)
		{
			m_pTagInput->Clear();
		}
		RefreshTagInputAutocomplete();
		return;
	}

	wxArrayString tagsArray;
	const std::vector<PTag> tags = file->getTags();
	for (int i = 0; i < (int)tags.size(); i++)
	{
		tagsArray.Add(tags.at(i)->getName());
	}

	if (tagsArray.size() > 0)
	{
		m_pTagsList->InsertItems(tagsArray, 0);
	}
	if (NULL != m_pTagInput)
	{
		m_pTagInput->Clear();
	}
	RefreshTagInputAutocomplete();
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

/* ------------------------------------------------------------------------- */
/* Inline filter search bar wiring for FilesPanel. SearchBarPanel lives in
   SearchWidgets.h, but FilesPanel methods that consume it are defined here
   to keep the header-only widget free of FilesPanel coupling. */
/* ------------------------------------------------------------------------- */
void FilesPanel::BuildInlineSearchBar()
{
	if (NULL != m_pInlineSearchBar || NULL == m_pToolbar)
	{
		return;
	}

	m_pInlineSearchBar = new SearchBarPanel(m_pToolbar);
	m_pInlineSearchBar->Hide();
	m_pToolbar->GetSizer()->Add(m_pInlineSearchBar, 1, wxEXPAND | wxLEFT, 4);

	/* Only react to chip-driven commits (Enter / chip-X / ClearAll), not to
	   raw keystrokes - per spec the filter is applied on Enter, not live. */
	m_pInlineSearchBar->SetOnQueryCommitted(
		[this](const wxString& sFullQuery)
		{
			SearchFilter f = SearchEngine::ParseQuery(sFullQuery);
			SetSearchFilter(f);
		}
	);
}

void FilesPanel::OnFilterIconClicked(wxCommandEvent& /*rEvent*/)
{
	if (NULL == m_pInlineSearchBar)
	{
		return;
	}

	m_bInlineSearchVisible = !m_bInlineSearchVisible;
	m_pInlineSearchBar->Show(m_bInlineSearchVisible);
	/* Re-flow both the toolbar row and the FilesPanel root sizer because
	   showing the inline bar grows the toolbar's preferred height. */
	m_pToolbar->Layout();
	Layout();

	if (m_bInlineSearchVisible)
	{
		m_pInlineSearchBar->GetSearchCtrl()->SetFocus();
	}
}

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
	void OnSearch            (wxCommandEvent& rEvent);
	void OnSearchCancel      (wxCommandEvent& rEvent);
	void OnUndo              (wxCommandEvent& rEvent);
	void OnRedo              (wxCommandEvent& rEvent);
	/* Drives the enabled state of the Edit > Undo / Redo menu items. */
	void OnUpdateUndo        (wxUpdateUIEvent& rEvent);
	void OnUpdateRedo        (wxUpdateUIEvent& rEvent);

	/* Toggle between the standard FilesPanel/FileInfoPanel content row and
	   the SearchResultsView. Both are children of this frame and live in
	   the same outer-sizer slot, so swapping is a Show/Hide + Layout. */
	void ShowSearchResults(const wxString& sQuery);
	void HideSearchResults();

	ImageViewer*   m_pImagePanel;

	SearchBarPanel* m_pSearchBarPanel;
	FilesPanel*    m_pFilesPanel;
	wxWeakRef<FilesPanel> m_weakFilesPanel;
	FileInfoPanel* m_pTagsPanel;

	/* Held so OnSearch can flip its visibility against m_pSearchResultsView
	   without the constructor's local sizer needing to leak. */
	wxBoxSizer*        m_pContentRowSizer;
	SearchResultsView* m_pSearchResultsView;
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

	/* Proportion 1:1:1 splits only the space left after each child's minimum height.
	   FileTagsPanel has more fixed chrome (input, buttons, divider), so without this
	   its minimum is taller and the three stripes look uneven. */
	const wxSize equalPanelMinSize(-1, 0);
	m_pTagsPanel->SetMinSize(equalPanelMinSize);
	m_pAttrsPanel->SetMinSize(equalPanelMinSize);
	m_pEntitiesPanel->SetMinSize(equalPanelMinSize);

	m_pSizer->Add(m_pTagsPanel, 1, wxEXPAND);
	m_pSizer->Add(m_pAttrsPanel, 1, wxEXPAND);
	m_pSizer->Add(m_pEntitiesPanel, 1, wxEXPAND);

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
				/* Snapshot up-front: by the time removeFile() runs, pFile
				   has been deleted, so we can no longer read its links.
				   The snapshot is only committed to history if both the
				   DB delete and the in-memory unregister succeed. */
				const FileSnapshot snap = HistoryManager::CaptureFile(pFile);

				if (!TagManager::instance().DeleteFileFromDatabase(pFile))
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
						HistoryManager::instance().RecordFileDeleted(snap);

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
	wxWindow* const focus = wxWindow::FindFocus();
	FilesPanel* const fp = m_weakFilesPanel.get();
	const bool bFocusInFilesColumn =
		(NULL != fp)
		&& (NULL != focus)
		&& (fp->IsDescendant(focus) || (focus == fp));
	/* Leave arrow keys to text controls (inline filter search bar, etc.). */
	const bool bFocusInTextEntry =
		(NULL != focus)
		&& (NULL != wxDynamicCast(focus, wxTextCtrl));

	if (bFocusInFilesColumn && !bFocusInTextEntry)
	{
		if (key == WXK_DELETE || key == WXK_NUMPAD_DELETE)
		{
			if (fp->RequestDeleteSelectedFile(this))
			{
				bSkipEvent = false;
			}
		}
		else if (
			key == WXK_LEFT  || key == WXK_RIGHT
		 || key == WXK_UP    || key == WXK_DOWN)
		{
			/* wxEVT_CHAR_HOOK on the frame runs before wxEVT_KEY_DOWN on
			   child thumbnails, so route arrow keys here explicitly. */
			if (fp->HandleThumbnailNavKey(rEvent))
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
	// TODO: need to move a lot of this code to a new view panel called CatalogView
	const wxSize defaultFrame(TAGGIN_FRAME_MIN_SIZE_DIM_PX, TAGGIN_FRAME_MIN_SIZE_DIM_PX);
	SetMinSize(defaultFrame);
	SetSize(defaultFrame);

	/* Match the child panels' background so the padding around the divider
	   line does not show the default (gray) frame background as a band. */
	SetBackgroundColour(wxSystemSettings::GetColour(wxSYS_COLOUR_WINDOW));

	m_pContentRowSizer   = NULL;
	m_pSearchResultsView = NULL;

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
	   not filter the FilesPanel, so it does not need chips either. */
	m_pSearchBarPanel = new SearchBarPanel(this, /*bEnableChips=*/false);
	m_pSearchBarPanel->GetSearchCtrl()->Bind(wxEVT_SEARCH,        &TagginFrame::OnSearch, this);
	m_pSearchBarPanel->GetSearchCtrl()->Bind(wxEVT_TEXT_ENTER,    &TagginFrame::OnSearch, this);
	//m_pSearchBarPanel->GetSearchCtrl()->Bind(wxEVT_TEXT,          &TagginFrame::OnSearch, this);
	m_pSearchBarPanel->GetSearchCtrl()->Bind(wxEVT_SEARCH_CANCEL, &TagginFrame::OnSearchCancel, this);
	m_pFilesPanel     = new FilesPanel(this);
	m_weakFilesPanel  = m_pFilesPanel;
	m_pTagsPanel      = new FileInfoPanel(this);

	/* Lower row: files panel, rainbow divider, file info panel. */
	m_pContentRowSizer = new wxBoxSizer(wxHORIZONTAL);
	m_pContentRowSizer->Add(m_pFilesPanel, 3, wxGROW);
	m_pContentRowSizer->Add(new RainbowDivider(this), 0, wxEXPAND | wxLEFT | wxRIGHT, 8);
	m_pContentRowSizer->Add(m_pTagsPanel, 1, wxGROW);

	/* Sibling view that occupies the same outer-sizer slot as the content
	   row above; only one of the two is visible at any given time. Starts
	   hidden so the standard catalog UI is shown on launch. */
	m_pSearchResultsView = new SearchResultsView(this);
	m_pSearchResultsView->Hide();

	/* Same as the global search bar's cancel ([x]): clear the top bar and
	   return to the catalog. */
	m_pSearchResultsView->SetOnExitRequested(
		[this]() {
			if (NULL != m_pSearchBarPanel)
			{
				m_pSearchBarPanel->ClearAll();
			}
			HideSearchResults();
		}
	);

	/* Default click behavior: surface the picked row in the status bar
	   (cheap visible feedback), and for File rows also drop the user
	   back to the main catalog with that file selected so the click acts
	   as a "jump to" affordance. */
	m_pSearchResultsView->SetOnResultActivated(
		[this](const SearchResultsView::Result& r) {
			SetStatusText(
				wxString::Format(wxT("%s: %s"),
					(r.kind == SearchResultsView::ResultKind::Tag)       ? wxT("Tag") :
					(r.kind == SearchResultsView::ResultKind::Attribute) ? wxT("Attribute") :
					(r.kind == SearchResultsView::ResultKind::Entity)    ? wxT("Entity") :
					                                                       wxT("File"),
					wxString::FromUTF8(r.sLabel.c_str())
				)
			);

			if (r.kind != SearchResultsView::ResultKind::File || NULL == r.pFile)
			{
				return;
			}
			FilesPanel* const fp = m_weakFilesPanel.get();
			if (NULL == fp)
			{
				return;
			}
			HideSearchResults();
			/* SelectFile is a no-op when the file is not on the current
			   visible page; the user can paginate to it manually. */
			fp->SelectFile(r.pFile);
		}
	);

	/* Outer column: global search bar, then either the standard content
	   row OR the search results view (mutually exclusive). The results
	   view owns its own close button. */
	wxBoxSizer* pSizer = new wxBoxSizer(wxVERTICAL);
	pSizer->Add(m_pSearchBarPanel,    0, wxEXPAND);
	pSizer->Add(m_pContentRowSizer,   1, wxEXPAND);
	pSizer->Add(m_pSearchResultsView, 1, wxEXPAND);

	SetSizer(pSizer);

	m_pSearchBarPanel->Show();
	m_pFilesPanel->Show();
	m_pTagsPanel->Show();

	/* Child windows get hit-testing first; set targets on the main content areas. */
	m_pFilesPanel->SetDropTarget(new TagginFileDropTarget(this));
	m_pTagsPanel->SetDropTarget(new TagginFileDropTarget(this));
	SetDropTarget(new TagginFileDropTarget(this));
}

void TagginFrame::ShowSearchResults(const wxString& sQuery)
{
	wxSizer* const pOuter = GetSizer();
	if (NULL == pOuter || NULL == m_pSearchResultsView || NULL == m_pContentRowSizer)
	{
		return;
	}

	m_pSearchResultsView->SetQuery(sQuery);

	if (NULL != m_pSearchBarPanel)
	{
		pOuter->Show(m_pSearchBarPanel, false);
	}

	/* Recursive=true so every descendant of the content row (FilesPanel,
	   divider, FileInfoPanel) is also hidden, not just the row itself. */
	pOuter->Show(m_pContentRowSizer,   false, /*recursive=*/true);
	pOuter->Show(m_pSearchResultsView, true);
	pOuter->Layout();
}

void TagginFrame::HideSearchResults()
{
	wxSizer* const pOuter = GetSizer();
	if (NULL == pOuter || NULL == m_pSearchResultsView || NULL == m_pContentRowSizer)
	{
		return;
	}

	if (NULL != m_pSearchBarPanel)
	{
		pOuter->Show(m_pSearchBarPanel, true);
	}

	pOuter->Show(m_pSearchResultsView, false);
	pOuter->Show(m_pContentRowSizer,   true,  /*recursive=*/true);
	pOuter->Layout();
}

void TagginFrame::OnSearch(wxCommandEvent& rEvent)
{
	rEvent.Skip();

	if (NULL == m_pSearchBarPanel)
	{
		return;
	}

	const wxString sQuery = m_pSearchBarPanel->GetFullQuery();

	/* Empty submission acts as a "close results view" gesture, restoring
	   the standard FilesPanel / FileInfoPanel layout. */
	if (sQuery.IsEmpty())
	{
		HideSearchResults();
		return;
	}

	ShowSearchResults(sQuery);
}

void TagginFrame::OnSearchCancel(wxCommandEvent& rEvent)
{
	(void)rEvent;
	/* Only the top (catalog) search bar is bound here; it is hidden while
	   the results view is up, so this runs on the catalog view only.
	   Exiting the results view is handled by SearchResultsView's close
	   button via SetOnExitRequested. */
	if (NULL != m_pSearchBarPanel)
	{
		m_pSearchBarPanel->ClearAll();
	}
}

void TagginFrame::OnUndo(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (HistoryManager::instance().Undo())
	{
		FilesPanel* const fp = m_weakFilesPanel.get();
		if (NULL != fp)
		{
			fp->RefreshThumbnailsFromCatalog();
		}
		SetStatusText("Undo");
	}
}

void TagginFrame::OnRedo(wxCommandEvent& rEvent)
{
	(void)rEvent;
	if (HistoryManager::instance().Redo())
	{
		FilesPanel* const fp = m_weakFilesPanel.get();
		if (NULL != fp)
		{
			fp->RefreshThumbnailsFromCatalog();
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

