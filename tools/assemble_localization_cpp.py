#!/usr/bin/env python3
"""Assemble refactored Localization.cpp."""

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TABLE = (ROOT / "tools" / "kStringTable.txt").read_text(encoding="utf-8")
OLD = (ROOT / "src" / "Localization.cpp").read_text(encoding="utf-8")

idx = OLD.find("Localization& Localization::instance()")
if idx < 0:
    raise SystemExit("Could not find instance() marker")
rest = OLD[idx:]

rest = re.sub(
    r"void Localization::EnsureTranslationsLoaded\(Language lang\)\s*\{.*?\n\}",
    """void Localization::EnsureTranslationsLoaded(Language lang)
{
\tif (m_Translations.find(lang) != m_Translations.end())
\t{
\t\treturn;
\t}

\tm_Translations[lang] = LoadTranslationFile(LanguageToFileName(lang));
}""",
    rest,
    count=1,
    flags=re.DOTALL,
)

rest = re.sub(
    r"std::map<STRING_ID, wxString> Localization::LoadTranslationFile\(const wxString& sFilePath\)\s*\{.*?\n\}",
    """std::map<STRING_ID, wxString> Localization::LoadTranslationFile(const wxString& sFilePath)
{
\tstd::map<STRING_ID, wxString> translations = BuildBuiltinEnglish();
\tOverlayTranslationFile(translations, sFilePath);
\treturn translations;
}""",
    rest,
    count=1,
    flags=re.DOTALL,
)

HEADER = '''#include "Localization.h"

#include <wx/fileconf.h>
#include <wx/log.h>
#include <wx/xml/xml.h>

namespace {

const wxChar* const LOCALIZATION_CONFIG_PATH  = wxT("settings.ini");
const wxChar* const LOCALIZATION_CONFIG_GROUP = wxT("localization");
const wxChar* const LOCALIZATION_CONFIG_KEY   = wxT("language");

struct StringEntry
{
\tSTRING_ID     id;
\tconst wxChar* key;
\tconst wxChar* english;
};

'''

HELPERS = '''
std::map<STRING_ID, wxString> BuildBuiltinEnglish()
{
\tstd::map<STRING_ID, wxString> translations;
\tfor (const StringEntry& entry : kStringTable)
\t{
\t\ttranslations[entry.id] = entry.english;
\t}
\treturn translations;
}

std::map<wxString, STRING_ID> BuildKeyLookup()
{
\tstd::map<wxString, STRING_ID> lookup;
\tfor (const StringEntry& entry : kStringTable)
\t{
\t\tlookup[entry.key] = entry.id;
\t}
\treturn lookup;
}

wxString UnescapeTranslationValue(const wxString& sRaw)
{
\twxString out;
\tout.reserve(sRaw.length());
\tfor (size_t i = 0; i < sRaw.length(); ++i)
\t{
\t\tif (sRaw[i] == wxT('\\\\') && i + 1 < sRaw.length())
\t\t{
\t\t\tconst wxChar next = sRaw[i + 1];
\t\t\tif (next == wxT('n'))
\t\t\t{
\t\t\t\tout += wxT('\\n');
\t\t\t\t++i;
\t\t\t}
\t\t\telse if (next == wxT('t'))
\t\t\t{
\t\t\t\tout += wxT('\\t');
\t\t\t\t++i;
\t\t\t}
\t\t\telse if (next == wxT('\\\\'))
\t\t\t{
\t\t\t\tout += wxT('\\\\');
\t\t\t\t++i;
\t\t\t}
\t\t\telse
\t\t\t{
\t\t\t\tout += sRaw[i];
\t\t\t}
\t\t}
\t\telse
\t\t{
\t\t\tout += sRaw[i];
\t\t}
\t}
\treturn out;
}

void OverlayTranslationFile(std::map<STRING_ID, wxString>& translations, const wxString& sFilePath)
{
\tif (!wxFileExists(sFilePath))
\t{
\t\twxLogWarning(wxT("Localization: translation file not found: %s"), sFilePath.c_str());
\t\treturn;
\t}

\twxXmlDocument doc;
\tif (!doc.Load(sFilePath))
\t{
\t\twxLogWarning(wxT("Localization: failed to parse translation file: %s"), sFilePath.c_str());
\t\treturn;
\t}

\twxXmlNode* pRoot = doc.GetRoot();
\tif ((NULL == pRoot) || (pRoot->GetName() != wxT("translations")))
\t{
\t\twxLogWarning(wxT("Localization: invalid root in translation file: %s"), sFilePath.c_str());
\t\treturn;
\t}

\tstatic const std::map<wxString, STRING_ID> keyLookup = BuildKeyLookup();

\tfor (wxXmlNode* pChild = pRoot->GetChildren(); NULL != pChild; pChild = pChild->GetNext())
\t{
\t\tif (pChild->GetName() != wxT("string"))
\t\t{
\t\t\tcontinue;
\t\t}

\t\tconst wxString sKey = pChild->GetAttribute(wxT("key"));
\t\tconst std::map<wxString, STRING_ID>::const_iterator keyIt = keyLookup.find(sKey);
\t\tif (keyIt == keyLookup.end())
\t\t{
\t\t\twxLogWarning(
\t\t\t\twxT("Localization: unknown string key in %s: %s"),
\t\t\t\tsFilePath.c_str(),
\t\t\t\tsKey.c_str());
\t\t\tcontinue;
\t\t}

\t\ttranslations[keyIt->second] = UnescapeTranslationValue(pChild->GetNodeContent());
\t}
}

wxString LanguageToFileName(Language lang)
{
\tswitch (lang)
\t{
\tcase Language::English:
\t\treturn wxT("lang/English.xml");
\tcase Language::Korean:
\t\treturn wxT("lang/Korean.xml");
\t}
\treturn wxT("lang/English.xml");
}

} /* anonymous namespace */

'''

OUT = HEADER + TABLE + HELPERS + rest
(ROOT / "src" / "Localization.cpp").write_text(OUT, encoding="utf-8", newline="\n")
print(f"Wrote Localization.cpp ({len(OUT.splitlines())} lines)")
