#include "AttributeQuickInput.h"

namespace AttributeQuickInputParse
{

namespace {

void SplitValues(const std::string& sValueList, std::vector<std::string>& rValues)
{
	rValues.clear();

	size_t unStart = 0;
	while (unStart <= sValueList.size())
	{
		const size_t unComma = sValueList.find(kValueListSeparator, unStart);
		const bool bLast = (std::string::npos == unComma);
		const std::string sPart = bLast
			? sValueList.substr(unStart)
			: sValueList.substr(unStart, unComma - unStart);
		const std::string sTrimmed = Trim(sPart);
		if (!sTrimmed.empty())
		{
			rValues.push_back(sTrimmed);
		}
		if (bLast)
		{
			break;
		}
		unStart = unComma + 1;
	}
}

} /* anonymous namespace */

std::string Trim(const std::string& sIn)
{
	static const char kWhitespace[] = " \t\r\n";

	std::string sOut;
	const size_t unBegin = sIn.find_first_not_of(kWhitespace);
	if (std::string::npos == unBegin)
	{
	}
	else
	{
		const size_t unEnd = sIn.find_last_not_of(kWhitespace);
		sOut = sIn.substr(unBegin, unEnd - unBegin + 1);
	}
	return sOut;
}

bool Parse(const std::string& sInput, AttributeQuickInput& rOut)
{
	bool bOk = false;
	rOut.sName.clear();
	rOut.values.clear();

	const std::string sTrimmed = Trim(sInput);
	if (sTrimmed.empty())
	{
	}
	else
	{
		const size_t unColon = sTrimmed.find(kNameValueSeparator);
		if (std::string::npos == unColon)
		{
			rOut.sName = sTrimmed;
		}
		else
		{
			rOut.sName = Trim(sTrimmed.substr(0, unColon));
			SplitValues(sTrimmed.substr(unColon + 1), rOut.values);
		}
		bOk = !rOut.sName.empty();
	}

	return bOk;
}

bool IsComplete(const AttributeQuickInput& rInput)
{
	return !rInput.sName.empty() && !rInput.values.empty();
}

bool HasNameWithoutValues(const AttributeQuickInput& rInput)
{
	return !rInput.sName.empty() && rInput.values.empty();
}

bool Matches(
	const AttributeQuickInput&      rInput,
	const std::string&              sName,
	const std::vector<std::string>& rValues)
{
	bool bMatch = false;

	if (rInput.sName != sName)
	{
	}
	else if (rInput.values.size() != rValues.size())
	{
	}
	else
	{
		bMatch = true;
		for (size_t i = 0; i < rValues.size(); ++i)
		{
			if (rInput.values[i] != rValues[i])
			{
				bMatch = false;
				break;
			}
		}
	}

	return bMatch;
}

} /* namespace AttributeQuickInputParse */
