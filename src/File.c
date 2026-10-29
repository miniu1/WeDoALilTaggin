#include "File.h"

#ifdef PURE_C
PFile FileCreateDefault(void) {
	PFile fileRet = NULL;

	fileRet = FileCreate(GEN_ARRAY_MIN_BUF_SIZE);

	return fileRet;
}

// bufSizes applies to all internal buffers
PFile FileCreate(size_t bufSizes) {
	PFile fileRet = NULL;

	fileRet = calloc(1, sizeof(File));
	if (NULL == fileRet) {
		fileRet = NULL;
	}
	else {
		if (GArrayInit(&(fileRet->tags), bufSizes) < RET_OK) {
			FileFree(fileRet);
			fileRet = NULL;
		}
		else if (GArrayInit(&(fileRet->attributes), bufSizes) < RET_OK) {
			FileFree(fileRet);
			fileRet = NULL;
		}
		else if (GArrayInit(&(fileRet->entities), bufSizes) < RET_OK) {
			FileFree(fileRet);
			fileRet = NULL;
		}
		
	}

	return fileRet;
}

int FileAppendEntity(PFile file, PEntity entity) {
	int ret = RET_OK;

	if (NULL == file) {
		ret = RET_FAIL;
	}
	else {
		GArrayAppendElement(&(file->entities), entity);
	}

	return ret;
}

int FileAppendAttribute(PFile file, PAttr attr) {
	int ret = RET_OK;

	if (NULL == file) {
		ret = RET_FAIL;
	}
	else {
		GArrayAppendElement(&(file->attributes), attr);
	}

	return ret;
}

int FileAppendTag(PFile file, PTag tag) {
	int ret = RET_OK;

	if (NULL == file) {
		ret = RET_FAIL;
	}
	else {
		GArrayAppendElement(&(file->tags), tag);
	}

	return ret;
}

int FilePrintDetails(PFile file) {
	int ret           = RET_OK;
	int i;
	int q;
	PAttr currentAttr = NULL;

	if (NULL == file) {
		ret = RET_FAIL;
	}
	else {
		// Iterate through attributes
		if (NULL != file->attributes.data) {
			puts("Attributes:");

			for (i = 0; i < file->attributes.dataSize; i++) {
				currentAttr = *(file->attributes.data + i);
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
								if (i < (file->attributes.dataSize - 1)) {
									printf(",");
								}
								printf("\n");
							}
							puts("}");
						}
					}
				}
			}

			printf("\n\n");
		}

		/* Iterate through all tags */
		if (NULL != file->tags.data) {
			printf("%s", "Tags: {");
			for (i = 0; i < (file->tags.dataSize); i++) {
				printf("\n  \"");
				TagPrintDetails(file->tags.data[i]);
				printf("\"");
				if (i != (file->tags.dataSize) - 1) {
					printf(",");
				}
			}
			printf("}\n");
		}
	}

	return ret;
}

int FileFree(PFile file) {
	int ret = RET_OK;

	if (NULL == file) {
		ret = RET_FAIL;
	}
	else {

		GArrayFree(&(file->tags));
		GArrayFree(&(file->attributes));
		GArrayFree(&(file->entities));

		free(file);
	}

	return ret;
}

#elif defined(CPP)

using namespace std;

File::File()
	: m_eMediaKind(EMediaKind::Unknown)
{

}

File::File(const int nFileId, const unsigned char* pszFilePath) :
	  UniqueGenericEntity(nFileId)
	, m_sFilePath((const char*) pszFilePath) // HELP, INSPECT ME
	, m_eMediaKind(MediaFileType::ClassifyMediaPath(m_sFilePath))
{

}

File::File(const File& file) 
	: m_eMediaKind(EMediaKind::Unknown)
{

}

File::~File() 
{

}

int File::addEntity(const PEntity pEntity) 
{
	int nRet = RET_OK;

	if (nullptr == pEntity) 
	{
		nRet = RET_BAD_PARAM;
	}
	else 
	{
		entities.push_back(pEntity);
	}

	return nRet;
}

const std::vector<PEntity>& File::getEntities(void) const 
{
	return entities;
}

int File::removeEntity(const PEntity entityToRemove) 
{
	int ret = RET_OK;

	if (NULL == entityToRemove) 
	{
		ret = RET_BAD_PARAM;
	}
	else 
	{
		for (auto it = entities.begin(); it != entities.end(); ++it) 
		{
			if (entityToRemove == *it) 
			{
				entities.erase(it); // "it" is now invalidated, time to break;
				break;
			}
		}
	}

	return ret;
}

int File::addAttribute(PAttr attribute) 
{
	int ret = RET_OK;

	if (NULL == attribute) 
	{
		ret = RET_BAD_PARAM;
	}
	else 
	{
		attributes.push_back(attribute);
	}

	return ret;
}

const std::vector<PAttr>& File::getAttributes(void) const 
{
	return attributes;
}

int File::removeAttribute(const PAttr attributeToRemove) 
{
	int nRet = RET_OK;

	if (NULL == attributeToRemove) 
	{
		nRet = RET_BAD_PARAM;
	}
	else {
		for (auto it = attributes.begin(); it != attributes.end(); it++) 
		{
			if (attributeToRemove == *it) 
			{
				attributes.erase(it); // "it" is now invalidated, time to break;
				break;
			}
		}
	}

	return nRet;
}

PAttr File::getAttribute(const std::string attrName) const
{
	PAttr attrRet = NULL;

	const vector<PAttr>& fileAttributes = getAttributes();
	for (auto it = fileAttributes.cbegin(); it != fileAttributes.cend(); it++)
	{
		if ((*(*it)->getName()) == attrName)
		{
			attrRet = (*it);
			break;
		}
	}

	return attrRet;
}

string File::getAttributeValueStdString(const string attrName) const
{
	string ret;
	PAttr pAttribute = NULL;
	PTag pAttrValAsTag = NULL;

	pAttribute = getAttribute(attrName);
	if (NULL != pAttribute)
	{
		pAttrValAsTag = pAttribute->getVals().front();
		if (NULL != pAttrValAsTag)
		{
			ret = pAttrValAsTag->getName();
		}
	}

	return ret;
}

int File::addTag(const PTag pTag) 
{
	int nRet = RET_OK;

	if (NULL == pTag)
	{
		nRet = RET_BAD_PARAM;
	}
	else 
	{
		tags.push_back(pTag);
	}

	return nRet;
}

const std::vector<PTag>& File::getTags(void) const 
{
	return tags;
}

int File::removeTag(const PTag tagToRemove) 
{
	int ret { RET_OK };

	if (nullptr == tagToRemove) 
	{
		ret = RET_BAD_PARAM;
	}
	else {
		for (auto it { tags.begin() }; it != tags.end(); ++it) 
		{
			if (tagToRemove == *it) 
			{
				tags.erase(it); // "it" is now invalidated, time to break;
				break;
			}
		}
	}

	return ret;
}

std::ostream& File::print(std::ostream& out) const 
{
	out << "File {\n";
	out << "\t";
	UniqueGenericEntity::print(out);
	out << "\n";

	// Print tags
	for (auto it = tags.cbegin(); it != tags.cend(); it++)
	{
		out << "\t" << *it << "\n";
	}

	// Print attributes
	for (auto it = attributes.cbegin(); it != attributes.cend(); it++) 
	{
		out << "\t" << *it << "\n";
	}

	// Print entities
	for (auto it = entities.cbegin(); it != entities.cend(); it++)
	{
		out << "\t" << *it << "\n";
	}
	
	out << "}";

	return out;
}

ostream& operator<<(ostream& out, RFile file) 
{
	return file.print(out);
}

ostream& operator<<(ostream& out, PFile file)
{
	return file->print(out);
}

bool operator==(const RFile file, const RFile other)
{
	bool is_equal = true;

	if (file.getTags().size() != other.getTags().size())
	{
		is_equal = false;
	}
	else if (file.getAttributes().size() != other.getAttributes().size())
	{
		is_equal = false;
	}
	else if (file.getEntities().size() != other.getEntities().size())
	{
		is_equal = false;
	}
	else
	{
		// Compare tags
		for (int i = 0; i < file.getTags().size(); i++)
		{
			if (file.getTags().at(i) != other.getTags().at(i))
			{
				is_equal = false;
			}
		}

		// Compare attributes
		for (int i = 0; i < file.getAttributes().size(); i++)
		{
			if (file.getAttributes().at(i) != other.getAttributes().at(i))
			{
				is_equal = false;
			}
		}

		// Compare sub entities
		for (int i = 0; i < file.getEntities().size(); i++)
		{
			if (file.getEntities().at(i) != other.getEntities().at(i))
			{
				is_equal = false;
			}
		}
	}

	return is_equal;
}

bool operator!=(const RFile entity, const RFile other)
{
	return !(entity == other);
}

std::string File::GetFilePath() const
{
	/* Primary path: member set for UI-added and DB-loaded files. */
	if (!m_sFilePath.empty())
	{
		return m_sFilePath;
	}
	/* Legacy: console Taggin and older code that only set a "filepath" attr. */
	return getAttributeValueStdString("filepath");
}

void File::SetFilePath(const std::string& sPath)
{
	m_sFilePath  = sPath;
	m_eMediaKind = MediaFileType::ClassifyMediaPath(m_sFilePath);
}

EMediaKind File::GetMediaKind() const
{
	EMediaKind eKind = m_eMediaKind;
	/* Legacy files carry the path only in a "filepath" attribute. */
	if (m_sFilePath.empty())
	{
		eKind = MediaFileType::ClassifyMediaPath(GetFilePath());
	}
	return eKind;
}

std::string File::GetBaseName() const
{
	const std::string sFilePath = GetFilePath();
	const size_t      nSlash    = sFilePath.rfind(PATH_DELIMITOR);
	if (std::string::npos == nSlash)
	{
		return sFilePath;
	}
	return sFilePath.substr(nSlash + 1);
}

std::string File::GetFileName() const
{
	const std::string sBase = GetBaseName();
	const size_t      nDot  = sBase.rfind('.');
	/* Treat a leading dot as "this file has no extension" (e.g. .gitignore)
	   so we don't return an empty string for those. */
	if (std::string::npos == nDot || 0 == nDot)
	{
		return sBase;
	}
	return sBase.substr(0, nDot);
}

bool File::operator==(const File& pOtherFile) const
{
	return (m_sFilePath == pOtherFile.m_sFilePath) && (tags == pOtherFile.tags) && 
		(attributes == pOtherFile.attributes) && (entities == pOtherFile.entities);
}

#endif
