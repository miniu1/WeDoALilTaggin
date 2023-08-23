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

/* SQLite Includes */
#include "sqlite3.h"

/* ========================================================================= */
/* ================================ Defines ================================ */
/* ========================================================================= */
#define	NEW_SCOPE


#define GUI_APP_TITLE        "Taggin"
#define GUI_NO_PARENT_WINDOW NULL

#if defined(_WIN32) || defined(WIN32)
	#define POPEN  _popen
	#define PCLOSE _pclose

#elif defined(__unix__)
	#define POPEN  popen
	#define PCLOSE pclose

#endif

#define TAGGING_DATABASE_FILEPATH "C:\\Users\\nil\\Documents\\Programming\\programs\\C\\just_a_lil_taggin\\Tags.db"

#define BUFFER_SIZE 128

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
	GUI_ID_TRAIN_DEEPDANBOORU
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
// TODO: Placing absolute list of tags here for now, want to create a new class for it later I think
std::vector<PFile>   allFiles;
std::vector<PEntity> allEntities;
std::vector<PAttr>   allAttributes;
std::vector<PTag>    allTags;

CDeepDanbooruManager DeepDanbooruMgr;

/* ========================================================================= */
/* ============================== Prototypes =============================== */
/* ========================================================================= */
bool DeepDanbooruDoesTagExist(RTag tag);

bool DeepDanbooruTrain(void);
wxArrayString DeepDanbooruInterrogateCLIPOnImage(PFile file);
wxArrayString InterrogateCLIPOnImage(PFile file);

PFile   GetFile(const PFile pFile);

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

bool DeepDanbooruTrain(void)
{
	bool bRet = true;

	char cszPipeBuffer[BUFFER_SIZE];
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
		
	FILE* pDeepDanbooruPipe = POPEN(
		// Command
		sCommand.c_str(),
		// Mode
		"r"
	);

	if (NULL == pDeepDanbooruPipe)
	{
		wxLogError("Failed to create pipe for DeepDanbooru!");
	}
	else
	{
		// Let it do its thing
	}

	return bRet;
}

wxArrayString DeepDanbooruInterrogateCLIPOnImage(PFile file)
{
	// Gather list of suggested tags from CLIP
	wxArrayString tagsArray;
	char cszPipeBuffer[BUFFER_SIZE];
	std::string interrogatedTags = "";
	std::string interrogatedTag = "";
	std::string interrogatedTagConfidence = "";
	std::string temp = "";

	std::string command =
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
		file->getAttributeValueStdString("filepath") + " " + 
		// Path to project
		"--project-path " DEEPDANBOORU_PROJECT_NAME " "
		"--allow-folder";

	FILE* pPipe = POPEN(
		// Command
		command.c_str(),
		// Mode
		"r"
	);

	if (NULL == pPipe)
	{
		wxLogError("Failed to create pipe to interrogate image!");
	}
	else
	{
		// Skip the first two lines
		fgets(cszPipeBuffer, sizeof(cszPipeBuffer), pPipe);
		fgets(cszPipeBuffer, sizeof(cszPipeBuffer), pPipe);
		fgets(cszPipeBuffer, sizeof(cszPipeBuffer), pPipe);
		fgets(cszPipeBuffer, sizeof(cszPipeBuffer), pPipe);
		
		while (fgets(cszPipeBuffer, sizeof(cszPipeBuffer), pPipe) != NULL)
		{
			temp = cszPipeBuffer;
			interrogatedTag = temp.substr(temp.find(")") + 2);
			interrogatedTags += interrogatedTag;
			// TODO: Want to create an explict association between a file's tag and its confidence value
			// TODO: trim whitespace and then convert to float
			// TODO: move this over to tag creation
			interrogatedTagConfidence = temp.substr(temp.find("(") + 1, temp.find(")") - 1);
			tagsArray.Add(interrogatedTag);
		}
		wxString newStr(interrogatedTags);
		wxLogMessage("interrogation results: %s", newStr);

		PCLOSE(pPipe);
	}

	return tagsArray;
}

wxArrayString InterrogateCLIPOnImage(PFile file)
{
	// Gather list of suggested tags from CLIP
	wxArrayString tagsArray;
	char cszPipeBuffer[128];
	std::string interrogatedTags = "";
	std::string interrogatedTag = "";
	std::string interrogatedTagConfidence = "";
	std::string temp = "";

	std::string command = 
		// Python interpreter
		"G:\\SD\\stable-diffusion-webui\\venv\\Scripts\\python.exe "
		// Python source file to execute
		"C:\\Users\\nil\\PycharmProjects\\ai_adven\\clip_interrogator.py "
		// Program arguments
		"--action interrogate --image_path " +
		// Path to image file
		file->getAttributeValueStdString("filepath");

	FILE* pPipe = POPEN(
		// Command
		command.c_str(),
		// Mode
		"r"
	);

	if (NULL == pPipe)
	{
		wxLogError("Failed to create pipe to interrogate image!");
	}
	else
	{
		while (fgets(cszPipeBuffer, sizeof(cszPipeBuffer), pPipe) != NULL)
		{
			temp = cszPipeBuffer;
			interrogatedTag = temp.substr(0, temp.find(" |"));
			interrogatedTags += temp.substr(0, temp.find(" |"));
			// TODO: Want to create an explict association between a file's tag and its confidence value
			// TODO: trim whitespace and then convert to float
			// TODO: move this over to tag creation
			interrogatedTagConfidence = temp.substr(temp.find("|"), temp.size());
			tagsArray.Add(interrogatedTag);
		}
		wxString newStr(interrogatedTags);
		wxLogMessage("interrogation results: %s", newStr);

		PCLOSE(pPipe);
	}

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

	for (auto it = allEntities.cbegin(); it != allEntities.cend(); it++)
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

	for (auto it = allEntities.cbegin(); it != allEntities.cend(); it++)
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

	for (auto it = allAttributes.cbegin(); it != allAttributes.cend(); it++) 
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

	for (auto it = allAttributes.cbegin(); it != allAttributes.cend(); it++)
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

	for (auto it = allTags.cbegin(); it != allTags.cend(); it++)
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

	for (auto it = allTags.cbegin(); it != allTags.cend(); it++)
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

	for (auto it = allTags.cbegin(); it != allTags.cend(); it++)
	{
		if ((*it)->getId() == unTagId)
		{
			pTagRet = (*it);
			break;
		}
	}

	return pTagRet;
}

Attr* GetAttrById(const ENTITY_ID_T unAttrId)
{
	Attr* pAttrRet = NULL;

	// 
	for (auto it = allAttributes.cbegin(); it != allAttributes.cend(); it++)
	{
		if ((*it)->getId() == unAttrId)
		{
			pAttrRet = (*it);
			break;
		}
	}

	return pAttrRet;
}

Entity* GetEntityById(const ENTITY_ID_T unEntityId)
{
	Entity* pEntityRet = NULL;

	for (auto it = allEntities.cbegin(); it != allEntities.cend(); it++)
	{
		if ((*it)->getId() == unEntityId)
		{
			pEntityRet = (*it);
			break;
		}
	}

	return pEntityRet;
}

Tag* CreateTag(Tag& rTag)
{
	return CreateTag(&rTag)
}

// TODO: Not sure if a copy should be made here
Tag* CreateTag(Tag* pTag)
{
	Tag* pTagRet = NULL;

	pTagRet = GetTag(pTag);
	if (NULL == pTagRet)
	{
		allTags.push_back(pTag);
		pTagRet = pTag;

		SaveTagToDatabase(pTag);
	}

	return pTagRet;
}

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
		allAttributes.push_back(pAttr);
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
		allAttributes.push_back(pTempAttr);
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
	PFile    file;
	wxImage  image;
	wxBitmap bitmapImg;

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

	DECLARE_EVENT_TABLE();
};

IMPLEMENT_DYNAMIC_CLASS(ImageViewer, wxPanel);

BEGIN_EVENT_TABLE(ImageViewer, wxPanel)

	EVT_PAINT(ImageViewer::PaintEvent)
	EVT_SIZE(ImageViewer::OnSize)

END_EVENT_TABLE()

ImageViewer::ImageViewer(wxWindow* parent) : wxPanel(parent)
{

}

ImageViewer::ImageViewer() : ImageViewer(NULL)
{

}

void ImageViewer::SetImage(wxString filename, wxBitmapType format)
{
	image.LoadFile(filename, format);
}

void ImageViewer::SetFile(PFile newFile)
{
	file = newFile;
}

PFile ImageViewer::GetFile()
{
	return file;
}

void ImageViewer::Render(wxDC& dc)
{
	int width;
	int height;

	dc.GetSize(&width, &height);

	bitmapImg = wxBitmap(image.Scale(width, height));
	dc.DrawBitmap(bitmapImg, 0, 0);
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
	PFile file;
	wxImage image;
	wxBitmap bitmapImg;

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

Thumbnail::Thumbnail(wxWindow* parent) : wxPanel(parent)
{

}

Thumbnail::Thumbnail() : Thumbnail(NULL)
{

}

void Thumbnail::SetImage(wxString filename, wxBitmapType format)
{
	image.LoadFile(filename, format);
}

void Thumbnail::SetFile(PFile newFile)
{
	file = newFile;
}

PFile Thumbnail::GetFile()
{
	return file;
}

void Thumbnail::Render(wxDC& dc)
{
	int width;
	int height;

	dc.GetSize(&width, &height);

	bitmapImg = wxBitmap(image.Scale(width, height));
	dc.DrawBitmap(bitmapImg, 0, 0);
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

	void AddFile(PFile file);

private:
	std::vector<PFile> files;

	wxStaticText* text;
	std::vector<ImageViewer*> images;
	wxSizer* sizer;

	DECLARE_EVENT_TABLE();
};


FilesPanel::FilesPanel(wxWindow* parent) : wxPanel(parent)
{
	text = new wxStaticText(this, wxID_ANY, "Files");
	wxFont font = text->GetFont();
	font.SetPointSize(16);
	text->SetFont(font);
	sizer = new wxBoxSizer(wxVERTICAL);
	sizer->Add(text, 0, wxGROW | wxALL, 5);
	SetSizer(sizer);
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
	Refresh();
	event.Skip();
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

bool AddFileToDatabase(PFile pFile)
{
	bool     bRet          = false;
	int      nSqlRet       = SQLITE_ERROR;
	sqlite3* pMainDatabase = NULL;
	
	const std::string sFileName = pFile->GetFileName();
	const std::string sFilePath = pFile->getAttributeValueStdString("filepath");
	const std::string sQueryFileStatement = "SELECT filepath FROM files "
		"WHERE filepath = '" + sFilePath + "';";
	struct sqlite3_stmt* pSelectStatement = NULL;
	
	wxLogInfo("Attempting to add file [%s] to database", sFilePath);
	
	// First check to see if the file already exists in the database
	// Can only really compare based on filepath
	if (sqlite3_open(TAGGING_DATABASE_FILEPATH, &pMainDatabase) != 
		SQLITE_OK)
	{
		wxLogError(
			"Failed to open main database file (%s)", 
			TAGGING_DATABASE_FILEPATH
		);
	}
	else if ((nSqlRet = sqlite3_prepare_v2(pMainDatabase, 
		sQueryFileStatement.c_str(), -1, &pSelectStatement, NULL)) != 
		SQLITE_OK)
	{
		wxLogError("Failed to prepare sql statement: %d", nSqlRet);
	}
	else if ((nSqlRet = sqlite3_step(pSelectStatement)) == SQLITE_ROW)
	{
		wxLogInfo("File already exists in database");	
	}
	else if (nSqlRet == SQLITE_DONE)
	{
		wxLogInfo("File not found in database - Adding");

		// Add file first
		const std::string sInsertFile = "INSERT INTO files "
			"(filepath) VALUES ('" + sFilePath + "');";
		if (sqlite3_prepare_v2(pMainDatabase, sInsertFile.c_str(),
			-1, &pSelectStatement, NULL) != SQLITE_OK)
		{
			wxLogError("Failed to prepare sql statement");
		}
		else if (sqlite3_step(pSelectStatement) != SQLITE_DONE)
		{
			wxLogError("Failed to add file to database");
		}
		else
		{
			wxLogInfo("Successfully added file to database");
			bRet = true;
		}

		const int nFileId = sqlite3_last_insert_rowid(pMainDatabase);

		// Then Add all of the file's tags 
		if (bRet)
		{
			const std::vector<Tag*> tags          = pFile->getTags();
			int                     nCurrentTagId = INVALID_ID;
			Tag*                    pCurrentTag   = NULL;
			for (int i = 0; i < tags.size(); i++)
			{
				pCurrentTag = tags.at(i);
				if (NULL == pCurrentTag)
				{
					wxLogError("Tag is NULL at index [%d]!", i);
				}
				else if ((nCurrentTagId = pCurrentTag->getId()) < 0)
				{
					wxLogError("ID [%d] for current tag is negative!", nCurrentTagId);
				}
				else
				{
					const std::string sInsertFileTag = "INSERT INTO file_tags "
						"(file_id, tag_id) VALUES (" + std::to_string(nFileId) + ", " + 
						std::to_string(nCurrentTagId) + "); ";
					if (sqlite3_prepare_v2(pMainDatabase, sInsertFile.c_str(),
						-1, &pSelectStatement, NULL) != SQLITE_OK)
					{
						wxLogError("Failed to prepare sql statement");
					}
					else if (sqlite3_step(pSelectStatement) != SQLITE_DONE)
					{
						wxLogError("Failed to add file to database");
					}
					else
					{
						wxLogInfo("Successfully added file to database");
						bRet = true;
					}
				}
			}
		}
		

		// Add all attributes

		// Finally all entities
		
		
	}
	else
	{
		wxLogError("Failed to execute SQL statement: %d", nSqlRet);
	}

	sqlite3_finalize(pSelectStatement);

	if (NULL != pMainDatabase)
	{
		sqlite3_close(pMainDatabase);
	}

	return bRet;
}

bool CopyFileToDeepDanbooruTrainingDirectory(PFile pFile)
{
	bool bRet = false;
	// Check to see if the file needs to be added to the DeepDanbooru database images directory
	// Take the first two letters of the filename
	char cszTwoLetterPrefix[3] = { '\0' };
	std::string sFilePath = pFile->getAttributeValueStdString("filepath");
	std::string sFileName = sFilePath.substr(sFilePath.rfind(PATH_DELIMITOR) + 1);

	// This will only copy, at most, the first 2 characters of the filename into a temporary buffer
	strncpy_s(
		cszTwoLetterPrefix, 
		sizeof(cszTwoLetterPrefix), 
		sFileName.c_str(),
		(sFileName.size() >= 2 ? 2 : sFileName.size())
	);

	std::string sDeepDanbooruImageFilePath = "C:\\Users\\nil\\PycharmProjects\\ai_adven\\train\\images\\" + std::string(cszTwoLetterPrefix) + "\\" + sFileName;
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
	}

	return bRet;
}

void FilesPanel::AddFile(PFile pFile)
{
	if (NULL == pFile)
	{
		wxLogError("Incoming file is NULL");
	}
	// First check if the file already exists
	else if (GetFile(pFile) != NULL)
	{

	}
	else
	{
		files.push_back(pFile);

		// Show a little thumbnail (not really atm) for the image
		ImageViewer* imageView = new ImageViewer(this);
		imageView->SetFile(pFile);
		// TODO: would like to determine file type and pass that in if there's any value in doing so
		imageView->SetImage(pFile->GetFilePath(), wxBITMAP_TYPE_ANY);

		images.push_back(imageView);
		sizer->Add(imageView, 1, wxGROW, 10);
		Layout();
		Refresh();
		Update();

		if (AddFileToDatabase(pFile))
		{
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
	}
}

BEGIN_EVENT_TABLE(FilesPanel, wxPanel)

	EVT_PAINT(FilesPanel::PaintEvent)
	EVT_SIZE(FilesPanel::OnSize)

END_EVENT_TABLE()


/* ========================================================================= */
/* ============================ TagCreationForm ============================ */
/* ========================================================================= */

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
	for (int i = 0; i < allTags.size(); i++)
	{
		options.Add(allTags.at(i)->getName());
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

	}
	else if (nIdx < 0 || nIdx >= m_pSuggestedTagsList->GetCount())
	{
		// maybe make a debug print here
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

	void SetSelectedFile(PFile pFile);
	void PopulateTags(PFile pFile);

private:
	PFile m_pSelectedFile;
	wxButton* m_pAddTagBtn;
	wxSizer* m_pSizer;
	wxListBox* m_pTagsList;
	wxStaticText* m_pText;

	DECLARE_EVENT_TABLE();
};

IMPLEMENT_DYNAMIC_CLASS(FileTagsPanel, wxPanel);

BEGIN_EVENT_TABLE(FileTagsPanel, wxPanel)
	EVT_SIZE(FileTagsPanel::OnSize)
	EVT_BUTTON(GUI_ADD_TAG_BUTTON_ID, FileTagsPanel::OnAddTagBtnClick)	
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
	m_pAddTagBtn = new wxButton(this, GUI_ADD_TAG_BUTTON_ID, "Add Tag");
	m_pSizer->Add(m_pText, 0, wxGROW | wxALL, 5);
	m_pSizer->Add(m_pTagsList, 1, wxGROW);
	m_pSizer->Add(m_pAddTagBtn);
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
	const std::string sFilePath = pFile->getAttributeValueStdString("filepath");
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
			PTag pTag = NULL;
			for (int i = 0; i < pTagCreateDiag->GetNumInputTagValues(); i++)
			{
				sTagValue = pTagCreateDiag->GetInputTagValueAtIndex(i);
				if (sTagValue != wxEmptyString)
				{
					// This function will either create a new tag if 
					// it doesn't already exist and return it, or 
					// simply return the address to the tag if it 
					// already exists
					pTag = CreateTag(sTagValue.ToStdString());
					if (NULL == pTag)
					{
						wxLogError("Failed to create tag for value %s", sTagValue);
					}
					else
					{
						m_pSelectedFile->addTag(pTag);

						// Also record new tags
						// TODO: Could simply check if the tag exists in the program's list of tags, would have 
						// to make sure that if a tag is added to this list then it was also added to the tags.txt
						// file.
						// Check to see if the new tags exist in the DeepDanbooru's tags.txt file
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

			PopulateTags(m_pSelectedFile);
		}

		pTagCreateDiag->Destroy();
	}

	rEvent.Skip();
}

void RecordNewTag(PTag pTag)
{
	std::ofstream newTagsFile(NEW_TAGS_FILEPATH);
	newTagsFile << pTag << "\n";
}

void FileTagsPanel::PopulateTags(PFile file)
{
	if (NULL == file)
	{
		wxLogError("Incoming file is NULL");
	}
	else
	{
		m_pTagsList->Clear();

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
	for (int i = 0; i < allTags.size(); i++)
	{
		options.Add(allTags.at(i)->getName());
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
	if (NULL == file)
	{
		wxLogError("Incoming file is NULL");
	}
	else
	{
		m_pAttrsList->Clear();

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
	if (NULL == file)
	{
		wxLogError("Incoming file is NULL");
	}
	else
	{
		m_pEntitiesList->Clear();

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
}

void FileEntitiesPanel::OnSize(wxSizeEvent& event)
{
	Refresh();
	event.Skip();
}

/* ========================================================================= */
/* ============================= FileInfoPanel ============================= */
/* ========================================================================= */
class FileInfoPanel : public wxPanel
{
public:
	FileInfoPanel(wxFrame* pParent);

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

FileInfoPanel::FileInfoPanel(wxFrame* pParent) : wxPanel(pParent)
{
	m_pSizer = new wxBoxSizer(wxVERTICAL);

	m_pTagsPanel = new FileTagsPanel(this);
	m_pAttrsPanel = new FileAttributesPanel(this);
	m_pEntitiesPanel = new FileEntitiesPanel(this);

	m_pSizer->Add(m_pTagsPanel, 1, wxGROW);
	m_pSizer->Add(m_pAttrsPanel, 1, wxGROW);
	m_pSizer->Add(m_pEntitiesPanel, 1, wxGROW);

	SetSizer(m_pSizer);

	Layout();
	Refresh();
	Update();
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
		wxLogError("Incoming file is NULL");
	}
	else
	{
		// TODO: the whole file parameter feels redundant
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


/* ========================================================================= */
/* ============================== TagginFrame ============================== */
/* ========================================================================= */
class TagginFrame : public wxFrame
{
public:
	TagginFrame(wxWindow* parent);
	ImageViewer* GetImageViewer();

	void SetTagInfoBasedOnFile(File* pFile);

private:
	void OnAddFile           (wxCommandEvent& rEvent);
	void OnExit              (wxCommandEvent& rEvent);
	void OnAbout             (wxCommandEvent& rEvent);
	void OnClick             (wxMouseEvent&   rEvent);
	void OnEnter             (wxMouseEvent&   rEvent);
	void OnTrainDeepDanbooru (wxCommandEvent& rEvent);
	

	ImageViewer*   m_pImagePanel;

	FilesPanel*    m_pFilesPanel;
	FileInfoPanel* m_pTagsPanel;
};

void TagginFrame::SetTagInfoBasedOnFile(File* pFile)
{
	m_pTagsPanel->SetSelectedFile(pFile);
	m_pTagsPanel->DisplayTagsInfoBasedOnFile(pFile);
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
		File* pFile = new File();
		pFile->addAttribute(
			new Attr("filepath", addFileDialog.GetPath().ToStdString())
		);
		if (NULL != m_pFilesPanel)
		{
			m_pFilesPanel->AddFile(pFile);
		}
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
	SetSize(wxSize(512, 512));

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

	wxSizer* pSizer = new wxBoxSizer(wxHORIZONTAL);

	m_pFilesPanel = new FilesPanel(this);
	m_pTagsPanel = new FileInfoPanel(this);

	pSizer->Add(m_pFilesPanel, 1, wxGROW);
	pSizer->Add(m_pTagsPanel, 1, wxGROW);

	SetSizer(pSizer);

	m_pFilesPanel->Show();
	m_pTagsPanel->Show();
}

ImageViewer* TagginFrame::GetImageViewer()
{
	return m_pImagePanel;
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
		m_pFrame->SetTagInfoBasedOnFile(image->GetFile());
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
	m_pFrame = new TagginFrame(this->GetTopWindow());

	wxInitAllImageHandlers();
	bRet = m_pFrame->Show();

	// TODO: Load all files from the database here
	LoadAllFilesFromDatabase();

	return bRet;
}

wxIMPLEMENT_APP(TagginApp);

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
		wxLogError("Failed to open database file (%s)", TAGGING_DATABASE_FILEPATH);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllTags, -1, &pSelectTagsStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("Failed to prepare sql statement: %d", nRet);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllAttrs, -1, &pSelectAttrsStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("Failed to prepare sql statement: %d", nRet);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllEntities, -1, &pSelectEntitiesStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("Failed to prepare sql statement: %d", nRet);
	}
	else if ((nRet = sqlite3_prepare_v2(pDatabase, szSqlSelectAllFiles, -1, &pSelecFilesStatement, NULL)) != SQLITE_OK)
	{
		wxLogError("Failed to prepare sql statement: %d", nRet);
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
				allTags.push_back(pTag);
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

						if (!bValidAttr && (NULL != pAttr))
						{
							delete pAttr;
							pAttr = NULL;
						}
						else
						{
							allAttributes.push_back(pAttr);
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
				}

				if (bValidEntity)
				{
					// Load all contained attributes next
					snprintf(
						szSqlSelectAllEntities,
						ARRAY_ELEMENT_COUNT(szSqlSelectAllEntities),
						"SELECT entity_id FROM entity_attributes WHERE entity_id = %d;",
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
				}

				if (!bValidEntity && (NULL != pEntity))
				{
					delete pEntity;
					pEntity = NULL;
				}
				else
				{
					allEntities.push_back(pEntity);
				}
			}
		}

		// Load all sub entities for each entity now since all entities have been created and loaded to memory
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
								wxLogError("GetEntityById() returned NULL unexpectedly for ID [%d]!", nEntityId);
							}
							else
							{
								pEntity->addSubEntity(pSubEntity);
							}
						}
					}
				}
			}
		}

		// Finally load all files
		while (sqlite3_step(pSelecFilesStatement) == SQLITE_ROW)
		{
			const int nFileId = sqlite3_column_int(pSelecFilesStatement, SQL_TABLE_FILES_ID_COL_IDX);

			if (nFileId < 0)
			{
				wxLogError("ID returned for file [%d] was negative!", nFileId);
			}
			else
			{
				// Grab all contained tags first	
				// TODO: make constructor with id param
				pFile      = new File();
				bValidFile = true;

				pFile->SetId(nFileId);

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

					while (sqlite3_step(pEntityTags) == SQLITE_ROW)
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
				}

				if (!bValidFile && (NULL != pFile))
				{
					delete pFile;
					pFile = NULL;
				}
				else
				{
					allFiles.push_back(pFile);
				}
			}
		}
	}

	sqlite3_finalize(pSelecFilesStatement);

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

}

void SaveAttrToDatabase(Attr* pAttr)
{

}

void SaveEntityToDatabase(Entity* pEntity)
{

}

void SaveFileToDatabase(File* pFile)
{

}