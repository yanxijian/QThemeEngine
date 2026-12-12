#ifndef __QTHEME_LOGGING_H__
#define __QTHEME_LOGGING_H__

// Phase 3 logging categories. Hosts can now filter theme-engine diagnostics
// instead of listening to every qWarning:
//   qte.pack  — pack registration / materialization failures
//   qte.style — style-facing token problems (missing required colors)
// Categories are separate from Engine::lastError(): the Error enum stays the
// programmatic failure signal; these lines are diagnostics only.

#include <QLoggingCategory>
#include <qtheme/qtheme_export.hpp>

namespace qtheme
{
	[[nodiscard]] QTE_EXPORT const QLoggingCategory& packLog();
	[[nodiscard]] QTE_EXPORT const QLoggingCategory& styleLog();
} // namespace qtheme

#endif // __QTHEME_LOGGING_H__
