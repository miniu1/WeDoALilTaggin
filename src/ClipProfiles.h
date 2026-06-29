#ifndef CLIP_PROFILES_H
#define CLIP_PROFILES_H

#include <string>

struct ClipInterrogationProfile
{
	std::string sProfileName;
	std::string sDescription;
	float       fPrototypeFloor;
	float       fRelativeMargin;
	float       fAmbiguitySpread;
	bool        bLoaded;

	ClipInterrogationProfile()
		: fPrototypeFloor(0.72f)
		, fRelativeMargin(0.08f)
		, fAmbiguitySpread(0.05f)
		, bLoaded(false)
	{
	}
};

/* Resolve filter cutoffs from scripts/taggin_clip/profiles.json for the given model. */
ClipInterrogationProfile ResolveClipProfile(
	const std::string& sScriptsDir,
	const std::string& sModelName);

std::string ClipProfilesFilePath(const std::string& sScriptsDir);

#endif
