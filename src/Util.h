#pragma once

#include "Top.h"

#include <string>

class HasVector {
private:
	HasVector() = delete;

public:
	int removeElement();
};

/* Join path segments with the platform delimiter (see PATH_DELIMITOR in Top.h). */
std::string JoinPath(const std::string& a, const std::string& b);

/* Directory containing sFilePath, or empty if none. */
std::string ParentDirectoryOfFile(const std::string& sFilePath);
