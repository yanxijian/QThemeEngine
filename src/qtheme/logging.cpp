#include "logging.hpp"

namespace qtheme
{
	const QLoggingCategory& packLog()
	{
		static const QLoggingCategory category("qte.pack");
		return category;
	}

	const QLoggingCategory& styleLog()
	{
		static const QLoggingCategory category("qte.style");
		return category;
	}
} // namespace qtheme
