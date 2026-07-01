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

std::string FormatCsvField(const std::string& sValue)
{
	bool bNeedsQuotes = false;
	for (size_t i = 0; i < sValue.size(); ++i)
	{
		const char c = sValue[i];
		if (',' == c || '"' == c || '\r' == c || '\n' == c)
		{
			bNeedsQuotes = true;
			break;
		}
	}

	if (!bNeedsQuotes)
	{
		return sValue;
	}

	std::string sQuoted;
	sQuoted.reserve(sValue.size() + 2);
	sQuoted += '"';
	for (size_t i = 0; i < sValue.size(); ++i)
	{
		if ('"' == sValue[i])
		{
			sQuoted += "\"\"";
		}
		else
		{
			sQuoted += sValue[i];
		}
	}
	sQuoted += '"';
	return sQuoted;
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
