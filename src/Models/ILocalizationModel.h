#ifndef I_LOCALIZATION_MODEL_H
#define I_LOCALIZATION_MODEL_H

#include "Localization.h"

/* ========================================================================= */
/* ============================ ILocalizationModel ======================= */
/* ========================================================================= */
/* Abstract view-model contract for UI string translation and language
   selection. Forms and view controllers obtain localization through
   IModelProvider rather than calling the Localization singleton directly. */
/* ========================================================================= */
class ILocalizationModel
{
public:
	virtual ~ILocalizationModel() {}

	virtual wxString GetString(STRING_ID kStringId) const = 0;

	/* Builtin English default, independent of CurrentLanguage(). */
	virtual wxString GetDefaultString(STRING_ID kStringId) const = 0;

	/* Translation for a STRING_ID key name (e.g. "STR_MEDIA_KIND_AUDIO");
	   returns sKey unchanged when the key is unknown. */
	virtual wxString GetStringByKey(const wxString& sKey) const = 0;

	virtual Language CurrentLanguage() const = 0;
	virtual void     SetLanguage(Language lang) = 0;
	virtual void     Save() = 0;

	virtual std::vector<Language> AvailableLanguages() const = 0;
	virtual wxString              LanguageDisplayName(Language lang) const = 0;

	virtual LanguageListenerId AddLanguageChangedListener(LanguageChangedListener fn) = 0;
	virtual void               RemoveLanguageChangedListener(LanguageListenerId id) = 0;
};

#endif
