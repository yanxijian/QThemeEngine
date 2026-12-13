#include "qtheme/accent.hpp"
#include "qtheme/color_util.hpp"
#include "qtheme/engine.hpp"
#include "qtheme/pack_registry.hpp"
#include "qtheme/settings.hpp"
#include "qtheme/store.hpp"
#include "qtheme/theme_style.hpp"
#include "qtheme/types.hpp"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFontComboBox>
#include <QFrame>
#include <QImage>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QSettings>
#include <QStatusBar>
#include <QStyle>
#include <QStyleOption>
#include <QStyleOptionButton>
#include <QStyleOptionFocusRect>
#include <QStyleOptionFrame>
#include <QStyleOptionMenuItem>
#include <QStyleOptionProgressBar>
#include <QTemporaryDir>
#include <QTextDocument>
#include <QtTest>

#include <memory>

class ThemeSmokeTest : public QObject
{
	Q_OBJECT
private slots:
	void colorLiteral_rrggbbaa();
	void color_focusOuterInvertsVsAmbientLuminance();
	void store_fluentLightHasRequiredTokens();
	void store_fluentDarkDiffersFromLight();
	void store_fluentHcHasZeroRadius();
	void store_beginUpdateBatchesGeneration();
	void pack_materializeLightFromJson();
	void pack_userSampleDerivesFromLight();
	void pack_t0ChromeTokensPresent();
	void style_dpiScaleAffectsMetrics();
	void style_menuRoundedPanelClearsCorners();
	void style_fluentFocusRingAndCheckFocusRect();
	void accent_patchUpdatesHighlight();
	void accent_systemHighContrastApi();
	void engine_switchFluentPacks();
	void engine_userPackKeepsColorScheme();
	void engine_setColorSchemeSystemPreserved();
	void settings_appearancePrefsRoundTrip();
	void pack_registerDirectory();
	void style_pushButtonLightDiffersFromDark();
	void style_checkBoxCheckedNearAccent();
	void style_m6MetricsFromPack();
	void style_textEditFrameAndStatusMetrics();
	void style_textEditFrameLightDiffersFromDark();
	void style_missingTokenFallbackNotCached();
	void style_busyProgressDrawsChunk();
};

void ThemeSmokeTest::colorLiteral_rrggbbaa()
{
	const QColor c = qtheme::colorFromRgbaHex(QStringLiteral("#0D0D0DE5"));
	QVERIFY(c.isValid());
	QCOMPARE(c.red(), 0x0D);
	QCOMPARE(c.green(), 0x0D);
	QCOMPARE(c.blue(), 0x0D);
	QCOMPARE(c.alpha(), 0xE5);
}

void ThemeSmokeTest::color_focusOuterInvertsVsAmbientLuminance()
{
	const QColor lightBg(QStringLiteral("#F3F3F3"));
	const QColor darkBg(QStringLiteral("#202020"));
	QVERIFY(qtheme::relativeLuminance(lightBg) > qtheme::relativeLuminance(darkBg));
	QCOMPARE(qtheme::focusContrastDirection(lightBg), -1);
	QCOMPARE(qtheme::focusContrastDirection(darkBg), 1);

	const QColor onLight = qtheme::focusOuterFromAmbient(lightBg, 165);
	const QColor onDark = qtheme::focusOuterFromAmbient(darkBg, 165);
	QVERIFY(onLight.lightness() < lightBg.lightness());
	QVERIFY(onDark.lightness() > darkBg.lightness());
	QVERIFY(onLight.lightness() < 80);
	QVERIFY(onDark.lightness() > 175);
	QCOMPARE(qtheme::focusInnerFromOuter(onLight), QColor(Qt::white));
	QCOMPARE(qtheme::focusInnerFromOuter(onDark), QColor(Qt::black));
}

void ThemeSmokeTest::store_fluentLightHasRequiredTokens()
{
	qtheme::ThemeStore s;
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentLight), &s));
	QVERIFY(s.missingRequiredColors().isEmpty());
	QVERIFY(s.hasColor(QStringLiteral("button"), QStringLiteral("bg")));
	QVERIFY(s.hasColor(QStringLiteral("palette"), QStringLiteral("accent")));
	QCOMPARE(s.metric(QStringLiteral("button"), QStringLiteral("radius"), -1), 4);
}

void ThemeSmokeTest::store_fluentDarkDiffersFromLight()
{
	const auto light = qtheme::ThemeStore::loadFluentLight();
	const auto dark = qtheme::ThemeStore::loadFluentDark();
	const auto lb = light.color(QStringLiteral("button"), QStringLiteral("bg"));
	const auto db = dark.color(QStringLiteral("button"), QStringLiteral("bg"));
	QVERIFY(lb.ok && db.ok);
	QVERIFY(lb.value != db.value);
}

void ThemeSmokeTest::store_fluentHcHasZeroRadius()
{
	qtheme::ThemeStore hc;
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentHc), &hc));
	QCOMPARE(hc.metric(QStringLiteral("button"), QStringLiteral("radius"), -1), 0);
	QVERIFY(hc.hasColor(QStringLiteral("palette"), QStringLiteral("accent")));
}

void ThemeSmokeTest::store_beginUpdateBatchesGeneration()
{
	qtheme::ThemeStore s;
	const auto g0 = s.generation();
	s.beginUpdate();
	s.setColor(QStringLiteral("palette"), QStringLiteral("accent"), QColor(Qt::red));
	s.setColor(QStringLiteral("palette"), QStringLiteral("highlight"), QColor(Qt::blue));
	s.setMetric(QStringLiteral("button"), QStringLiteral("radius"), 2);
	QCOMPARE(s.generation(), g0);
	s.endUpdate();
	QCOMPARE(s.generation(), g0 + 1);
}

void ThemeSmokeTest::pack_materializeLightFromJson()
{
	qtheme::PackRegistry reg;
	QVERIFY(reg.registerBuiltinFluentPacks());
	qtheme::ThemeStore store;
	qtheme::Error err = qtheme::Error::None;
	QVERIFY(reg.materialize(QString::fromUtf8(qtheme::kPackFluentLight), &store, &err));
	QCOMPARE(static_cast<int>(err), static_cast<int>(qtheme::Error::None));
	QVERIFY(store.missingRequiredColors().isEmpty());
}

void ThemeSmokeTest::pack_userSampleDerivesFromLight()
{
	qtheme::PackRegistry reg;
	QVERIFY(reg.registerBuiltinFluentPacks());
	qtheme::ThemeStore store;
	QVERIFY(reg.materialize(QStringLiteral("user.sample"), &store, nullptr));
	const auto accent = store.color(QStringLiteral("palette"), QStringLiteral("accent"));
	QVERIFY(accent.ok);
	QCOMPARE(accent.value, QColor(QStringLiteral("#D83B01")));
	QVERIFY(store.hasColor(QStringLiteral("button"), QStringLiteral("bg")));
}

void ThemeSmokeTest::pack_t0ChromeTokensPresent()
{
	qtheme::ThemeStore s;
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentLight), &s));
	QVERIFY(s.hasColor(QStringLiteral("menu"), QStringLiteral("bg")));
	QVERIFY(s.hasColor(QStringLiteral("menu"), QStringLiteral("bg.hover")));
	QVERIFY(s.hasColor(QStringLiteral("menu"), QStringLiteral("fg.disabled")));
	QVERIFY(s.hasColor(QStringLiteral("toolbar"), QStringLiteral("bg")));
	QVERIFY(s.hasColor(QStringLiteral("combo"), QStringLiteral("bg.hover")));
	QVERIFY(s.hasColor(QStringLiteral("combo"), QStringLiteral("border.focus")));
	QVERIFY(s.hasColor(QStringLiteral("header"), QStringLiteral("bg.pressed")));
	QVERIFY(s.hasColor(QStringLiteral("check"), QStringLiteral("bg.disabled")));
	QVERIFY(s.hasColor(QStringLiteral("tab"), QStringLiteral("fg.disabled")));
	QVERIFY(s.hasColor(QStringLiteral("scroll"), QStringLiteral("handle.disabled")));
	QVERIFY(s.hasColor(QStringLiteral("spin"), QStringLiteral("button.hover")));
	QVERIFY(s.hasColor(QStringLiteral("spin"), QStringLiteral("border.focus")));
	QCOMPARE(s.metric(QStringLiteral("spin"), QStringLiteral("buttonWidth"), -1), 20);
	QCOMPARE(s.metric(QStringLiteral("button"), QStringLiteral("height"), -1), 32);
	QVERIFY(s.hasColor(QStringLiteral("slider"), QStringLiteral("fill")));
	QVERIFY(s.hasColor(QStringLiteral("progress"), QStringLiteral("chunk")));
	QVERIFY(s.hasColor(QStringLiteral("groupbox"), QStringLiteral("border")));
	QVERIFY(s.hasColor(QStringLiteral("tooltip"), QStringLiteral("bg")));
	QCOMPARE(s.metric(QStringLiteral("slider"), QStringLiteral("handle"), -1), 16);
	QVERIFY(s.hasColor(QStringLiteral("view"), QStringLiteral("bg.selected")));
	QVERIFY(s.hasColor(QStringLiteral("view"), QStringLiteral("bg.alternate")));
	QVERIFY(s.hasColor(QStringLiteral("view"), QStringLiteral("bg.hover")));
	QVERIFY(s.hasColor(QStringLiteral("view"), QStringLiteral("fg.selected")));
	QCOMPARE(s.metric(QStringLiteral("view"), QStringLiteral("itemHeight"), -1), 28);
	QCOMPARE(s.metric(QStringLiteral("toolbar"), QStringLiteral("handleExtent"), -1), 8);
	QCOMPARE(s.metric(QStringLiteral("tooltip"), QStringLiteral("padding"), -1), 6);
	QCOMPARE(s.metric(QStringLiteral("splitter"), QStringLiteral("width"), -1), 6);
	QVERIFY(s.hasColor(QStringLiteral("textedit"), QStringLiteral("border.focus")));
	QVERIFY(s.hasColor(QStringLiteral("edit"), QStringLiteral("fg.placeholder")));
	QCOMPARE(s.color(QStringLiteral("edit"), QStringLiteral("fg.placeholder")).value, QColor(QStringLiteral("#616161")));
	QCOMPARE(s.color(QStringLiteral("combo"), QStringLiteral("fg.placeholder")).value, QColor(QStringLiteral("#616161")));
	QCOMPARE(s.color(QStringLiteral("palette"), QStringLiteral("text.tertiary")).value, QColor(QStringLiteral("#8D8D8D")));
	QVERIFY(s.hasColor(QStringLiteral("palette"), QStringLiteral("focus.outer")));
	QVERIFY(s.hasColor(QStringLiteral("palette"), QStringLiteral("focus.inner")));
	QVERIFY(s.hasColor(QStringLiteral("progress"), QStringLiteral("chunk.paused")));
	QVERIFY(s.hasColor(QStringLiteral("progress"), QStringLiteral("chunk.error")));
	QVERIFY(s.hasColor(QStringLiteral("view"), QStringLiteral("bg.selected.hover")));
	QVERIFY(s.hasColor(QStringLiteral("menu"), QStringLiteral("bg.acrylic")));
	QVERIFY(s.hasColor(QStringLiteral("button"), QStringLiteral("bg.accent.hover")));
	QVERIFY(s.hasColor(QStringLiteral("button"), QStringLiteral("fg.accent.pressed")));
	QVERIFY(s.hasColor(QStringLiteral("dock"), QStringLiteral("title.bg")));
	QVERIFY(s.hasColor(QStringLiteral("dial"), QStringLiteral("fill")));

	qtheme::ThemeStore dark;
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentDark), &dark));
	QVERIFY(dark.hasColor(QStringLiteral("combo"), QStringLiteral("arrow")));
	QCOMPARE(dark.color(QStringLiteral("edit"), QStringLiteral("fg.placeholder")).value, QColor(QStringLiteral("#CFCFCF")));
	QCOMPARE(dark.color(QStringLiteral("progress"), QStringLiteral("chunk.paused")).value, QColor(QStringLiteral("#FCE100")));
	QCOMPARE(dark.color(QStringLiteral("progress"), QStringLiteral("chunk.error")).value, QColor(QStringLiteral("#FF99A4")));
	auto darkShared = std::make_shared<qtheme::ThemeStore>();
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentDark), darkShared.get()));
	qtheme::QThemeStyle darkStyle(darkShared);
	QCOMPARE(darkStyle.standardPalette().color(QPalette::PlaceholderText), QColor(QStringLiteral("#CFCFCF")));
	QCOMPARE(darkStyle.standardPalette().color(QPalette::BrightText), QColor(QStringLiteral("#9C9C9C")));
	qtheme::ThemeStore hc;
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentHc), &hc));
	QCOMPARE(hc.metric(QStringLiteral("combo"), QStringLiteral("radius"), -1), 0);
	QCOMPARE(hc.metric(QStringLiteral("menu"), QStringLiteral("radius"), -1), 0);
	QCOMPARE(hc.metric(QStringLiteral("slider"), QStringLiteral("radius"), -1), 0);
}

void ThemeSmokeTest::style_dpiScaleAffectsMetrics()
{
	auto store = std::make_shared<qtheme::ThemeStore>();
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentLight), store.get()));
	qtheme::QThemeStyle style(store);
	style.setDpiScale(1.0);
	QCOMPARE(style.pixelMetric(QStyle::PM_SliderLength), 16);
	style.setDpiScale(2.0);
	QCOMPARE(style.pixelMetric(QStyle::PM_SliderLength), 32);
	style.setDpiScale(1.0);
	QCOMPARE(style.pixelMetric(QStyle::PM_ButtonMargin), 10);
	style.setDpiScale(1.5);
	QCOMPARE(style.pixelMetric(QStyle::PM_ButtonMargin), 15);
}

void ThemeSmokeTest::style_menuRoundedPanelClearsCorners()
{
	auto light = std::make_shared<qtheme::ThemeStore>();
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentLight), light.get()));
	qtheme::QThemeStyle lightStyle(light);

	QMenu lightMenu;
	lightStyle.polish(&lightMenu);
	QVERIFY(lightMenu.testAttribute(Qt::WA_TranslucentBackground));
	QVERIFY(lightMenu.windowFlags() & Qt::NoDropShadowWindowHint);
	QVERIFY(lightMenu.mask().isEmpty());

	QImage img(220, 120, QImage::Format_ARGB32_Premultiplied);
	img.fill(QColor(255, 0, 255)); // sentinel — corners must become transparent
	{
		QPainter painter(&img);
		QStyleOption opt;
		opt.rect = img.rect();
		opt.palette = lightStyle.standardPalette();
		opt.state = QStyle::State_Enabled;
		lightStyle.drawPrimitive(QStyle::PE_PanelMenu, &opt, &painter, nullptr);
	}

	auto cornerAlpha = [&img](int x, int y)
	{
		return qAlpha(img.pixel(x, y));
	};
	QCOMPARE(cornerAlpha(0, 0), 0);
	QCOMPARE(cornerAlpha(img.width() - 1, img.height() - 1), 0);
	QCOMPARE(cornerAlpha(0, img.height() - 1), 0);
	QCOMPARE(cornerAlpha(img.width() - 1, 0), 0);

	auto opaqueNear = [&img](int x, int y)
	{
		return qAlpha(img.pixel(qBound(0, x, img.width() - 1), qBound(0, y, img.height() - 1))) > 200;
	};
	QVERIFY(opaqueNear(img.width() / 2, 1));
	QVERIFY(opaqueNear(img.width() / 2, img.height() - 2));
	QVERIFY(opaqueNear(1, img.height() / 2));
	QVERIFY(opaqueNear(img.width() - 2, img.height() / 2));

	// Hover/selected pill is rounded + inset — item-rect corners stay panel (transparent clear),
	// not the hover fill.
	{
		QImage itemImg(200, 28, QImage::Format_ARGB32_Premultiplied);
		itemImg.fill(Qt::transparent);
		QPainter itemPainter(&itemImg);
		QStyleOptionMenuItem mi;
		mi.rect = itemImg.rect();
		mi.palette = lightStyle.standardPalette();
		mi.state = QStyle::State_Enabled | QStyle::State_Selected | QStyle::State_MouseOver;
		mi.menuItemType = QStyleOptionMenuItem::Normal;
		mi.text = QStringLiteral("Select All");
		lightStyle.drawControl(QStyle::CE_MenuItem, &mi, &itemPainter, nullptr);
		itemPainter.end();
		const QColor hover = light->color(QStringLiteral("menu"), QStringLiteral("bg.hover")).value;
		const QRgb corner = itemImg.pixel(0, itemImg.height() - 1);
		const QRgb mid = itemImg.pixel(itemImg.width() / 2, itemImg.height() / 2);
		QVERIFY2(qAlpha(corner) < 16 || QColor::fromRgba(corner) != hover, "item corner must not be square hover fill");
		QCOMPARE(QColor::fromRgba(mid).rgb(), hover.rgb());
	}

	// Widget-local style + off-screen popup: corners must stay transparent after real paint.
	qtheme::QThemeStyle liveStyle(light);
	QMenu live;
	live.setStyle(&liveStyle);
	liveStyle.polish(&live);
	live.addAction(QStringLiteral("Copy"));
	live.addAction(QStringLiteral("Select All"));
	live.setAttribute(Qt::WA_DontShowOnScreen, true);
	live.popup(QPoint(0, 0));
	QApplication::processEvents();
	const QImage grabbed = live.grab().toImage().convertToFormat(QImage::Format_ARGB32);
	live.hide();
	QVERIFY(!grabbed.isNull());
	QVERIFY2(qAlpha(grabbed.pixel(0, 0)) < 16, "top-left corner should be transparent");
	QVERIFY2(qAlpha(grabbed.pixel(grabbed.width() - 1, grabbed.height() - 1)) < 16, "bottom-right corner should be transparent");

	auto hc = std::make_shared<qtheme::ThemeStore>();
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentHc), hc.get()));
	qtheme::QThemeStyle hcStyle(hc);
	QMenu hcMenu;
	hcStyle.polish(&hcMenu);
	QVERIFY(!hcMenu.testAttribute(Qt::WA_TranslucentBackground));
}

void ThemeSmokeTest::style_fluentFocusRingAndCheckFocusRect()
{
	auto light = std::make_shared<qtheme::ThemeStore>();
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentLight), light.get()));
	qtheme::QThemeStyle style(light);

	QCOMPARE(light->metric(QStringLiteral("focus"), QStringLiteral("outer"), -1), 2);
	QCOMPARE(light->metric(QStringLiteral("focus"), QStringLiteral("inner"), -1), 1);
	QCOMPARE(light->metric(QStringLiteral("focus"), QStringLiteral("radius"), -1), 4);
	QCOMPARE(light->metric(QStringLiteral("focus"), QStringLiteral("derive"), -1), 1);
	QCOMPARE(light->metric(QStringLiteral("focus"), QStringLiteral("lightnessOffset"), -1), 165);
	QCOMPARE(light->metric(QStringLiteral("check"), QStringLiteral("focusWidth"), -1), 1);
	QCOMPARE(light->metric(QStringLiteral("view"), QStringLiteral("focusWidth"), -1), 1);

	QCheckBox box(QStringLiteral("Unchecked"));
	box.resize(160, 32);
	QStyleOptionButton opt;
	opt.initFrom(&box);
	opt.rect = box.rect();
	opt.text = box.text();
	opt.state |= QStyle::State_Enabled | QStyle::State_HasFocus;
	const QRect focusRect = style.subElementRect(QStyle::SE_CheckBoxFocusRect, &opt, &box);
	QVERIFY(focusRect.width() > box.fontMetrics().horizontalAdvance(box.text()) + 8);
	QVERIFY(focusRect.height() >= box.height() - 4);

	QRadioButton radio(QStringLiteral("Option"));
	radio.resize(160, 32);
	QStyleOptionButton ropt;
	ropt.initFrom(&radio);
	ropt.rect = radio.rect();
	const QRect radioFocus = style.subElementRect(QStyle::SE_RadioButtonFocusRect, &ropt, &radio);
	QVERIFY(radioFocus.width() > 40);

	// Focus ring paints opaque ink near the rim; center stays clear of the stroke.
	QImage img(120, 40, QImage::Format_ARGB32_Premultiplied);
	img.fill(Qt::transparent);
	{
		QPainter p(&img);
		QStyleOptionFocusRect fr;
		fr.rect = img.rect().adjusted(2, 2, -2, -2);
		fr.state = QStyle::State_Enabled | QStyle::State_KeyboardFocusChange;
		fr.backgroundColor = QColor(QStringLiteral("#F3F3F3"));
		style.drawPrimitive(QStyle::PE_FrameFocusRect, &fr, &p, nullptr);
	}
	QVERIFY(qAlpha(img.pixel(3, 3)) > 0);
	QVERIFY(qAlpha(img.pixel(img.width() / 2, img.height() / 2)) < 16);

	// Chrome-owned focus: input controls skip PE_FrameFocusRect (no dual ring).
	auto assertNoFocusRing = [&](QWidget* w)
	{
		QImage blank(80, 32, QImage::Format_ARGB32_Premultiplied);
		blank.fill(Qt::transparent);
		{
			QPainter p(&blank);
			QStyleOptionFocusRect fr;
			fr.initFrom(w);
			fr.rect = blank.rect().adjusted(2, 2, -2, -2);
			fr.state |= QStyle::State_Enabled | QStyle::State_HasFocus | QStyle::State_KeyboardFocusChange;
			style.drawPrimitive(QStyle::PE_FrameFocusRect, &fr, &p, w);
		}
		QVERIFY2(qAlpha(blank.pixel(3, 3)) == 0, w->metaObject()->className());
	};
	QLineEdit lineEdit;
	assertNoFocusRing(&lineEdit);
	QPlainTextEdit plainEdit;
	assertNoFocusRing(&plainEdit);
	QFontComboBox fontCombo;
	assertNoFocusRing(&fontCombo);
	QComboBox combo;
	assertNoFocusRing(&combo);

	// Frameless PE_PanelLineEdit (editable Combo/Spin): fill only — no border.focus stroke.
	{
		QImage panel(64, 28, QImage::Format_ARGB32_Premultiplied);
		panel.fill(Qt::transparent);
		{
			QPainter p(&panel);
			QStyleOptionFrame frameOpt;
			frameOpt.rect = panel.rect();
			frameOpt.lineWidth = 0;
			frameOpt.state = QStyle::State_Enabled | QStyle::State_HasFocus | QStyle::State_Sunken;
			frameOpt.palette = QApplication::palette();
			style.drawPrimitive(QStyle::PE_PanelLineEdit, &frameOpt, &p, nullptr);
		}
		const QRgb center = panel.pixel(panel.width() / 2, panel.height() / 2);
		const QRgb rim = panel.pixel(1, panel.height() / 2);
		QCOMPARE(rim, center);
	}

	// Nested LineEdit under Combo: no square fill (would punch through rounded chrome).
	{
		QComboBox editable;
		editable.setEditable(true);
		QVERIFY(editable.lineEdit());
		style.polish(&editable);
		QImage nested(64, 28, QImage::Format_ARGB32_Premultiplied);
		nested.fill(Qt::transparent);
		{
			QPainter p(&nested);
			QStyleOptionFrame nestedOpt;
			nestedOpt.initFrom(editable.lineEdit());
			nestedOpt.rect = nested.rect();
			nestedOpt.lineWidth = 0;
			nestedOpt.state = QStyle::State_Enabled | QStyle::State_HasFocus | QStyle::State_Sunken;
			style.drawPrimitive(QStyle::PE_PanelLineEdit, &nestedOpt, &p, editable.lineEdit());
		}
		QVERIFY(qAlpha(nested.pixel(1, nested.height() / 2)) == 0);
		QVERIFY(!editable.lineEdit()->autoFillBackground());
	}

	auto hc = std::make_shared<qtheme::ThemeStore>();
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentHc), hc.get()));
	QCOMPARE(hc->metric(QStringLiteral("focus"), QStringLiteral("derive"), -1), 0);
}

void ThemeSmokeTest::accent_patchUpdatesHighlight()
{
	qtheme::ThemeStore store = qtheme::ThemeStore::loadFluentLight();
	const auto g0 = store.generation();
	const QColor accent(QStringLiteral("#AA00AA"));
	qtheme::AccentResolver::applyAccentPatch(&store, accent);
	QCOMPARE(store.color(QStringLiteral("palette"), QStringLiteral("highlight")).value, accent);
	QCOMPARE(store.color(QStringLiteral("button"), QStringLiteral("border.focus")).value, accent);
	QCOMPARE(store.color(QStringLiteral("button"), QStringLiteral("bg.accent")).value, accent);
	QVERIFY(store.color(QStringLiteral("button"), QStringLiteral("bg.accent.hover")).value != accent);
	QCOMPARE(store.color(QStringLiteral("view"), QStringLiteral("bg.selected.hover")).value,
			 store.color(QStringLiteral("palette"), QStringLiteral("accent.hover")).value);
	QCOMPARE(store.color(QStringLiteral("slider"), QStringLiteral("fill.hover")).value,
			 store.color(QStringLiteral("palette"), QStringLiteral("accent.hover")).value);
	QCOMPARE(store.color(QStringLiteral("button"), QStringLiteral("fg.accent.pressed")).value,
			 store.color(QStringLiteral("palette"), QStringLiteral("accent.text.secondary")).value);
	// Accent patch is one generation bump (batched), not one per role.
	QCOMPARE(store.generation(), g0 + 1);
}

void ThemeSmokeTest::accent_systemHighContrastApi()
{
	// API must be callable; value is OS-dependent.
	(void)qtheme::AccentResolver::systemHighContrast();
	QVERIFY(true);
}

void ThemeSmokeTest::engine_switchFluentPacks()
{
	qtheme::Engine engine;
	QCOMPARE(engine.switchPack(QStringLiteral("fluent.dark")), qtheme::Error::None);
	QCOMPARE(engine.currentPack(), QString::fromUtf8(qtheme::kPackFluentDark));
	QCOMPARE(static_cast<int>(engine.colorScheme()), static_cast<int>(qtheme::ColorScheme::Dark));
	QCOMPARE(engine.switchPack(QStringLiteral("fluent.hc")), qtheme::Error::None);
	QCOMPARE(engine.currentPack(), QString::fromUtf8(qtheme::kPackFluentHc));
	QCOMPARE(static_cast<int>(engine.colorScheme()), static_cast<int>(qtheme::ColorScheme::HighContrast));
	QVERIFY(engine.setAccent(QColor(QStringLiteral("#112233"))));
	QCOMPARE(engine.accent(), QColor(QStringLiteral("#112233")));
	QVERIFY(engine.store()->color(QStringLiteral("palette"), QStringLiteral("accent")).value == QColor(QStringLiteral("#112233")));
}

void ThemeSmokeTest::engine_userPackKeepsColorScheme()
{
	qtheme::Engine engine;
	QCOMPARE(engine.setColorScheme(qtheme::ColorScheme::Dark), qtheme::Error::None);
	QCOMPARE(static_cast<int>(engine.colorScheme()), static_cast<int>(qtheme::ColorScheme::Dark));
	QCOMPARE(engine.switchPack(QStringLiteral("user.sample")), qtheme::Error::None);
	QCOMPARE(engine.currentPack(), QStringLiteral("user.sample"));
	// Derived/user packs must not clobber the prior ColorScheme intent.
	QCOMPARE(static_cast<int>(engine.colorScheme()), static_cast<int>(qtheme::ColorScheme::Dark));
}

void ThemeSmokeTest::engine_setColorSchemeSystemPreserved()
{
	qtheme::Engine engine;
	int schemeEmits = 0;
	QObject::connect(&engine, &qtheme::Engine::colorSchemeChanged, &engine,
					 [&schemeEmits]
					 {
						 ++schemeEmits;
					 });
	QCOMPARE(engine.setColorScheme(qtheme::ColorScheme::System), qtheme::Error::None);
	QCOMPARE(static_cast<int>(engine.colorScheme()), static_cast<int>(qtheme::ColorScheme::System));
	QCOMPARE(schemeEmits, 1);
	// Idempotent: same scheme + resolved pack should not re-emit.
	QCOMPARE(engine.setColorScheme(qtheme::ColorScheme::System), qtheme::Error::None);
	QCOMPARE(schemeEmits, 1);
}

void ThemeSmokeTest::settings_appearancePrefsRoundTrip()
{
	QTemporaryDir tmp;
	QVERIFY(tmp.isValid());
	const QString ini = tmp.filePath(QStringLiteral("prefs.ini"));
	QSettings settings(ini, QSettings::IniFormat);

	qtheme::AppearancePrefs prefs;
	prefs.packId = QString::fromUtf8(qtheme::kPackFluentDark);
	prefs.colorScheme = qtheme::ColorScheme::Dark;
	prefs.accentFollowSystem = false;
	prefs.accent = QColor(QStringLiteral("#AABBCC"));
	prefs.followOsHighContrast = false;
	prefs.packSearchPaths = QStringList{QStringLiteral("/tmp/packs")};
	prefs.extraPackFiles = QStringList{QStringLiteral("/tmp/custom.theme.json")};
	QVERIFY(qtheme::saveAppearancePrefs(&settings, prefs));

	qtheme::AppearancePrefs loaded;
	QVERIFY(qtheme::loadAppearancePrefs(&settings, &loaded));
	QCOMPARE(loaded.packId, prefs.packId);
	QCOMPARE(static_cast<int>(loaded.colorScheme), static_cast<int>(prefs.colorScheme));
	QCOMPARE(loaded.accentFollowSystem, false);
	QCOMPARE(loaded.accent, prefs.accent);
	QCOMPARE(loaded.followOsHighContrast, false);
	QCOMPARE(loaded.packSearchPaths, prefs.packSearchPaths);
	QCOMPARE(loaded.extraPackFiles, prefs.extraPackFiles);

	qtheme::Engine engine;
	QVERIFY(engine.applyAppearancePrefs(loaded));
	QCOMPARE(engine.currentPack(), QString::fromUtf8(qtheme::kPackFluentDark));
	QCOMPARE(static_cast<int>(engine.colorScheme()), static_cast<int>(qtheme::ColorScheme::Dark));
	QCOMPARE(engine.accent(), QColor(QStringLiteral("#AABBCC")));
	QVERIFY(!engine.accentFollowsSystem());
}

void ThemeSmokeTest::pack_registerDirectory()
{
	QTemporaryDir tmp;
	QVERIFY(tmp.isValid());
	const QString packPath = tmp.filePath(QStringLiteral("ext.brand.theme.json"));
	QFile f(packPath);
	QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
	f.write(R"({
  "id": "ext.brand",
  "displayName": "Ext Brand",
  "base": "fluent.light",
  "colors": { "palette": { "accent": "#FF00AA" } }
})");
	f.close();

	qtheme::PackRegistry reg;
	QVERIFY(reg.registerBuiltinFluentPacks());
	QCOMPARE(reg.registerPacksInDirectory(tmp.path()), 1);
	QVERIFY(reg.hasPack(QStringLiteral("ext.brand")));
	qtheme::ThemeStore store;
	QVERIFY(reg.materialize(QStringLiteral("ext.brand"), &store, nullptr));
	QCOMPARE(store.color(QStringLiteral("palette"), QStringLiteral("accent")).value, QColor(QStringLiteral("#FF00AA")));
}

void ThemeSmokeTest::style_pushButtonLightDiffersFromDark()
{
	auto* app = qobject_cast<QApplication*>(QCoreApplication::instance());
	QVERIFY(app);
	qtheme::Engine engine;
	engine.apply(app);
	QVERIFY(engine.setAccentFollowSystem(false));
	QVERIFY(engine.setAccent(QColor(QStringLiteral("#0078D4"))));

	QPushButton btn(QStringLiteral("Sample"));
	btn.resize(160, 36);

	QCOMPARE(engine.setColorScheme(qtheme::ColorScheme::Light), qtheme::Error::None);
	btn.ensurePolished();
	const QColor lightBg = btn.grab().toImage().pixelColor(80, 18);

	QCOMPARE(engine.setColorScheme(qtheme::ColorScheme::Dark), qtheme::Error::None);
	btn.ensurePolished();
	const QColor darkBg = btn.grab().toImage().pixelColor(80, 18);

	QVERIFY(lightBg != darkBg);
	QVERIFY(lightBg.lightness() > darkBg.lightness());
}

void ThemeSmokeTest::style_checkBoxCheckedNearAccent()
{
	auto* app = qobject_cast<QApplication*>(QCoreApplication::instance());
	QVERIFY(app);
	qtheme::Engine engine;
	engine.apply(app);
	QCOMPARE(engine.setColorScheme(qtheme::ColorScheme::Light), qtheme::Error::None);
	QVERIFY(engine.setAccentFollowSystem(false));
	const QColor accent(QStringLiteral("#0078D4"));
	QVERIFY(engine.setAccent(accent));

	QCheckBox box(QStringLiteral("On"));
	box.setChecked(true);
	box.resize(120, 28);
	box.ensurePolished();
	const QImage img = box.grab().toImage().convertToFormat(QImage::Format_ARGB32);

	bool found = false;
	for (int y = 0; y < img.height() && !found; ++y)
	{
		for (int x = 0; x < qMin(28, img.width()); ++x)
		{
			const QColor c = img.pixelColor(x, y);
			const int dist = qAbs(c.red() - accent.red()) + qAbs(c.green() - accent.green()) + qAbs(c.blue() - accent.blue());
			if (dist < 100)
			{
				found = true;
				break;
			}
		}
	}
	QVERIFY(found);
}

void ThemeSmokeTest::style_m6MetricsFromPack()
{
	auto store = std::make_shared<qtheme::ThemeStore>();
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentLight), store.get()));
	qtheme::QThemeStyle style(store);
	style.setDpiScale(1.0);
	QCOMPARE(style.pixelMetric(QStyle::PM_ToolBarHandleExtent), 8);
	QCOMPARE(style.pixelMetric(QStyle::PM_ToolBarItemSpacing), 4);
	QCOMPARE(style.pixelMetric(QStyle::PM_ToolBarFrameWidth), 1);
	QCOMPARE(style.pixelMetric(QStyle::PM_ToolTipLabelFrameWidth), 6);
	QCOMPARE(style.pixelMetric(QStyle::PM_SplitterWidth), 6);
	QCOMPARE(style.pixelMetric(QStyle::PM_DockWidgetFrameWidth), 1);
	style.setDpiScale(2.0);
	QCOMPARE(style.pixelMetric(QStyle::PM_ToolTipLabelFrameWidth), 12);
	QCOMPARE(style.pixelMetric(QStyle::PM_SplitterWidth), 12);
}

void ThemeSmokeTest::style_textEditFrameAndStatusMetrics()
{
	auto store = std::make_shared<qtheme::ThemeStore>();
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentLight), store.get()));
	qtheme::QThemeStyle style(store);
	style.setDpiScale(1.0);

	QPlainTextEdit edit;
	QFrame frame;
	frame.setFrameShape(QFrame::StyledPanel);
	QCOMPARE(style.pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, &edit), 1);
	QCOMPARE(style.pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, &frame), 1);

	style.setDpiScale(2.0);
	QCOMPARE(style.pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, &edit), 2);
	QCOMPARE(style.pixelMetric(QStyle::PM_DefaultFrameWidth, nullptr, &frame), 2);
	style.setDpiScale(1.0);

	style.polish(&edit);
	QVERIFY(edit.document());
	QCOMPARE(edit.document()->documentMargin(), 6.0);

	QStatusBar bar;
	style.polish(&bar);
	QCOMPARE(bar.minimumHeight(), 24);
	QCOMPARE(bar.contentsMargins().left(), 4);
	QCOMPARE(bar.contentsMargins().right(), 4);

	style.setDpiScale(2.0);
	style.polish(&bar);
	QCOMPARE(bar.minimumHeight(), 48);
	QCOMPARE(bar.contentsMargins().left(), 8);
}

void ThemeSmokeTest::style_busyProgressDrawsChunk()
{
	// min == max means busy/indeterminate. The style must not paint an empty
	// groove: delegate to the base style so the animated chunk appears.
	auto store = std::make_shared<qtheme::ThemeStore>();
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentLight), store.get()));
	qtheme::QThemeStyle style(store);

	QImage img(120, 24, QImage::Format_ARGB32_Premultiplied);
	img.fill(QColor(255, 0, 255));
	QStyleOptionProgressBar option;
	option.rect = QRect(0, 0, 120, 24);
	option.minimum = 0;
	option.maximum = 0;
	option.progress = 0;
	option.state = QStyle::State_Enabled | QStyle::State_Horizontal;
	{
		QPainter painter(&img);
		style.drawControl(QStyle::CE_ProgressBarContents, &option, &painter, nullptr);
	}
	const QColor center = img.pixelColor(60, 12);
	QVERIFY2(center != QColor(255, 0, 255), "busy progress bar did not paint any chunk");
}

void ThemeSmokeTest::style_missingTokenFallbackNotCached()
{
	// Empty store: button/height is missing, so QThemeStyle must use the
	// per-call fallback (contentsSize.height()). A cache that stores the
	// fallback would return the first widget's height for the second one.
	auto store = std::make_shared<qtheme::ThemeStore>();
	qtheme::QThemeStyle style(store);
	QStyleOptionButton option;
	const int first = style.sizeFromContents(QStyle::CT_PushButton, &option, QSize(100, 20), nullptr).height();
	const int second = style.sizeFromContents(QStyle::CT_PushButton, &option, QSize(100, 80), nullptr).height();
	QVERIFY2(first != second, "missing-token fallback must not be cached across widgets");
}

void ThemeSmokeTest::style_textEditFrameLightDiffersFromDark()
{
	auto lightStore = std::make_shared<qtheme::ThemeStore>();
	auto darkStore = std::make_shared<qtheme::ThemeStore>();
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentLight), lightStore.get()));
	QVERIFY(qtheme::ThemeStore::loadBuiltinPack(QString::fromUtf8(qtheme::kPackFluentDark), darkStore.get()));
	const QColor lightToken = lightStore->color(QStringLiteral("textedit"), QStringLiteral("bg")).value;
	const QColor darkToken = darkStore->color(QStringLiteral("textedit"), QStringLiteral("bg")).value;
	QVERIFY(lightToken != darkToken);

	auto paintFrame = [](const std::shared_ptr<qtheme::ThemeStore>& store) -> QColor
	{
		qtheme::QThemeStyle style(store);
		QPlainTextEdit edit;
		edit.resize(120, 48);
		QPixmap pm(120, 48);
		pm.fill(Qt::magenta);
		QPainter painter(&pm);
		QStyleOptionFrame opt;
		opt.initFrom(&edit);
		opt.rect = QRect(0, 0, 120, 48);
		opt.frameShape = QFrame::StyledPanel;
		opt.state |= QStyle::State_Enabled;
		style.drawPrimitive(QStyle::PE_Frame, &opt, &painter, &edit);
		painter.end();
		return pm.toImage().pixelColor(4, 4);
	};

	const QColor lightPx = paintFrame(lightStore);
	const QColor darkPx = paintFrame(darkStore);
	QVERIFY(lightPx != darkPx);
	QVERIFY(lightPx.lightness() > darkPx.lightness());
}

QTEST_MAIN(ThemeSmokeTest)
#include "test_smoke.moc"
