#include "LocalizationModel.h"

ILocalizationModel& LocalizationModel::Default()
{
	static LocalizationModel s_default;
	return s_default;
}

wxString LocalizationModel::GetString(STRING_ID kStringId) const
{
	return Localization::instance().GetString(kStringId);
}

wxString LocalizationModel::GetDefaultString(STRING_ID kStringId) const
{
	return Localization::instance().GetDefaultString(kStringId);
}

wxString LocalizationModel::GetStringByKey(const wxString& sKey) const
{
	return Localization::instance().GetStringByKey(sKey);
}

Language LocalizationModel::CurrentLanguage() const
{
	return Localization::instance().CurrentLanguage();
}

void LocalizationModel::SetLanguage(Language lang)
{
	Localization::instance().SetLanguage(lang);
}

void LocalizationModel::Save()
{
	Localization::instance().Save();
}

std::vector<Language> LocalizationModel::AvailableLanguages() const
{
	return Localization::instance().AvailableLanguages();
}

wxString LocalizationModel::LanguageDisplayName(Language lang) const
{
	return Localization::instance().LanguageDisplayName(lang);
}

LanguageListenerId LocalizationModel::AddLanguageChangedListener(LanguageChangedListener fn)
{
	return Localization::instance().AddLanguageChangedListener(std::move(fn));
}

void LocalizationModel::RemoveLanguageChangedListener(LanguageListenerId id)
{
	Localization::instance().RemoveLanguageChangedListener(id);
}
