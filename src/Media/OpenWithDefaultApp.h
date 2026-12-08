#ifndef OPEN_WITH_DEFAULT_APP_H
#define OPEN_WITH_DEFAULT_APP_H

#include <string>

/* ========================================================================= */
/* =========================== OpenWithDefaultApp ========================== */
/* ========================================================================= */
/* Launch a catalog path with the OS default handler (Explorer "Open"). On
   Windows this is ShellExecuteW with the "open" verb. Fail soft: returns
   false when the path is empty or the shell call fails. No wxWidgets. */
/* ========================================================================= */
namespace OpenWithDefaultApp
{

bool Open(const std::string& sUtf8Path);

} /* namespace OpenWithDefaultApp */

#endif
