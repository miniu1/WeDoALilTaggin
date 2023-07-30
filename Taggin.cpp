//#include <limits.h>
//#include <string.h>
//#include <float.h>
//#include "GeneralArray.h"
#include "Top.h"
#include "Tag.h"
#include "Attribute.h"
#include "Entity.h"
#include "File.h"

#include <algorithm>

#define BUF_SIZE  1024
#define MAX_FILES 100

#define EOS '\0'
#define EOL '\n'

#define LAST_CHAR_INDEX(BUF) (strlen(BUF) - 1)
#define STR_LEN_PLUS_NULL_T(STR) (strlen(STR) + 1)

#define INVALID_IDX -1
#define INVALID_ID  -1

enum ATTR_KEYS {
	FILEPATH

};

enum BASES {
	BASE10 = 10
};

enum GET_USER_INT_RET_CODES {
	INVALID_NUM_INPUT      = -1,
	NUM_INPUT_OUT_OF_RANGE = -2
};

enum INIT_FILE_RET_CODES {
	ALLOC_FAIL = -1
};

#if 0
enum MAIN_MENU_COMMANDS {
	MAIN_MENU_INVALID_COMMAND   = -1,
	MAIN_MENU_FILE_OPTIONS      =  0,
	MAIN_MENU_ENTITY_OPTIONS    =  1,
	MAIN_MENU_ATTRIBUTE_OPTIONS =  2,
	MAIN_MENU_TAG_OPTIONS       =  3,
	MAIN_MENU_EXIT              =  4
};

enum FILE_OPTIONS_COMMANDS {
	FILE_OPTIONS_NEW_FILE = 0,
	FILE_OPTIONS_DELETE_FILE,
	FILE_OPTIONS_ADD_ENTITY,
	FILE_OPTIONS_REMOVE_ENTITY,
	FILE_OPTIONS_ADD_ATTRIBUTE,
	FILE_OPTIONS_REMOVE_ATTRIBUTE,
	FILE_OPTIONS_ADD_TAG,
	FILE_OPTIONS_REMOVE_TAG,
	FILE_OPTIONS_EXIT,
};

enum ENTITY_OPTIONS_COMMANDS {
	ENTITY_OPTIONS_NEW_ENTITY,
	ENTITY_OPTIONS_DELETE_ENTITY,
	ENTITY_OPTIONS_ADD_SUB_ENTITY,
	ENTITY_OPTIONS_REMOVE_SUB_ENTITY,
	ENTITY_OPTIONS_ADD_ATTRIBUTE,
	ENTITY_OPTIONS_REMOVE_ATTRIBUTE,
	ENTITY_OPTIONS_ADD_TAG,
	ENTITY_OPTIONS_REMOVE_TAG,
	ENTITY_OPTIONS_EXIT
};

enum ATTRIBUTE_OPTIONS_COMMANDS {
	ATTRIBUTE_OPTIONS_NEW_ATTRIBUTE,
	ATTRIBUTE_OPTIONS_DELETE_ATTRIBUTE,
	ATTRIBUTE_OPTIONS_ADD_NAME_TAG,
	ATTRIBUTE_OPTIONS_REMOVE_NAME_TAG,
	ATTRIBUTE_OPTIONS_ADD_VALUE_TAG,
	ATTRIBUTE_OPTIONS_REMOVE_VALUE_TAG,
	ATTRIBUTE_OPTIONS_EXIT
};

enum TAG_OPTIONS_COMMANDS {
	TAG_OPTIONS_NEW_TAG,
	TAG_OPTIONS_VIEW_ALL_TAGS,
	TAG_OPTIONS_EDIT_TAG,
	TAG_OPTIONS_DELETE_TAG,
	TAG_OPTIONS_EXIT
};
#endif

typedef enum TRUTH {
	B_FALSE = 0,
	B_TRUE  = 1
} BOOL_T;

#ifdef PURE_C
typedef unsigned char bool;
#endif
#if 0
typedef struct menuStringPair {

};
#endif

#define NUM_ATTR_KEY_NAMES 1
const char* AttrKeyNames[] = {
	"filepath"
};

char* getUserStr        (char* userInputBuf, size_t bufSize);
int   getUserInt        (char* userInputStr, size_t bufSize, int* userInputInt);
int   initFile          (PFile userFile);
int   addEntity         (PFile userFile);
int   addAttribute      (PFile userFile);
int   addTag            (PFile userFile);

int   populateFile      (PFile file);
int   populateEntity    (PEntity entity);
int   populateAttribute (PAttr attribute);
int   populateTag       (PTag tag);

PAttr createAttr        (void);
PTag  createTag         (void);

int   printFileDetails       (File* userFile);
void  printMenu              (void);
char* createStrFromUserInput (void);



#ifdef PURE_C
int main(void) {
	// TODO do linked list or something
	File files[MAX_FILES]    = { 0 };
	File currentFile         = { 0 };
	int fileIndex            = 0;
	char userInput[BUF_SIZE] = "";
	int ret                  = RET_OK;
	bool userExit            = B_FALSE;
	int userSelection        = MAIN_MENU_INVALID_COMMAND;

	while (!userExit) {
		printMenu();

		ret = getUserInt(userInput, sizeof(userInput), &userSelection);
		if (ret < RET_OK) {
			puts("Invalid Input\n");
		}
		else {
			switch (userSelection) {
			case MAIN_MENU_NEW_FILE:
				currentFile = files[fileIndex++];
				initFile(&currentFile);
				break;

			case VIEW_FILE_DETAILS:
				FilePrintDetails(&currentFile);
				//printFileDetails(&currentFile);
				break;

			case ADD_ATTRIBUTE:
				addAttribute(&currentFile);
				break;

			case ADD_TAG:
				addTag(&currentFile);
				break;

			case ADD_ENTITY:
				break;

			case ADD_SUB_ENTITY:
				break;

			case MAIN_MENU_EXIT:
				userExit = B_TRUE;
				break;

			default:
				puts("Invalid Selection");
			}
		}
		
	}

	return ret;
}


void printMenu(void) {
	puts("Make a selection: ");
	puts("1. New File");
	puts("2. View File Details");
	puts("3. Add Attribute");
	puts("4. Add Tag");
	puts("5. Add Entity");
	puts("6. Add Sub-Entity");
	puts("7. Select File");
	puts("8. Exit");
}

char* createStrFromUserInput(void) {
	char* userStr                = NULL;
	char  userInputBuf[BUF_SIZE] = "";

	if (getUserStr(userInputBuf, sizeof(userInputBuf)) == NULL) {
		userStr = NULL;
	}
	else {
		userStr = calloc(STR_LEN_PLUS_NULL_T(userInputBuf), sizeof(char));
		if (NULL != userStr) {
			strncpy_s(
				userStr,
				STR_LEN_PLUS_NULL_T(userInputBuf),
				userInputBuf,
				STR_LEN_PLUS_NULL_T(userInputBuf)
			);
		}
	}

	return userStr;
}

int getUserInt(char* userInputStr, size_t bufSize, int* userInputInt) {
	int ret = RET_OK;
	int intRet;
	char* endptr = NULL;

	if (getUserStr(userInputStr, bufSize) == NULL) {
		ret = RET_FAIL;
	}
	else {
		intRet = strtol(userInputStr, &endptr, BASE10);
		if (NULL != endptr && (*endptr != EOS || *endptr == userInputStr[0])) {
			ret = INVALID_NUM_INPUT;
		}
		else if (intRet > INT_MAX || intRet < INT_MIN) {
			ret = NUM_INPUT_OUT_OF_RANGE;
		}
		else {
			*userInputInt = intRet;
		}
	}
	

	return ret;
}

char* getUserStr(char* userInputBuf, size_t bufSize) {
	char* ret;

	ret = fgets(userInputBuf, bufSize, stdin);
	if (NULL != ret) {
		if (userInputBuf[LAST_CHAR_INDEX(userInputBuf)] == EOL) {
			userInputBuf[LAST_CHAR_INDEX(userInputBuf)] = EOS;
		}
	}
	

	return ret;
}

int initFile(File* userFile) {
	int   ret          = RET_OK;
	PAttr filepathAttr = NULL;
	char* filepathName = NULL;
	char* filepathVal  = NULL;

	puts("Enter filepath: ");
	if ((filepathVal = createStrFromUserInput()) == NULL) {
		ret = RET_FAIL;
		puts("Failed to create string from user input");
	}
	/* Allocate filepath attribute object */
	else if (NULL == (filepathAttr = AttrCreateDefault())) {
		ret = ALLOC_FAIL;
		puts("Failed to allocate space for attribute");
	}
	else {
		AttrSetName(filepathAttr, AttrKeyNames[FILEPATH]);
		AttrAppendVal(filepathAttr, filepathVal);
		FileAppendAttribute(userFile, filepathAttr);
	}
	
	return ret;
}

int addEntity(File* userFile) {
	int     ret        = RET_OK;
	PEntity entity     = NULL;
	char*   entityName = NULL;

	puts("Enter Entity Name: ");
	if ((entityName = createStrFromUserInput()) == NULL) {
		ret = RET_FAIL;
		puts("Failed to create string from user input");
	}
	else if (NULL == (entity = EntityCreateDefault())) {
		ret = ALLOC_FAIL;
		puts("Failed to allocate space for entity");
	}
	else if (EntitySetName(entity, entityName) < RET_OK) {
		ret = RET_FAIL;
		puts("Failed to set name for entity");
	}
	else {
		// Get tags

		// Get attributes

		// Get sub entities
	}

	return ret;
}

int addAttribute(File* userFile) {
	int    ret                 = RET_OK;
	char   userInput[BUF_SIZE] = "";
	PAttr  attribute           = NULL;
	char*  attributeName       = NULL;
	void*  attributeVal        = NULL;
	int    numAttrVals         = -1;
	int    i                   = 0;

	
	puts("Enter Attribute Name: ");
	if ((attributeName = createStrFromUserInput()) == NULL) {
		ret = RET_FAIL;
		puts("Failed to create string from user input");
	}
	else if (NULL == (attribute = AttrCreateDefault())) {
		ret = ALLOC_FAIL;
		puts("Failed to allocate space for attribute");
	}
	else if (AttrSetName(attribute, attributeName) < RET_OK) {
		ret = RET_FAIL;
		puts("Failed to set name for attribute object");
	}
	else {
		/* Determine number of values the user wants for the attribute */
		puts("Enter Number of Values: ");
		if (getUserInt(userInput, sizeof(userInput), &numAttrVals) < RET_OK) {
			ret = RET_FAIL;
			puts("Failed to get valid number from user");
		}
		else if (numAttrVals < 0) {
			ret = RET_FAIL;
			puts("Number of values less than zero");
		}
		else {
			for (i = 0; i < numAttrVals; i++) {
				/* Get user input */
				printf("Enter Attribute Value [%d]: ", i);
				if ((attributeVal = createStrFromUserInput()) == NULL) {
					ret = RET_FAIL;
					puts("Failed to get string from user input");
				}
				/* Copy user input over to attribute object */
				else {
					AttrAppendVal(attribute, attributeVal);
				}
			}

			if (RET_OK == ret) {
				FileAppendAttribute(userFile, attribute);
			}
		}
	}

	return ret;
}

int addTag(File* userFile) {
	int   ret                 = RET_OK;
	char  userInput[BUF_SIZE] = "";
	PTag  userTag             = NULL;
	char* tagName             = NULL;

	if (NULL == userFile) {
		ret = RET_FAIL;
	}
	else {
		puts("Enter Tag value:");
		if ((tagName = createStrFromUserInput()) == NULL) {
			ret = RET_FAIL;
			puts("Failed to create string from user input");
		}
#if 0
		if (getUserStr(userInput, sizeof(userInput)) == NULL) {
			ret = RET_FAIL;
			puts("Failed to get user input");
		}
#endif
		else if ((userTag = FileCreateDefault()) == NULL) {
			ret = RET_FAIL;
			puts("Failed to allocate memory for Tag object");
		}
#if 0
		else if ((tagName = calloc(STR_LEN_PLUS_NULL_T(userInput), sizeof(char))) == NULL) {
			ret = RET_FAIL;
			puts("Failed to allocate memory for Tag string");
		}
#endif
		else {
			//strncpy_s(tagName, STR_LEN_PLUS_NULL_T(userInput), userInput, STR_LEN_PLUS_NULL_T(userInput));
			TagSetName(userTag, tagName);
			FileAppendTag(userFile, userTag);
			//GArrayAppendElement(&userFile->tags, userTag);
		}
	}

	return ret;
}

#if 0
int printFileDetails(File* userFile) {
	int   i;
	int   q;
	int   ret         = RET_OK;
	Attr* currentAttr = NULL;

	if (NULL == userFile) {
		ret = RET_FAIL;
	}
	else {
		// Iterate through attributes
		if (NULL != userFile->attributes.data) {
			puts("Attributes:");

			for (i = 0; i < userFile->attributes.dataSize; i++) {
				currentAttr = *(userFile->attributes.data + i);
				if (NULL != currentAttr) {
					if (NULL != currentAttr->values.data) {
						if (1 == currentAttr->values.dataSize) {
							printf("[%s] : \"%s\"\n",
								currentAttr->name,
								(char*)*(currentAttr->values.data)
							);
						}
						else if (currentAttr->values.dataSize > 1) {
							printf("[%s] : {\n", currentAttr->name);
							for (q = 0; q < currentAttr->values.dataSize; q++) {
								printf("  \"%s\"", (char*)*(currentAttr->values.data + q));
								if (i < (userFile->attributes.dataSize - 1)) {
									printf(",");
								}
								printf("\n");
							}
							puts("}");
						}
					}
				}
			}
		}

		// Iterate through entities
	
		// Iterate through tags
	}	
}
#endif

#elif defined(CPP)
#include <vector>
#include <iostream>
#include <string>
using namespace std;

typedef enum MENU_COMMANDS {
	MENU_COMMAND_START = -2,

	/* Generic menu commands */
	MENU_INVALID_COMMAND = -1,
	MENU_EXIT,

	/* Main menu commands */
	MAIN_MENU_FILE_OPTIONS,
	MAIN_MENU_ENTITY_OPTIONS,
	MAIN_MENU_ATTRIBUTE_OPTIONS,
	MAIN_MENU_TAG_OPTIONS,

	/* File options commands */
	FILE_OPTIONS_NEW_FILE,
	FILE_OPTIONS_VIEW_ALL_FILES,
	FILE_OPTIONS_DELETE_FILE,
	FILE_OPTIONS_ADD_ENTITY,
	FILE_OPTIONS_REMOVE_ENTITY,
	FILE_OPTIONS_ADD_ATTRIBUTE,
	FILE_OPTIONS_REMOVE_ATTRIBUTE,
	FILE_OPTIONS_ADD_TAG,
	FILE_OPTIONS_REMOVE_TAG,

	/* Entity options commands */
	ENTITY_OPTIONS_NEW_ENTITY,
	ENTITY_OPTIONS_VIEW_ALL_ENTITIES,
	ENTITY_OPTIONS_DELETE_ENTITY,
	ENTITY_OPTIONS_ADD_SUB_ENTITY,
	ENTITY_OPTIONS_REMOVE_SUB_ENTITY,
	ENTITY_OPTIONS_ADD_ATTRIBUTE,
	ENTITY_OPTIONS_REMOVE_ATTRIBUTE,
	ENTITY_OPTIONS_ADD_TAG,
	ENTITY_OPTIONS_REMOVE_TAG,

	/* Attribute options commands */
	ATTRIBUTE_OPTIONS_NEW_ATTRIBUTE,
	ATTRIBUTE_OPTIONS_VIEW_ALL_ATTRIBUTES,
	ATTRIBUTE_OPTIONS_DELETE_ATTRIBUTE,
	ATTRIBUTE_OPTIONS_ADD_NAME_TAG,
	ATTRIBUTE_OPTIONS_REMOVE_NAME_TAG,
	ATTRIBUTE_OPTIONS_ADD_VALUE_TAG,
	ATTRIBUTE_OPTIONS_REMOVE_VALUE_TAG,

	/* Tag options commands */
	TAG_OPTIONS_NEW_TAG,
	TAG_OPTIONS_VIEW_ALL_TAGS,
	TAG_OPTIONS_EDIT_TAG,
	TAG_OPTIONS_DELETE_TAG,

	MENU_COMMAND_END
} MENU_CMD_T;

const char* menuCommandNames[] = {
	"Exit",

	/* Main Menu */
	"File Options",
	"Entity Options",
	"Attribute Options",
	"Tag Options",

	/* File Options */
	"New File",
	"View All Files",
	"Delete File",
	"Add Entity to File",
	"Remove Entity from File",
	"Add Attribute to File",
	"Remove Attribute from File",
	"Add Tag to File",
	"Remove Tag from File",

	/* Entity Options */
	"New Entity",
	"View All Entities",
	"Delete Entity",
	"Add Sub-Entity to Entity",
	"Remove Sub-Entity from Entity",
	"Add Attribute to Entity",
	"Remove Attribute from Entity",
	"Add Tag to Entity",
	"Remove Tag from Entity",

	/* Attribute Options */
	"New Attribute",
	"View All Attributes",
	"Delete Attribute",
	"Add Name-Tag to Attribute",
	"Remove Name-Tag from Attribute",
	"Add Value-Tag to Attribute",
	"Remove Value-Tag from Attribute",

	/* Tag Options */
	"New Tag",
	"View All Tags",
	"Edit Tag",
	"Delete Tag",
};

vector<MENU_CMD_T> mainMenuCommands = {
	MAIN_MENU_FILE_OPTIONS,
	MAIN_MENU_ENTITY_OPTIONS,
	MAIN_MENU_ATTRIBUTE_OPTIONS,
	MAIN_MENU_TAG_OPTIONS,
	MENU_EXIT
};

vector<MENU_CMD_T> fileMenuCommands = {
	FILE_OPTIONS_NEW_FILE,
	FILE_OPTIONS_VIEW_ALL_FILES,
	FILE_OPTIONS_DELETE_FILE,
	FILE_OPTIONS_ADD_ENTITY,
	FILE_OPTIONS_REMOVE_ENTITY,
	FILE_OPTIONS_ADD_ATTRIBUTE,
	FILE_OPTIONS_REMOVE_ATTRIBUTE,
	FILE_OPTIONS_ADD_TAG,
	FILE_OPTIONS_REMOVE_TAG,
	MENU_EXIT
};

vector<MENU_CMD_T> entityMenuCommands = {
	ENTITY_OPTIONS_NEW_ENTITY,
	ENTITY_OPTIONS_VIEW_ALL_ENTITIES,
	ENTITY_OPTIONS_DELETE_ENTITY,
	ENTITY_OPTIONS_ADD_SUB_ENTITY,
	ENTITY_OPTIONS_REMOVE_SUB_ENTITY,
	ENTITY_OPTIONS_ADD_ATTRIBUTE,
	ENTITY_OPTIONS_REMOVE_ATTRIBUTE,
	ENTITY_OPTIONS_ADD_TAG,
	ENTITY_OPTIONS_REMOVE_TAG,
	MENU_EXIT
};

vector<MENU_CMD_T> attributeMenuCommands = {
	ATTRIBUTE_OPTIONS_NEW_ATTRIBUTE,
	ATTRIBUTE_OPTIONS_VIEW_ALL_ATTRIBUTES,
	ATTRIBUTE_OPTIONS_DELETE_ATTRIBUTE,
	ATTRIBUTE_OPTIONS_ADD_NAME_TAG,
	ATTRIBUTE_OPTIONS_REMOVE_NAME_TAG,
	ATTRIBUTE_OPTIONS_ADD_VALUE_TAG,
	ATTRIBUTE_OPTIONS_REMOVE_VALUE_TAG,
	MENU_EXIT
};

vector<MENU_CMD_T> tagMenuCommands = {
	TAG_OPTIONS_NEW_TAG,
	TAG_OPTIONS_VIEW_ALL_TAGS,
	TAG_OPTIONS_EDIT_TAG,
	TAG_OPTIONS_DELETE_TAG,
	MENU_EXIT
};

union U_ENTITIES {
	vector<PTag>* ref_tags;
	vector<PAttr>* ref_attrs;
	vector<PEntity>* ref_entities;
	vector<PFile>* ref_files;
};

/* 
 * ==========================================================
 * ======================= Prototypes =======================
 * ========================================================== 
 */
PFile    createFileFromInput      (istream& in, ostream& out);
PEntity  createEntityFromInput    (istream& in, ostream& out);
PAttr    createAttributeFromInput (istream& in, ostream& out);
PTag     createTagFromInput       (istream& in, ostream& out);
string   get_entity_str           (ENTITY_TYPE_T entity_type);
void     print_menu               (vector<MENU_CMD_T>& menuCommands);
istream& operator>>               (istream& in, MENU_CMD_T menuCmd);
void     cli_menu                 (vector<MENU_CMD_T>& menu_cmds);
void     execute_command          (MENU_CMD_T userCmdSelection);
int      cli_get_int              (void);

template <class T>
void cli_print_all_instances_of_entity(T gen_entities);
vector<PGenEntity>::iterator get_entity_iterator_by_id(ENTITY_ID_T id, ENTITY_TYPE_T entityType);
template <class T>
T get_entity_by_id(ENTITY_ID_T id, ENTITY_TYPE_T entityType);
template <typename T>
typename vector<T>::iterator cli_get_entity_iterator_with_prompt(ENTITY_TYPE_T entityType);
template <class T>
T cli_get_entity_with_prompt(ENTITY_TYPE_T entity_type);
template <typename T>
bool does_entity_exist(T entity, ENTITY_TYPE_T entity_type);
template <class T>
T find_entity(T entity, ENTITY_TYPE_T entity_type);
vector<PGenEntity>* get_entities(ENTITY_TYPE_T entityType);

PTag find_tag_by_id(ENTITY_ID_T tag_id);
PAttr find_attr_by_id(ENTITY_ID_T attr_id);
PEntity find_entity_by_id(ENTITY_ID_T entity_id);
PFile find_file_by_id(ENTITY_ID_T file_id);

PTag find_tag_by_tag(PTag tag);
PAttr find_attr_by_attr(PAttr attr);
PEntity find_entity_by_entity(PEntity entity);
PFile find_file_by_file(PFile file);

template <typename T>
ENTITY_ID_T cli_get_entity_id(ENTITY_TYPE_T entity_type);

PTag cli_get_tag_by_user_selection();
PAttr cli_get_attr_by_user_selection();
PEntity cli_get_entity_by_user_selection();
PFile cli_get_file_by_user_selection();


/*
 * ==========================================================
 * ======================== Globals =========================
 * ========================================================== 
 */
vector<PFile>   files;
vector<PEntity> entities;
vector<PAttr>   attributes;
vector<PTag>    tags;

/* 
 * ==========================================================
 * ======================= Definitions ======================
 * ========================================================== 
 */
PTag cli_get_tag_by_user_selection()
{
	ENTITY_ID_T tag_id = INVALID_ID;
	PTag        tag_ret   = NULL;

	cout << get_entity_str(ENTITY_TYPE_TAG) << endl;
	cli_print_all_instances_of_entity(tags);

	cout << "Make a selection based on ID" << endl;
	tag_id = cli_get_int();
	if (tag_id < 0) 
	{
		cout << "Entity ID is invalid" << endl;
		tag_id = INVALID_ID;
	}
	else
	{
		tag_ret = find_tag_by_id(tag_id);
	}

	return tag_ret;
}

PAttr cli_get_attr_by_user_selection()
{
	ENTITY_ID_T attr_id  = INVALID_ID;
	PAttr       attr_ret = NULL;

	cout << get_entity_str(ENTITY_TYPE_ATTRIBUTE) << endl;
	cli_print_all_instances_of_entity(attributes);

	cout << "Make a selection based on ID" << endl;
	attr_id = cli_get_int();
	if (attr_id < 0)
	{
		cout << "Entity ID is invalid" << endl;
		attr_id = INVALID_ID;
	}
	else
	{
		attr_ret = find_attr_by_id(attr_id);
	}

	return attr_ret;
}

PEntity cli_get_entity_by_user_selection()
{
	ENTITY_ID_T entity_id  = INVALID_ID;
	PEntity     entity_ret = NULL;

	cout << get_entity_str(ENTITY_TYPE_ENTITY) << endl;
	cli_print_all_instances_of_entity(entities);

	cout << "Make a selection based on ID" << endl;
	entity_id = cli_get_int();
	if (entity_id < 0) 
	{
		cout << "Entity ID is invalid" << endl;
		entity_id = INVALID_ID;
	}
	else
	{
		entity_ret = find_entity_by_id(entity_id);
	}

	return entity_ret;
}

PFile cli_get_file_by_user_selection()
{
	ENTITY_ID_T file_id  = INVALID_ID;
	PFile       file_ret = NULL;

	cout << get_entity_str(ENTITY_TYPE_FILE) << endl;
	cli_print_all_instances_of_entity(files);

	cout << "Make a selection based on ID" << endl;
	file_id = cli_get_int();
	if (file_id < 0)
	{
		cout << "Entity ID is invalid" << endl;
		file_id = INVALID_ID;
	}
	else
	{
		file_ret = find_file_by_id(file_id);
	}

	return file_ret;
}

PTag find_tag_by_id(ENTITY_ID_T tag_id)
{
	PTag tag_ret = NULL;

	for (auto it = tags.cbegin(); it != tags.cend(); it++) {
		if ((*it)->getId() == tag_id) {
			tag_ret = (*it);
			break;
		}
	}

	return tag_ret;
}

PAttr find_attr_by_id(ENTITY_ID_T attr_id)
{
	PAttr attr_ret = NULL;

	for (auto it = attributes.cbegin(); it != attributes.cend(); it++) {
		if ((*it)->getId() == attr_id) {
			attr_ret = (*it);
			break;
		}
	}

	return attr_ret;
}

PEntity find_entity_by_id(ENTITY_ID_T entity_id)
{
	PEntity entity_ret = NULL;

	for (auto it = entities.cbegin(); it != entities.cend(); it++) {
		if ((*it)->getId() == entity_id) {
			entity_ret = (*it);
			break;
		}
	}

	return entity_ret;
}

PFile find_file_by_id(ENTITY_ID_T file_id)
{
	PFile file_ret = NULL;

	for (auto it = files.cbegin(); it != files.cend(); it++) {
		if ((*it)->getId() == file_id) {
			file_ret = (*it);
			break;
		}
	}

	return file_ret;
}

PTag find_tag_by_tag(PTag tag)
{
	PTag tag_ret = NULL;

	for (auto it = tags.cbegin(); it != tags.cend(); it++) {
		if ((*it) == tag) {
			tag_ret = (*it);
			break;
		}
	}

	return tag_ret;
}

PAttr find_attr_by_attr(PAttr attr)
{
	PAttr attr_ret = NULL;

	for (auto it = attributes.cbegin(); it != attributes.cend(); it++) {
		if ((*it) == attr) {
			attr_ret = (*it);
			break;
		}
	}

	return attr_ret;
}

PEntity find_entity_by_entity(PEntity entity)
{
	PEntity entity_ret = NULL;

	for (auto it = entities.cbegin(); it != entities.cend(); it++) {
		if ((*it) == entity) {
			entity_ret = (*it);
			break;
		}
	}

	return entity_ret;
}

PFile find_file_by_file(PFile file)
{
	PFile file_ret = NULL;

	for (auto it = files.cbegin(); it != files.cend(); it++) {
		if ((*it) == file) {
			file_ret = (*it);
			break;
		}
	}

	return file_ret;
}

template <class T>
void cli_print_all_instances_of_entity(T gen_entities) {
	for (auto it = gen_entities.cbegin(); it != gen_entities.cend(); it++) {
		cout << (*it) << "\n";
	}

	cout << endl;
}

vector<PGenEntity>::iterator get_entity_iterator_by_id(ENTITY_ID_T id, ENTITY_TYPE_T entityType) {
	vector<PGenEntity>::iterator itRet;
	vector<PGenEntity>*          gen_entities = NULL;


	switch (entityType)
	{
	case ENTITY_TYPE_TAG:
		gen_entities->resize(tags.size());
		transform(tags.begin(), tags.end(), gen_entities->begin(), [](PTag tag) { return dynamic_cast<PGenEntity>(tag); });
		break;

	case ENTITY_TYPE_ATTRIBUTE:
		gen_entities->resize(attributes.size());
		transform(attributes.begin(), attributes.end(), gen_entities->begin(), [](PAttr attr) { return dynamic_cast<PGenEntity>(attr); });
		break;

	case ENTITY_TYPE_ENTITY:
		gen_entities->resize(entities.size());
		transform(entities.begin(), entities.end(), gen_entities->begin(), [](PEntity entity) { return dynamic_cast<PGenEntity>(entity); });
		break;

	case ENTITY_TYPE_FILE:
		gen_entities->resize(files.size());
		transform(files.begin(), files.end(), gen_entities->begin(), [](PFile file) { return dynamic_cast<PGenEntity>(file); });
		break;
	}

	for (itRet = gen_entities->begin(); itRet != gen_entities->end(); itRet++) {
		if (id == (*itRet)->getId()) {
			break;
		}
	}

	return itRet;
}

template <class T>
T get_entity_by_id(ENTITY_ID_T id, ENTITY_TYPE_T entityType) {
	return *(get_entity_iterator_by_id<T>(id, entityType));
}

vector<PGenEntity>::iterator cli_get_entity_iterator_with_prompt(ENTITY_TYPE_T entityType) {
	ENTITY_ID_T                  entityId    = INVALID_ID;
	vector<PGenEntity>::iterator entityItRet;

	/*entityId = cli_get_entity_by_user_selection();
	if (INVALID_ID != entityId) {
		entityItRet = get_entity_iterator_by_id(entityId, entityType);
	}*/

	return entityItRet;
}

template <class T>
T cli_get_entity_with_prompt(ENTITY_TYPE_T entity_type) {
	ENTITY_ID_T entity_id  = INVALID_ID;
	T           entity_ret = NULL;

	entity_id = cli_get_entity_id<T>(entity_type);
	if (INVALID_ID != entity_id) {
		entity_ret = get_entity_by_id<T>(entity_id, entity_type);
	}

	return entity_ret;
}

template <typename T>
bool does_entity_exist(T entity, ENTITY_TYPE_T entity_type) {
	bool       entity_exists = false;
	vector<T>* entities      = get_entities(entity_type);

	for (auto it = tags.cbegin(); it != tags.cend(); it++) {
		if ((*it) == entity) {
			entity_exists = true;
			break;
		}
	}

	return entity_exists;
}

template <class T>
T find_entity(T entity, ENTITY_TYPE_T entity_type) {
	T                   entity_ret = NULL;
	vector<PGenEntity>* entities = get_entities(entity_type);


	for (auto it = entities->begin(); it != entities->end(); it++) {
		if ((*it) == entity) {
			entity_ret = dynamic_cast<T>(*it);
			break;
		}
	}

	return entity_ret;
}

vector<PGenEntity>* get_entities(ENTITY_TYPE_T entityType) {
	vector<PGenEntity>* gen_entities = NULL;


	switch (entityType)
	{
	case ENTITY_TYPE_TAG:
		gen_entities->resize(tags.size());
		transform(tags.begin(), tags.end(), gen_entities->begin(), [](PTag tag) { return dynamic_cast<PGenEntity>(tag); });
		break;

	case ENTITY_TYPE_ATTRIBUTE:
		gen_entities->resize(attributes.size());
		transform(attributes.begin(), attributes.end(), gen_entities->begin(), [](PAttr attr) { return dynamic_cast<PGenEntity>(attr); });
		break;

	case ENTITY_TYPE_ENTITY:
		gen_entities->resize(entities.size());
		transform(entities.begin(), entities.end(), gen_entities->begin(), [](PEntity entity) { return dynamic_cast<PGenEntity>(entity); });
		break;

	case ENTITY_TYPE_FILE:
		gen_entities->resize(files.size());
		transform(files.begin(), files.end(), gen_entities->begin(), [](PFile file) { return dynamic_cast<PGenEntity>(file); });
		break;
	
	default:
		cout << "Unrecognized entity type passed in" << endl;
		break;

	}

	return gen_entities;
}

string get_entity_str(ENTITY_TYPE_T entity_type) {
	string strRet = "N/A";

	switch (entity_type) {
	case ENTITY_TYPE_FILE:
		strRet = "Files";
		break;

	case ENTITY_TYPE_ENTITY:
		strRet = "Entities";
		break;

	case ENTITY_TYPE_ATTRIBUTE:
		strRet = "Attributes";
		break;

	case ENTITY_TYPE_TAG:
		strRet = "Tags";
		break;

	default:
		cout << "Unrecognized entity type passed in" << endl;
		break;

	}

	return strRet;
}

template <typename T>
ENTITY_ID_T cli_get_entity_id(ENTITY_TYPE_T entity_type) {
#if 0
	ENTITY_ID_T entity_id         = INVALID_ID;
	bool        entity_found      = false;
	bool        valid_entity_type = true;
	string      entity_str        = "";

	vector<T>* entities = get_entities(entity_type);
	if (NULL == entities) {
		valid_entity_type = false;
	}
	else {
		entity_str = get_entity_str(entity_type);
		cout << entity_str << endl;
		cli_print_all_instances_of_entity(entities);
	}

#if 0
	switch (entityType) {
	case ENTITY_TYPE_FILE:
		cout << "Files:" << endl;
		cli_print_all_instances_of_entity(files);
		break;

	case ENTITY_TYPE_ENTITY:
		cout << "Entities:" << endl;
		cli_print_all_instances_of_entity(entities);
		break;

	case ENTITY_TYPE_ATTRIBUTE:
		cout << "Attributes:" << endl;
		cli_print_all_instances_of_entity(attributes);
		break;

	case ENTITY_TYPE_TAG:
		cout << "Tags:" << endl;
		cli_print_all_instances_of_entity(tags);
		break;

	default:
		cout << "Unrecognized entity type passed in" << endl;
		validEntityType = false;
		break;

	}
#endif

	if (valid_entity_type) {
		cout << "Make a selection based on ID" << endl;
		entity_id = cli_get_int();
		if (entity_id < 0) {
			cout << "Entity ID is invalid" << endl;
			entity_id = INVALID_ID;
		}
	}

	return entity_id;
#endif
}

void print_menu(vector<MENU_CMD_T>& menuCommands) 
{
	int cmdIndex = 1;
	for (auto cmd : menuCommands) 
	{
		cout << cmdIndex++ << ". " << menuCommandNames[cmd] << endl;
	}
}

istream& operator>>(istream& in, MENU_CMD_T menuCmd) 
{
	int intVal;

	in >> intVal;

	if ((intVal > MENU_COMMAND_START) && (intVal < MENU_COMMAND_END)) {
		menuCmd = static_cast<MENU_CMD_T>(intVal);
	}
	else {
		menuCmd = MENU_INVALID_COMMAND;
	}

	return in;
}

void cli_menu(vector<MENU_CMD_T>& menu_cmds) 
{
	int        user_cmd_idx_sel = INVALID_IDX;
	MENU_CMD_T user_cmd_sel     = MENU_INVALID_COMMAND;

	print_menu(menu_cmds);
	while (user_cmd_sel != MENU_EXIT) 
	{
		cout << "Make a selection: ";
		user_cmd_idx_sel = cli_get_int();
		// commands will be printed prefixed with an index number e.g.) "1. Menu command"
		if (user_cmd_idx_sel < 1 || user_cmd_idx_sel > menu_cmds.size()) 
		{
			cout << "Selection falls out of bounds" << endl;
			print_menu(menu_cmds);
		}
		else {
			// Grab actual menu command from user index selected
			user_cmd_sel = menu_cmds[(user_cmd_idx_sel - 1)];
			execute_command(user_cmd_sel);
			if (user_cmd_sel != MENU_EXIT) 
			{
				print_menu(menu_cmds);
				cout << "Make a selection: " << endl;
			}
		}
	}
}

int cli_get_int(void) {
	int ret;

	if (!(cin >> ret)) {
		cin.clear();
		cin.ignore(cin.rdbuf()->in_avail(), '\n');
	}

	return ret;
}

string cli_get_str(void) {
	string ret;
#if 0
	(cin >> ret);

	cin.clear();
	cin.ignore(cin.rdbuf()->in_avail(), '\n');
#endif
	std::getline(cin >> ws, ret);

	return ret;
}

void execute_command(MENU_CMD_T userCmdSelection) {
	union {
		PTag    tag;
		PAttr   attr;
		PEntity entity;
		PFile   file;
	} helper;

	switch (userCmdSelection) {
	case MAIN_MENU_FILE_OPTIONS:
		cli_menu(fileMenuCommands);
		break;
	case MAIN_MENU_ENTITY_OPTIONS:
		cli_menu(entityMenuCommands);
		break;
	case MAIN_MENU_ATTRIBUTE_OPTIONS:
		cli_menu(attributeMenuCommands);
		break;
	case MAIN_MENU_TAG_OPTIONS:
		cli_menu(tagMenuCommands);
		break;
	case FILE_OPTIONS_NEW_FILE:
		helper.file = createFileFromInput(cin, cout);
		files.push_back(helper.file);
		break;
	case FILE_OPTIONS_VIEW_ALL_FILES:
		cout << "Files:" << endl;
		cli_print_all_instances_of_entity(files);
		break;
	case FILE_OPTIONS_DELETE_FILE:
	case FILE_OPTIONS_ADD_ENTITY:
	case FILE_OPTIONS_REMOVE_ENTITY:
	case FILE_OPTIONS_ADD_ATTRIBUTE:
	case FILE_OPTIONS_REMOVE_ATTRIBUTE:
	case FILE_OPTIONS_ADD_TAG:
	case FILE_OPTIONS_REMOVE_TAG:
		break;
	case ENTITY_OPTIONS_NEW_ENTITY:
		helper.entity = createEntityFromInput(cin, cout);
		entities.push_back(helper.entity);
		break;
	case ENTITY_OPTIONS_VIEW_ALL_ENTITIES:
		cout << "Entities:" << endl;
		cli_print_all_instances_of_entity(entities);
		break;
	case ENTITY_OPTIONS_DELETE_ENTITY:
	case ENTITY_OPTIONS_ADD_SUB_ENTITY:
	case ENTITY_OPTIONS_REMOVE_SUB_ENTITY:
	case ENTITY_OPTIONS_ADD_ATTRIBUTE:
	case ENTITY_OPTIONS_REMOVE_ATTRIBUTE:
	case ENTITY_OPTIONS_ADD_TAG:
	case ENTITY_OPTIONS_REMOVE_TAG:
		break;
	case ATTRIBUTE_OPTIONS_NEW_ATTRIBUTE:
		helper.attr = createAttributeFromInput(cin, cout);
		attributes.push_back(helper.attr);
		break;
	case ATTRIBUTE_OPTIONS_VIEW_ALL_ATTRIBUTES:
		cout << "Attributes:" << endl;
		cli_print_all_instances_of_entity(attributes);
		break;
	case ATTRIBUTE_OPTIONS_DELETE_ATTRIBUTE:
	case ATTRIBUTE_OPTIONS_ADD_NAME_TAG:
	case ATTRIBUTE_OPTIONS_REMOVE_NAME_TAG:
	case ATTRIBUTE_OPTIONS_ADD_VALUE_TAG:
	case ATTRIBUTE_OPTIONS_REMOVE_VALUE_TAG:
		break;
	case TAG_OPTIONS_NEW_TAG:
		helper.tag = createTagFromInput(cin, cout);
		tags.push_back(helper.tag);
		break;
	case TAG_OPTIONS_VIEW_ALL_TAGS:
		cout << "Tags:" << endl;
		cli_print_all_instances_of_entity(tags);
		break;
	case TAG_OPTIONS_EDIT_TAG:
	case TAG_OPTIONS_DELETE_TAG:
	case MENU_EXIT:
		break;
	default:
		break;
	}
}

int main(void) 
{
	PFile   currentFile      = NULL;
	PEntity currentEntity    = NULL;
	PAttr   currentAttribute = NULL;
	PTag    currentTag       = NULL;
	int     ret              = RET_OK;
	bool    userExit         = B_FALSE;
	int     userSelection    = MENU_INVALID_COMMAND;

	cli_menu(mainMenuCommands);
#if 0
	/* CLI menu */
	while (!userExit) {
		printMenu();

		if (!cin >> userSelection) {
			cout << "Invalid Input - Please input an integer for a menu selection" << endl;
		}
		else {
			// Main Menu
			switch (userSelection) {
			case MAIN_MENU_FILE_OPTIONS:
				fileOptionsMenu();
				if (!cin >> userSelection) {
					cout << "Invalid Input - Please input an integer for a menu selection" << endl;
				}
				else {
					// File Options Menu
					switch (userSelection) {
					case FILE_OPTIONS_NEW_FILE:
						currentFile = new File{ };

						if (nullptr == currentFile) {
							cout << "Failed to allocate File object" << endl;
						}
						else if (initFile(currentFile) < RET_OK) {
							delete currentFile;
							currentFile = nullptr;
						}
						else {
							files.push_back(currentFile);

							// Add File to database
						}
						break;

					case FILE_OPTIONS_DELETE_FILE:
						// Iterate through all files and display their id and filename
						// Have user select which one to delete
						// Do: delete <userSelectedFile>;
						// Also remove that reference from the main list of files
						// Then break;
						long                         fileId    { INVALID_ID };
						bool                         fileFound { false };
						vector<PFile>::iterator it        {  };

						it = cli_get_entity_iterator_with_prompt(ENTITY_TYPE_FILE);
						if (nullptr == *it) {
							cout << "File with ID [" << fileId << "] was not found" << endl;
						}
						else {

							// Delete File from database


							delete (*it);

							// Remove from local vector array
							files.erase(it);
						}

						break;

					case FILE_OPTIONS_ADD_ENTITY:
						// Display list of files to select and add entity to
						// Display list of entities and have user either select one of the existing entities or create a new one
						ENTITY_ID_T                    fileId          { INVALID_ID };
						ENTITY_ID_T                    entityId        { INVALID_ID };
						vector<PFile>::iterator   fileIt          { };
						vector<PEntity>::iterator entityIt        { };
						bool                           createNewEntity { false };
						PEntity                        entity          { nullptr };
						PFile                          file            { nullptr };


						fileIt = cli_get_entity_iterator_with_prompt(ENTITY_TYPE_FILE);
						if (nullptr != *fileIt) {
							cout << "Select whether an existing entity should be added or a newly created entity should be added: (true/false) " << endl;
							if (!(cin >> createNewEntity)) {
								cout << "Failed to get a valid selection" << endl;
							}
							else {
								if (createNewEntity) {

								}
								else {
									entity = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_ENTITY));
								}

								if (nullptr != entity) {
									file->addEntity(entity);
								}
							}
						}
						
						break;

					case FILE_OPTIONS_REMOVE_ENTITY:
						PFile   file   { nullptr };
						PEntity entity { nullptr };

						file = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_FILE));
						if (nullptr != *fileIt) {
							entity = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_ENTITY));

							if (nullptr != entity) {
								file->removeEntity(entity);
							}
						}

						break;

					case FILE_OPTIONS_ADD_ATTRIBUTE:
						PFile file      { nullptr };
						PAttr attribute { nullptr };

						file = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_FILE));
						if (nullptr != *fileIt) {
							if (!(cin >> createNewEntity)) {
								cout << "Failed to get a valid selection" << endl;
							}
							else {
								if (createNewEntity) {

								}
								else {
									attribute = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_ATTRIBUTE));
								}

								if (nullptr != attribute) {
									file->addAttribute(attribute);
								}
							}
						}

						break;

					case FILE_OPTIONS_REMOVE_ATTRIBUTE:
						PFile file     { nullptr };
						PAttr attribute{ nullptr };

						file = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_FILE));
						if (nullptr != *fileIt) {
							attribute = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_ATTRIBUTE));

							if (nullptr != attribute) {
								file->removeAttribute(attribute);
							}
						}

						break;

					case FILE_OPTIONS_ADD_TAG:
						PFile file { nullptr };
						PTag  tag  { nullptr };

						file = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_FILE));
						if (nullptr != *fileIt) {
							if (!(cin >> createNewEntity)) {
								cout << "Failed to get a valid selection" << endl;
							}
							else {
								if (createNewEntity) {

								}
								else {
									tag = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_TAG));
								}

								if (nullptr != tag) {
									file->addTag(tag);
								}
							}
						}

						break;

					case FILE_OPTIONS_REMOVE_TAG:
						PFile file { nullptr };
						PTag  tag  { nullptr };

						file = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_FILE));
						if (nullptr != *fileIt) {
							tag = *(cli_get_entity_iterator_with_prompt(ENTITY_TYPE_TAG));

							if (nullptr != tag) {
								file->removeTag(tag);
							}
						}

						break;

					case FILE_OPTIONS_EXIT:

						break;

					default:
						break;
					}
				}

				break;

			case MAIN_MENU_ENTITY_OPTIONS:
				if (!cin >> userSelection) {
					cout << "Invalid Input - Please input an integer for a menu selection" << endl;
				}
				else {
					switch (userSelection) {
					case ENTITY_OPTIONS_NEW_ENTITY:

						break;

					case ENTITY_OPTIONS_DELETE_ENTITY:

						break;


					}
				
				}
				
				currentEntity = new Entity { };
				if (nullptr == currentEntity) {
					cout << "Failed to allocate Entity object" << endl;
				}
				else {

				}
				break;

			case MAIN_MENU_ATTRIBUTE_OPTIONS:
				currentAttribute = new Attribute { };
				if (nullptr == currentAttribute) {
					cout << "Failed to allocate Attribute object" << endl;
				}
				else {

				}
				break;

			case MAIN_MENU_TAG_OPTIONS:
				currentTag = new Tag { };
				if (nullptr == currentTag) {
					cout << "Failed to allocate Tag object" << endl;
				}
				else {

				}
				break;

			case MAIN_MENU_EXIT:
				userExit = B_TRUE;
				break;

			default:
				puts("Invalid Selection");
			}
		}

	}
#endif

	return ret;
}

#if 0
void printMenu(void) {
	puts("Main Menu:");
	puts("1. New File");
	puts("2. View File Details");
	puts("3. Add Attribute");
	puts("4. Add Tag");
	puts("5. Add Entity");
	puts("6. Add Sub-Entity");
	puts("7. Select File");
	puts("8. Exit");
}

void fileOptionsMenu(void) {
	puts("File Options Menu:");
	puts("1. New File");
	puts("2. Delete File");
	puts("3. Add Entity to File");
	puts("4. Remove Entity From File");
	puts("5. Add Attribute to File");
	puts("6. Remove Attribute from File");
	puts("7. Add Tag to File");
	puts("8. Remove Tag from File");
	puts("9. Exit");
}

void entityOptionsMenu(void) {
	puts("Entity Options Menu:");
	puts("1. New Entity");
	puts("2. Delete Entity");
	puts("3. Add Sub-Entity to Entity");
	puts("4. Remove Sub-Entity From Entity");
	puts("5. Add Attribute to Entity");
	puts("6. Remove Attribute from Entity");
	puts("7. Add Tag to Entity");
	puts("8. Remove Tag from Entity");
	puts("9. Exit");
}
#endif

#if 0
char* createStrFromUserInput(void) {
	char* userStr = NULL;
	char  userInputBuf[BUF_SIZE] = "";

	if (getUserStr(userInputBuf, sizeof(userInputBuf)) == NULL) {
		userStr = NULL;
	}
	else {
		userStr = (char*)calloc(STR_LEN_PLUS_NULL_T(userInputBuf), sizeof(char));
		if (NULL != userStr) {
			strncpy_s(
				userStr,
				STR_LEN_PLUS_NULL_T(userInputBuf),
				userInputBuf,
				STR_LEN_PLUS_NULL_T(userInputBuf)
			);
		}
	}

	return userStr;
}

int getUserInt(char* userInputStr, size_t bufSize, int* userInputInt) {
	int   ret    = RET_OK;
	int   intRet = 0;
	char* endptr = NULL;

	if (getUserStr(userInputStr, bufSize) == NULL) {
		ret = RET_FAIL;
	}
	else {
		intRet = strtol(userInputStr, &endptr, BASE10);
		if (NULL != endptr && (*endptr != EOS || *endptr == userInputStr[0])) {
			ret = INVALID_NUM_INPUT;
		}
		else if (intRet > INT_MAX || intRet < INT_MIN) {
			ret = NUM_INPUT_OUT_OF_RANGE;
		}
		else {
			*userInputInt = intRet;
		}
	}


	return ret;
}

char* getUserStr(char* userInputBuf, size_t bufSize) {
	char* ret;

	ret = fgets(userInputBuf, bufSize, stdin);
	if (NULL != ret) {
		if (userInputBuf[LAST_CHAR_INDEX(userInputBuf)] == EOL) {
			userInputBuf[LAST_CHAR_INDEX(userInputBuf)] = EOS;
		}
	}


	return ret;
}
#endif

vector<PTag> create_multiple_tags_from_input(istream& in, ostream& out)
{
	vector<PTag> new_tags;

	return new_tags;
}

PFile createFileFromInput(istream& in, ostream& out) 
{
	// 1. Create new File
	PFile file_ret = new File();

	// Ask name of file
	// TODO: want to create an attribute without prompting the user for attr name i.e. attribute name is already known but 
	// just want to get value (filename, filesize, etc.)
	out << "Enter filename: " << endl;
	PTag filename = createTagFromInput(in, out);

	// 2. ask how many entities to add to file
	// 3. foreach entity ask whether adding existing or newly created entity
	// 4. [if] adding existing entity then display all entities and have user select based on ID
	// 5. select entity based on ID and add it to File's entities vector
	// 6. [else] create new Entity and have user fill in all attributes: { subEntities, attributes, tags }
	// 7. repeat steps 2 - 6 for attributes and tags
	PFile   temp_file_ref = NULL;
	PEntity entity        = NULL;
	PAttr   file_attr     = NULL;
	PTag    file_tag      = NULL;
	int     num_values    = 0;
	bool    free_file     = false;

	// TODO: create a local temp file first, don't have to allocate one if we don't need to
	//       in the case that the entity already exists
	// TODO: clean up the order of which stuff is added to the file (tags -> attributes -> entities)
	if (!file_ret)
	{
		out << "Failed to allocate File object" << endl;
	}
	else
	{
		// All entities should have a name (I think) - actually maybe not, too restrictive

		// Getting Attributes
		out << "Enter number of attributes for File object" << endl;
		if (!(in >> num_values))
		{
			out << "Failed to get valid number of attributes" << endl;
			free_file = true;
		}
		else if (num_values < 0)
		{
			out << "Invalid value for number of attributes" << endl;
			free_file = true;
		}
		else {
			for (int i = 0; i < num_values; ++i)
			{
				// Get entity from user
				file_attr = createAttributeFromInput(in, out);
				if (NULL == file_attr)
				{
					out << "Failed to create attribute for file" << endl;
					free_file = true;
					break;
				}

				// Add attribute to entity
				if (file_ret->addAttribute(file_attr) < RET_OK)
				{
					out << "Failed to add attribute to file" << endl;
					free_file = true;
					break;
				}
			}

			if (!free_file)
			{
				// Getting Tags 
				out << "Enter number of tags for file object" << endl;
				if (!(in >> num_values))
				{
					out << "Failed to get valid number of tags" << endl;
					free_file = true;
				}
				else if (num_values < 0)
				{
					out << "Invalid value for number of tags" << endl;
					free_file = true;
				}
				else
				{
					for (int i = 0; i < num_values; i++)
					{
						// Get tag from user
						file_tag = createTagFromInput(in, out);
						if (NULL == file_tag)
						{
							out << "Failed to create tag for file" << endl;
							free_file = true;
							break;
						}
						// Add tag to entity
						else if (file_ret->addTag(file_tag) < RET_OK)
						{
							out << "Failed to add tag to file" << endl;
							free_file = true;
							break;
						}
					}
				}

				if (!free_file)
				{
					// Get any sub entities
					out << "Enter number of entities for file" << endl;
					if (!(in >> num_values))
					{
						out << "Failed to get valid number of entities" << endl;
						free_file = true;
					}
					else if (num_values < 0)
					{
						out << "Invalid value for number of entities" << endl;
						free_file = true;
					}
					else
					{
						for (int i = 0; i < num_values; i++)
						{
							entity = createEntityFromInput(in, out);
							if (NULL == entity)
							{
								out << "Failed to create sub entity for entity" << endl;
								free_file = true;
								break;
							}
							else if (file_ret->addEntity(entity) < RET_OK)
							{
								out << "Failed to add entity to file" << endl;
								free_file = true;
								break;
							}
						}
					}

					if (!free_file)
					{
						// Check if the entity already exists, if so, then delete the newly created one 
						// and just grab the existing one
						temp_file_ref = find_file_by_file(file_ret);
						if (temp_file_ref != NULL)
						{
							delete file_ret;
							file_ret = temp_file_ref;
						}
					}
				}
			}
		}
	}

	if (free_file)
	{
		delete file_ret;
		file_ret = NULL;
	}

	return file_ret;
}

template <class T, class V>
T add_entities_V_to_entity_T(T entity_T, int num_entities_V, istream& in, ostream& out) 
{

}


PEntity createEntityFromInput(istream& in, ostream& out) 
{
	PEntity entity_ret        = NULL;
	PEntity temp_entity_ref   = NULL;
	PEntity entity_sub_entity = NULL;
	PAttr   entity_attr       = NULL;
	PTag    entity_tag        = NULL;
	int     num_values        = 0;
	bool    free_entity       = false;

	// TODO: create a local temp entity first, don't have to allocate one if we don't need to
	//       in the case that the entity already exists
	entity_ret = new Entity();
	if (!entity_ret) 
	{
		out << "Failed to allocate Entity object" << endl;
	}
	else 
	{
		// All entities should have a name (I think) - actually maybe not, too restrictive

		// Getting Attributes
		out << "Enter number of attributes for Entity object" << endl;
		if (!(in >> num_values)) 
		{
			out << "Failed to get valid number of values" << endl;
			free_entity = true;
		}
		else if (num_values < 0) 
		{
			out << "Invalid value for number of values" << endl;
			free_entity = true;
		}
		else {
			for (int i = 0; i < num_values; ++i) 
			{
				// Get entity from user
				entity_attr = createAttributeFromInput(in, out);
				if (NULL == entity_attr) 
				{
					out << "Failed to create attribute for entity" << endl;
					free_entity = true;
					break;
				}

				// Add attribute to entity
				if (entity_ret->addAttribute(entity_attr) < RET_OK) 
				{
					out << "Failed to add attribute to entity" << endl;
					free_entity = true;
					break;
				}
			}

			if (!free_entity) 
			{
				// Getting Tags 
				out << "Enter number of tags for Entity object" << endl;
				if (!(in >> num_values)) 
				{
					out << "Failed to get valid number of tags" << endl;
					free_entity = true;
				}
				else if (num_values < 0) 
				{
					out << "Invalid value for number of tags" << endl;
					free_entity = true;
				}
				else 
				{
					for (int i = 0; i < num_values; i++) 
					{
						// Get tag from user
						entity_tag = createTagFromInput(in, out);
						if (NULL == entity_tag) 
						{
							out << "Failed to create attribute for entity" << endl;
							free_entity = true;
							break;
						}

						// Add tag to entity
						if (entity_ret->addTag(entity_tag) < RET_OK) 
						{
							out << "Failed to add attribute to entity" << endl;
							free_entity = true;
							break;
						}
					}
				}

				if (!free_entity)
				{
					// Get any sub entities
					out << "Enter number of sub entities for entity" << endl;
					if (!(in >> num_values)) 
					{
						out << "Failed to get valid number of tags" << endl;
						free_entity = true;
					}
					else if (num_values < 0) 
					{
						out << "Invalid value for number of tags" << endl;
						free_entity = true;
					}
					else 
					{
						for (int i = 0; i < num_values; i++)
						{
							entity_sub_entity = createEntityFromInput(in, out);
							if (NULL == entity_sub_entity)
							{
								out << "Failed to create sub entity for entity" << endl;
								free_entity = true;
								break;
							}
						}
					}
					
					if (!free_entity)
					{
						// Check if the entity already exists, if so, then delete the newly created one 
						// and just grab the existing one
						temp_entity_ref = find_entity_by_entity(entity_ret);
						if (temp_entity_ref != NULL)
						{
							delete entity_ret;
							entity_ret = temp_entity_ref;
						}
					}
				}
			}
		}
	}

	if (free_entity) 
	{
		delete entity_ret;
		entity_ret = NULL;
	}

	return entity_ret;
}

PTag get_attribute_value_from_input(istream& in, ostream& out) 
{
	PTag attr_val_ret;

	out << "Enter value for attribute: " << flush;
	attr_val_ret = createTagFromInput(in, out);

	return attr_val_ret;
}

PTag get_attribute_name_from_input(istream& in, ostream& out) 
{
	PTag attr_name_ret = NULL;

	out << "Enter name for attribute: " << flush;
	attr_name_ret = createTagFromInput(in, out);

	return attr_name_ret;
}

PAttr create_attr_with_name_from_input(istream& in, ostream& out, PTag name) 
{
	PAttr attr_ret = NULL;

	return attr_ret;
}

PAttr createAttributeFromInput(istream& in, ostream& out) 
{
	PAttr attribute_ret  = NULL;
	Attr  temp_attr;
	PAttr attr_to_free   = NULL;
	PTag  attr_tag       = NULL;
	int   num_values     = 0;
	bool  free_attr      = false;
	bool  free_attr_tag  = false;

	out << "Enter name for attribute: " << endl;
	// TODO: prompt for tag creation appears as well, only want to see prompt for attribute name
	attr_tag = createTagFromInput(in, out);
	if (!attr_tag) 
	{
		out << "Failed to create Tag for Attribute Name member" << endl;
	}
	else if (temp_attr.setName(attr_tag) < RET_OK) 
	{
		out << "Failed to set Attribute Name" << endl;
	}
	else 
	{
		out << "Enter number of tags to add: " << flush;
		num_values = cli_get_int();
		if (num_values < 0) 
		{
			out << "Number of tags cannot be negative" << endl;
		}
		else 
		{
			for (int i = 0; i < num_values; i++) 
			{
				out << "Create Tag for Attribute Value " << i << endl;
				attr_tag = createTagFromInput(in, out);
				if (!attr_tag) 
				{
					out << "Failed to create Tag object for Attribute Value " << i << endl;
					free_attr_tag = true;
					break;
				}
				else if (temp_attr.addVal(attr_tag) < RET_OK) 
				{
					out << "Failed to add Tag object as value to Attribute" << endl;
					free_attr_tag = true;
					break;
				}
			}

			// If the attribute was successfully created then check if the attribute already exists
			if (!free_attr_tag) 
			{
				attribute_ret = find_attr_by_attr(&temp_attr);
				if (attribute_ret == NULL) 
				{
					attribute_ret = new Attr(temp_attr);
					if (attribute_ret == NULL) 
					{
						out << "Failed to allocate Attribute object" << endl;
					}
				}
			}
		}
	}

	if (free_attr_tag) 
	{
		delete attr_tag;
		attr_tag = NULL;
	}

	return attribute_ret;
}

PTag createTagFromInput(istream& in, ostream& out) 
{
	PTag   tag_ret            = NULL;
	Tag    temp_tag;
	string tag_value          = "";
	bool   tag_exists_already = false;

	out << "Enter value for tag: " << flush;
	tag_value = cli_get_str();
	temp_tag.setName(tag_value);

	tag_ret = find_tag_by_tag(&temp_tag);

	if (tag_ret == NULL) 
	{
		tag_ret = new Tag(temp_tag);
		if (tag_ret == NULL) 
		{
			out << "Failed to allocate Tag object" << endl;
		}
	}


	return tag_ret;
}

template <typename T>
void delete_tag(PTag tag, vector<PTag>& tags) 
{
	typename vector<PTag>::iterator it = get_entity_iterator_by_id<T>(tag->getId(), ENTITY_TYPE_TAG);

	if (it != tags.end()) 
	{
		tags.erase(it);
		delete tag;
	}
}

template <typename T>
void delete_generic_entity(T entity, ENTITY_TYPE_T entity_type) 
{
	vector<T> entities = get_entities<T>(entity_type);
	typename vector<T>::iterator it = get_entity_iterator_by_id<vector<T>::iterator>(entity->getId(), entity_type);

	if (it != entities.end()) 
	{
		entities.erase(it);
		delete entity;
	}
}

#if 0

int initFile(File* userFile) {
	int   ret          = RET_OK;
	PAttr filepathAttr = NULL;
	char* filepathName = NULL;
	char* filepathVal  = NULL;

	puts("Enter filepath: ");
	if ((filepathVal = createStrFromUserInput()) == NULL) {
		ret = RET_FAIL;
		puts("Failed to create string from user input");
	}
	/* Allocate filepath attribute object */
	else if (NULL == (filepathAttr = AttrCreateDefault())) {
		ret = ALLOC_FAIL;
		puts("Failed to allocate space for attribute");
	}
	else {
		AttrSetName(filepathAttr, AttrKeyNames[FILEPATH]);
		AttrAppendVal(filepathAttr, filepathVal);
		FileAppendAttribute(userFile, filepathAttr);
	}

	return ret;
}

int addEntity(File* userFile) {
	int     ret = RET_OK;
	PEntity entity = NULL;
	char* entityName = NULL;

	puts("Enter Entity Name: ");
	if ((entityName = createStrFromUserInput()) == NULL) {
		ret = RET_FAIL;
		puts("Failed to create string from user input");
	}
	else if (NULL == (entity = EntityCreateDefault())) {
		ret = ALLOC_FAIL;
		puts("Failed to allocate space for entity");
	}
	else if (EntitySetName(entity, entityName) < RET_OK) {
		ret = RET_FAIL;
		puts("Failed to set name for entity");
	}
	else {
		// Get tags

		// Get attributes

		// Get sub entities
	}

	return ret;
}

int addAttribute(File* userFile) {
	int    ret = RET_OK;
	char   userInput[BUF_SIZE] = "";
	PAttr  attribute = NULL;
	char* attributeName = NULL;
	void* attributeVal = NULL;
	int    numAttrVals = -1;
	int    i = 0;


	puts("Enter Attribute Name: ");
	if ((attributeName = createStrFromUserInput()) == NULL) {
		ret = RET_FAIL;
		puts("Failed to create string from user input");
	}
	else if (NULL == (attribute = AttrCreateDefault())) {
		ret = ALLOC_FAIL;
		puts("Failed to allocate space for attribute");
	}
	else if (AttrSetName(attribute, attributeName) < RET_OK) {
		ret = RET_FAIL;
		puts("Failed to set name for attribute object");
	}
	else {
		/* Determine number of values the user wants for the attribute */
		puts("Enter Number of Values: ");
		if (getUserInt(userInput, sizeof(userInput), &numAttrVals) < RET_OK) {
			ret = RET_FAIL;
			puts("Failed to get valid number from user");
		}
		else if (numAttrVals < 0) {
			ret = RET_FAIL;
			puts("Number of values less than zero");
		}
		else {
			for (i = 0; i < numAttrVals; i++) {
				/* Get user input */
				printf("Enter Attribute Value [%d]: ", i);
				if ((attributeVal = createStrFromUserInput()) == NULL) {
					ret = RET_FAIL;
					puts("Failed to get string from user input");
				}
				/* Copy user input over to attribute object */
				else {
					AttrAppendVal(attribute, attributeVal);
				}
			}

			if (RET_OK == ret) {
				FileAppendAttribute(userFile, attribute);
			}
		}
	}

	return ret;
}

int addTag(File* userFile) {
	int   ret = RET_OK;
	char  userInput[BUF_SIZE] = "";
	PTag  userTag = NULL;
	char* tagName = NULL;

	if (NULL == userFile) {
		ret = RET_FAIL;
	}
	else {
		puts("Enter Tag value:");
		if ((tagName = createStrFromUserInput()) == NULL) {
			ret = RET_FAIL;
			puts("Failed to create string from user input");
		}
#if 0
		if (getUserStr(userInput, sizeof(userInput)) == NULL) {
			ret = RET_FAIL;
			puts("Failed to get user input");
		}
#endif
		else if ((userTag = FileCreateDefault()) == NULL) {
			ret = RET_FAIL;
			puts("Failed to allocate memory for Tag object");
		}
#if 0
		else if ((tagName = calloc(STR_LEN_PLUS_NULL_T(userInput), sizeof(char))) == NULL) {
			ret = RET_FAIL;
			puts("Failed to allocate memory for Tag string");
		}
#endif
		else {
			//strncpy_s(tagName, STR_LEN_PLUS_NULL_T(userInput), userInput, STR_LEN_PLUS_NULL_T(userInput));
			TagSetName(userTag, tagName);
			FileAppendTag(userFile, userTag);
			//GArrayAppendElement(&userFile->tags, userTag);
		}
	}

	return ret;
}
#endif
#if 0
int printFileDetails(File* userFile) {
	int   i;
	int   q;
	int   ret = RET_OK;
	Attr* currentAttr = NULL;

	if (NULL == userFile) {
		ret = RET_FAIL;
	}
	else {
		// Iterate through attributes
		if (NULL != userFile->attributes.data) {
			puts("Attributes:");

			for (i = 0; i < userFile->attributes.dataSize; i++) {
				currentAttr = *(userFile->attributes.data + i);
				if (NULL != currentAttr) {
					if (NULL != currentAttr->values.data) {
						if (1 == currentAttr->values.dataSize) {
							printf("[%s] : \"%s\"\n",
								currentAttr->name,
								(char*)*(currentAttr->values.data)
							);
						}
						else if (currentAttr->values.dataSize > 1) {
							printf("[%s] : {\n", currentAttr->name);
							for (q = 0; q < currentAttr->values.dataSize; q++) {
								printf("  \"%s\"", (char*)*(currentAttr->values.data + q));
								if (i < (userFile->attributes.dataSize - 1)) {
									printf(",");
								}
								printf("\n");
							}
							puts("}");
						}
					}
				}
			}
		}

		// Iterate through entities

		// Iterate through tags
	}
}
#endif
#endif