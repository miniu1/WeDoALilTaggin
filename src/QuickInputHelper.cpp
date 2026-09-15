#include "QuickInputHelper.h"

#include "Models/IModelProvider.h"
#include "Tag.h"

namespace {

const char kDisplayNameValueSeparator[] = " : ";
const char kDisplayValueListSeparator[] = ", ";

} /* anonymous namespace */

namespace QuickInputHelper
{

std::vector<std::string> AttrValueNames(PAttr pAttr)
{
	std::vector<std::string> names;
	if (NULL == pAttr)
	{
	}
	else
	{
		const std::vector<PTag>& rVals = pAttr->getVals();
		for (size_t i = 0; i < rVals.size(); ++i)
		{
			if (NULL != rVals[i])
			{
				names.push_back(rVals[i]->getName());
			}
		}
	}
	return names;
}

std::string FormatAttrDisplay(PAttr pAttr)
{
	std::string sDisplay;
	if (NULL == pAttr || NULL == pAttr->getName())
	{
	}
	else
	{
		sDisplay = pAttr->getName()->getName();
		sDisplay += kDisplayNameValueSeparator;
		const std::vector<PTag>& rVals = pAttr->getVals();
		for (size_t i = 0; i < rVals.size(); ++i)
		{
			if (NULL != rVals.at(i))
			{
				sDisplay += rVals.at(i)->getName();
			}
			if (i + 1 < rVals.size())
			{
				sDisplay += kDisplayValueListSeparator;
			}
		}
	}
	return sDisplay;
}

bool AttrMatchesQuickInput(PAttr pAttr, const AttributeQuickInput& rInput)
{
	bool bMatch = false;
	if (NULL == pAttr || NULL == pAttr->getName())
	{
	}
	else if (!AttributeQuickInputParse::IsComplete(rInput))
	{
	}
	else
	{
		bMatch = AttributeQuickInputParse::Matches(
			rInput,
			pAttr->getName()->getName(),
			AttrValueNames(pAttr));
	}
	return bMatch;
}

PAttr ResolveAttributeByQuickInput(
	IModelProvider*            pModels,
	const AttributeQuickInput& rInput)
{
	PAttr pFound = NULL;
	if (NULL == pModels)
	{
	}
	else if (!AttributeQuickInputParse::IsComplete(rInput))
	{
	}
	else
	{
		const std::vector<PAttr>& rAttrs = pModels->Tags().AllAttributes();
		for (size_t i = 0; i < rAttrs.size(); ++i)
		{
			const PAttr pAttr = rAttrs.at(i);
			if (AttrMatchesQuickInput(pAttr, rInput))
			{
				pFound = pAttr;
				break;
			}
		}
	}
	return pFound;
}

PAttr ResolveAttributeByQuickInput(
	IModelProvider*    pModels,
	const std::string& sInput)
{
	PAttr pFound = NULL;
	if (NULL == pModels)
	{
	}
	else
	{
		const std::string sTrimmed = AttributeQuickInputParse::Trim(sInput);
		const std::vector<PAttr>& rAttrs = pModels->Tags().AllAttributes();
		for (size_t i = 0; i < rAttrs.size(); ++i)
		{
			const PAttr pAttr = rAttrs.at(i);
			if (NULL != pAttr && FormatAttrDisplay(pAttr) == sTrimmed)
			{
				pFound = pAttr;
				break;
			}
		}

		if (NULL == pFound)
		{
			AttributeQuickInput parsed;
			if (AttributeQuickInputParse::Parse(sTrimmed, parsed))
			{
				pFound = ResolveAttributeByQuickInput(pModels, parsed);
			}
		}
	}
	return pFound;
}

} /* namespace QuickInputHelper */
