#ifndef LOCALIZATION_MODEL_H
#define LOCALIZATION_MODEL_H

#include "ILocalizationModel.h"

/* ========================================================================= */
/* ============================ LocalizationModel ========================== */
/* ========================================================================= */
/* Thin adapter over the Localization singleton. ModelProvider owns one
   instance; Default() supplies the same adapter when no provider is wired. */
/* ========================================================================= */
class LocalizationModel : public ILocalizationModel
{
public:
	static ILocalizationModel& Default();

	wxString GetString(STRING_ID kStringId) const override;
	wxString GetDefaultString(STRING_ID kStringId) const override;
	wxString GetStringByKey(const wxString& sKey) const override;

	Language CurrentLanguage() const override;
	void     SetLanguage(Language lang) override;
	void     Save() override;

	std::vector<Language> AvailableLanguages() const override;
	wxString              LanguageDisplayName(Language lang) const override;

	LanguageListenerId AddLanguageChangedListener(LanguageChangedListener fn) override;
	void               RemoveLanguageChangedListener(LanguageListenerId id) override;
};

#endif
