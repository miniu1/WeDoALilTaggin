#ifndef TAG_STORE_PATH_H
#define TAG_STORE_PATH_H

#include <string>

#define TAG_STORE_DEFAULT_FILENAME "Tags.db"
#define TAG_STORE_PATH_ENV_VAR     "WEDOALILTAGGIN_TAGS_DB"

/*
  Resolves the catalog SQLite path.

  Order:
    1. pszOverride when non-empty
    2. pszEnvironmentValue when non-empty (pass getenv(TAG_STORE_PATH_ENV_VAR))
    3. TAG_STORE_DEFAULT_FILENAME in the current working directory, if that file exists
    4. TAG_STORE_DEFAULT_FILENAME under pszExecutableDirectory, if that file exists
    5. TAG_STORE_DEFAULT_FILENAME (cwd-relative; created on first write)
*/
std::string ResolveTagStoreDatabasePath(
	const char* pszOverride,
	const char* pszExecutableDirectory,
	const char* pszEnvironmentValue);

#endif
