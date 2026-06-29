#include "Util.h"

#include <string>

std::string JoinPath(const std::string& a, const std::string& b)
{
	if (a.empty())
	{
		return b;
	}
	const char c = a[a.size() - 1];
	if (c == '\\' || c == '/')
	{
		return a + b;
	}
	return a + PATH_DELIMITOR + b;
}

std::string ParentDirectoryOfFile(const std::string& sFilePath)
{
	const size_t nSlash = sFilePath.find_last_of("\\/");
	if (std::string::npos == nSlash)
	{
		return std::string();
	}
	return sFilePath.substr(0, nSlash);
}

template <class T>
int addElementToVector(T element) {
	int ret { RET_OK };

	if (nullptr == element) {
		ret = RET_BAD_PARAM;
	}
	else {

	}

	return ret;
}
