// Phase 0 lock: the api::bind() / Engine::setDefault() fork.
//
// api::bind(A) writes the private g_bound pointer AND calls Engine::setDefault.
// A later Engine::setDefault(B) swaps only the default engine, so native
// controls (QThemeStyle) repaint from B while owner-drawn api::color() /
// api::metric() keep reading from A. This test locks that fork as it exists
// today; it is a compatibility pitfall, not a design goal. Engine switching
// must go through api::bind(), and the two entries are expected to collapse
// into a single one eventually (see the notes in api.hpp / api.cpp).
#include "qtheme/api.hpp"
#include "qtheme/engine.hpp"
#include "qtheme/store.hpp"
#include "qtheme/types.hpp"

#include <QColor>
#include <QtTest>

class ApiBindForkTest : public QObject
{
	Q_OBJECT

private slots:
	void bindThenSetDefaultKeepsApiOnBoundEngine();

	void cleanup();
};

void ApiBindForkTest::bindThenSetDefaultKeepsApiOnBoundEngine()
{
	qtheme::Engine a;
	QCOMPARE(a.switchPack(QString::fromUtf8(qtheme::kPackFluentLight)), qtheme::Error::None);
	qtheme::Engine b;
	QCOMPARE(b.switchPack(QString::fromUtf8(qtheme::kPackFluentDark)), qtheme::Error::None);

	qtheme::api::bind(&a);
	// Only the default engine is swapped afterwards; g_bound still points at A.
	qtheme::Engine::setDefault(&b);

	// Native widgets would follow B from here on.
	QCOMPARE(qtheme::Engine::defaultEngine(), &b);

	// Owner-drawn lookups must still resolve through A.
	QCOMPARE(qtheme::api::engine(), &a);

	const qtheme::ColorValue fromA = a.store()->color(QStringLiteral("palette"), QStringLiteral("window"));
	const qtheme::ColorValue fromB = b.store()->color(QStringLiteral("palette"), QStringLiteral("window"));
	QVERIFY(fromA.ok);
	QVERIFY(fromB.ok);
	QVERIFY2(fromA.value != fromB.value, "the two packs must disagree on palette/window for this test to mean anything");

	const QColor fromApi = qtheme::api::color(QStringLiteral("palette"), QStringLiteral("window"));
	QCOMPARE(fromApi, fromA.value);
	QVERIFY(fromApi != fromB.value);
}

void ApiBindForkTest::cleanup()
{
	// Leave no dangling globals behind: destroying A / B resets the default
	// engine, but only bind(nullptr) also clears g_bound.
	qtheme::api::bind(nullptr);
	qtheme::Engine::setDefault(nullptr);
}

QTEST_MAIN(ApiBindForkTest)
#include "test_api_bind.moc"
