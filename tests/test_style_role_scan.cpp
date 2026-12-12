// Phase 0 gate: "swap the Pack, not the painting code".
//
// Scans src/qtheme/style/*.cpp for the literal group/role strings used by
// StyleCtx::roleColor() / roleMetric() lookups and asserts that every resolved
// key exists in all three built-in Fluent packs. A typo in a lookup string
// fails here instead of silently painting with a fallback color.
//
// Roles whose absence is a documented fallback do NOT fail; each allowlisted
// key cites its documentation. The scan resolves:
//   - direct literal pairs:  roleColor(QStringLiteral("g"), QStringLiteral("r"), ...)
//   - ternary literals:      roleColor(group, enabled ? A : B, ...)
//   - local role variables:  QString bgRole = ...; bgRole = QStringLiteral("bg.hover");
//   - helper functions:      stateBorderRole() -> its return literals
//
// It intentionally does not pixel-compare anything (see docs/zh/coverage-matrix.md
// for the control-family role map).
#include "qtheme/pack_registry.hpp"
#include "qtheme/store.hpp"
#include "qtheme/types.hpp"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QtTest>

#include <memory>
#include <vector>

namespace
{
	struct RoleUse
	{
		bool isColor = true;
		QString key; // "group/role"
		QString file;
	};

	QStringList literalsIn(const QString& text)
	{
		static const QRegularExpression re(QStringLiteral("QStringLiteral\\(\"([^\"]*)\"\\)"));
		QStringList out;
		for (auto it = re.globalMatch(text); it.hasNext();)
		{
			out << it.next().captured(1);
		}
		return out;
	}

	// Split the argument list of a call whose '(' is at openParen; returns the
	// top-level comma-separated arguments (string-literal aware).
	QStringList topLevelArgs(const QString& text, int openParen)
	{
		QStringList args;
		QString current;
		int depth = 0;
		int i = openParen;
		while (i < text.size())
		{
			const QChar c = text.at(i);
			if (c == QLatin1Char('"'))
			{
				current.append(c);
				++i;
				while (i < text.size())
				{
					current.append(text.at(i));
					if (text.at(i) == QLatin1Char('"') && (i == 0 || text.at(i - 1) != QLatin1Char('\\')))
					{
						++i;
						break;
					}
					++i;
				}
				continue;
			}
			if (c == QLatin1Char('('))
			{
				++depth;
				if (depth > 1)
				{
					current.append(c);
				}
			}
			else if (c == QLatin1Char(')'))
			{
				--depth;
				if (depth == 0)
				{
					args << current;
					return args;
				}
				current.append(c);
			}
			else if (c == QLatin1Char(',') && depth == 1)
			{
				args << current;
				current.clear();
			}
			else
			{
				current.append(c);
			}
			++i;
		}
		args << current;
		return args;
	}
} // namespace

class StyleRoleScanTest : public QObject
{
	Q_OBJECT

private slots:
	void styleLookupKeysExistInAllBuiltinPacks();

private:
	[[nodiscard]] QStringList resolveArg(const QString& arg, int callPos, const QString& text,
										 const QHash<QString, QStringList>& helperReturns, QString* unresolved) const;
};

QStringList StyleRoleScanTest::resolveArg(const QString& arg, int callPos, const QString& text,
										  const QHash<QString, QStringList>& helperReturns, QString* unresolved) const
{
	*unresolved = QString();
	const QStringList direct = literalsIn(arg);
	if (!direct.isEmpty())
	{
		return direct;
	}
	const QString trimmed = arg.trimmed();

	// Helper call form: stateBorderRole(option)
	static const QRegularExpression callRe(QStringLiteral("^(\\w+)\\s*\\("));
	const auto callMatch = callRe.match(trimmed);
	if (callMatch.hasMatch() && helperReturns.contains(callMatch.captured(1)))
	{
		return helperReturns.value(callMatch.captured(1));
	}

	// Identifier form: resolve against the last declaration before the call.
	static const QRegularExpression identRe(QStringLiteral("^(\\w+)$"));
	const auto identMatch = identRe.match(trimmed);
	if (identMatch.hasMatch())
	{
		const QString name = identMatch.captured(1);
		// NOTE: no function-local statics below — these patterns embed `name`.
		const QRegularExpression declRe(QStringLiteral("QString\\s+(%1)\\b").arg(QRegularExpression::escape(name)));
		int declPos = -1;
		for (auto it = declRe.globalMatch(text.left(callPos)); it.hasNext();)
		{
			declPos = it.next().capturedStart();
		}
		if (declPos >= 0)
		{
			const int semi = text.indexOf(QLatin1Char(';'), declPos);
			const QString declStmt = text.mid(declPos, (semi < 0 ? text.size() : semi) - declPos);
			QStringList candidates = literalsIn(declStmt);
			const QString scope = text.mid(declPos, callPos - declPos);
			const QRegularExpression assignRe(
				QStringLiteral("\\b(%1)\\s*=\\s*QStringLiteral\\(\"([^\"]*)\"\\)").arg(QRegularExpression::escape(name)));
			for (auto it = assignRe.globalMatch(scope); it.hasNext();)
			{
				candidates << it.next().captured(2);
			}
			// Assignment through a helper: "borderRole = stateBorderRole(option);"
			const QRegularExpression helperAssignRe(QStringLiteral("\\b(\\w+)\\s*=\\s*(\\w+)\\s*\\("));
			for (auto it = helperAssignRe.globalMatch(scope); it.hasNext();)
			{
				const auto m = it.next();
				if (m.captured(1) == name && helperReturns.contains(m.captured(2)))
				{
					candidates << helperReturns.value(m.captured(2));
				}
			}
			candidates.removeDuplicates();
			if (!candidates.isEmpty())
			{
				return candidates;
			}
		}
	}
	*unresolved = trimmed;
	return {};
}

void StyleRoleScanTest::styleLookupKeysExistInAllBuiltinPacks()
{
	const QString scanDir = QString::fromUtf8(QTE_STYLE_SCAN_DIR);
	QVERIFY2(QDir(scanDir).exists(), qPrintable(QStringLiteral("scan dir missing: %1").arg(scanDir)));

	const QFileInfoList files = QDir(scanDir).entryInfoList({QStringLiteral("*.cpp")}, QDir::Files, QDir::Name);
	QVERIFY2(files.size() >= 12,
			 qPrintable(QStringLiteral("expected the style dir to hold >= 12 .cpp files, got %1 in %2").arg(files.size()).arg(scanDir)));

	QStringList sources;
	QStringList names;
	for (const QFileInfo& fi : files)
	{
		QFile f(fi.absoluteFilePath());
		QVERIFY(f.open(QIODevice::ReadOnly));
		sources << QString::fromUtf8(f.readAll());
		names << fi.fileName();
	}

	QHash<QString, QStringList> helperReturns;
	{
		static const QRegularExpression defRe(QStringLiteral("QString\\s+(\\w+)\\s*\\([^)]*\\)\\s*\\{"));
		static const QRegularExpression retRe(QStringLiteral("return\\s+QStringLiteral\\(\"([^\"]*)\"\\)"));
		for (const QString& text : sources)
		{
			for (auto it = defRe.globalMatch(text); it.hasNext();)
			{
				const auto match = it.next();
				const int bodyStart = match.capturedEnd();
				const QString body = text.mid(bodyStart, qMin(600, text.size() - bodyStart));
				for (auto ret = retRe.globalMatch(body); ret.hasNext();)
				{
					helperReturns[match.captured(1)] << ret.next().captured(1);
				}
			}
		}
	}

	static const QRegularExpression callRe(QStringLiteral("\\b(roleColor|roleMetric)\\s*\\("));
	QList<RoleUse> uses;
	QStringList unresolvedCalls;
	for (int f = 0; f < sources.size(); ++f)
	{
		const QString& text = sources.at(f);
		for (auto it = callRe.globalMatch(text); it.hasNext();)
		{
			const auto match = it.next();
			const int openParen = match.capturedEnd() - 1;
			const QStringList args = topLevelArgs(text, openParen);
			// Skip out-of-line definitions of roleColor/roleMetric themselves
			// (first arg is a declaration like "const QString& group").
			if (args.size() < 2 || (args.at(0).contains(QStringLiteral("QString")) && literalsIn(args.at(0)).isEmpty()))
			{
				continue;
			}
			QString groupUnresolved;
			QString roleUnresolved;
			const QStringList groups = resolveArg(args.at(0), match.capturedStart(), text, helperReturns, &groupUnresolved);
			const QStringList roles = resolveArg(args.at(1), match.capturedStart(), text, helperReturns, &roleUnresolved);
			if (groups.isEmpty() || roles.isEmpty())
			{
				unresolvedCalls << QStringLiteral("%1: roleColor/roleMetric with unresolved %2%3")
									   .arg(names.at(f), groups.isEmpty() ? QStringLiteral("group") : QStringLiteral("role"),
											(groups.isEmpty() ? groupUnresolved : roleUnresolved));
				continue;
			}
			for (const QString& g : groups)
			{
				for (const QString& r : roles)
				{
					RoleUse use;
					use.isColor = match.captured(1) == QLatin1String("roleColor");
					use.key = g + QLatin1Char('/') + r;
					use.file = names.at(f);
					uses << use;
				}
			}
		}
	}

	QVERIFY2(unresolvedCalls.isEmpty(),
			 qPrintable(QStringLiteral("unresolved lookup call sites (scan needs updating):\n%1").arg(unresolvedCalls.join(u'\n'))));
	QVERIFY2(uses.size() >= 150, qPrintable(QStringLiteral("suspiciously few lookups scanned: %1").arg(uses.size())));

	// Documented fallbacks (cite the doc; these keys may be absent from packs):
	// - docs/zh/coverage-matrix.md: window colors may fall back to frame.border.
	QSet<QString> colorFallbackAllowlist;
	colorFallbackAllowlist << QStringLiteral("window/border");

	qtheme::PackRegistry registry;
	qtheme::Error err = qtheme::Error::None;
	QVERIFY(registry.registerBuiltinFluentPacks(&err));

	struct PackEntry
	{
		QString id;
		std::unique_ptr<qtheme::ThemeStore> store;
	};
	std::vector<PackEntry> packs;
	for (const char* id : {qtheme::kPackFluentLight, qtheme::kPackFluentDark, qtheme::kPackFluentHc})
	{
		PackEntry entry;
		entry.id = QString::fromUtf8(id);
		entry.store = std::make_unique<qtheme::ThemeStore>();
		qtheme::Error matErr = qtheme::Error::None;
		QVERIFY2(registry.materialize(entry.id, entry.store.get(), &matErr),
				 qPrintable(QStringLiteral("materialize failed for %1").arg(entry.id)));
		packs.push_back(std::move(entry));
	}

	QStringList failures;
	for (const RoleUse& use : uses)
	{
		if (use.isColor && colorFallbackAllowlist.contains(use.key))
		{
			continue;
		}
		for (const PackEntry& pack : packs)
		{
			const bool present = use.isColor
									 ? pack.store->hasColor(use.key.section(QLatin1Char('/'), 0, 0), use.key.section(QLatin1Char('/'), 1))
									 : pack.store->hasMetric(use.key.section(QLatin1Char('/'), 0, 0), use.key.section(QLatin1Char('/'), 1));
			if (!present)
			{
				failures << QStringLiteral("%1 missing '%2' (%3, %4)")
								.arg(pack.id, use.key, use.isColor ? QStringLiteral("color") : QStringLiteral("metric"), use.file);
			}
		}
	}
	QVERIFY2(failures.isEmpty(),
			 qPrintable(QStringLiteral("style lookup keys missing from built-in packs (typo or undocumented fallback):\n%1")
							.arg(failures.join(u'\n'))));
}

QTEST_MAIN(StyleRoleScanTest)
#include "test_style_role_scan.moc"
