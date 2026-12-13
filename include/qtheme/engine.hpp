#ifndef __QTHEME_ENGINE_ENGINE_H__
#define __QTHEME_ENGINE_ENGINE_H__

#include "settings.hpp"
#include "store.hpp"
#include "theme_style.hpp"
#include "types.hpp"

#include <QColor>
#include <QObject>
#include <QStringList>
#include <qtheme/qtheme_export.hpp>

#include <memory>

class QApplication;
class QEvent;
class QGuiApplication;
class QSettings;

namespace qtheme
{
	class PackRegistry;

	/// Process-wide theme orchestrator: packs, accent, color scheme, QThemeStyle, preferences.
	class QTE_EXPORT Engine final : public QObject
	{
		Q_OBJECT
	public:
		explicit Engine(QObject* parent = nullptr);
		~Engine() override;

		void apply(QApplication* app, bool clearStyleSheets = true);

		/// Switch the active pack ("light" / "dark" / "hc" / "highcontrast"
		/// resolve to the built-in Fluent packs). Returns Error::None on
		/// success and the failure reason otherwise — READ THE RETURN VALUE:
		/// lastError() is no longer the failure signal for this method.
		[[nodiscard]] Error switchPack(const QString& name, bool force = false);
		[[nodiscard]] QString currentPack() const
		{
			return m_currentPack;
		}
		/// Diagnostic error of the last failing pack operation (register /
		/// materialize). NOT the failure signal of switchPack() /
		/// setColorScheme() — those return their Error directly (Phase 2a).
		[[nodiscard]] Error lastError() const
		{
			return m_lastError;
		}

		/// Apply a color scheme (System resolves via the OS appearance).
		/// Returns Error::None on success and the failure reason otherwise —
		/// read the return value; see the switchPack() note about lastError().
		[[nodiscard]] Error setColorScheme(ColorScheme scheme, bool force = false);
		[[nodiscard]] ColorScheme colorScheme() const
		{
			return m_colorScheme;
		}

		bool setAccent(const QColor& accent);
		bool setAccentFollowSystem(bool follow);
		[[nodiscard]] QColor accent() const
		{
			return m_accent;
		}
		[[nodiscard]] bool accentFollowsSystem() const
		{
			return m_accentFollowSystem;
		}

		/// When true (default), ColorScheme::System prefers fluent.hc if the OS high-contrast mode is on.
		void setFollowOsHighContrast(bool follow);
		[[nodiscard]] bool followOsHighContrast() const
		{
			return m_followOsHighContrast;
		}

		bool registerPack(const QString& pathOrQrc);
		/// Append a directory to scan for `*.theme.json` extension packs.
		void addPackSearchPath(const QString& dir);
		[[nodiscard]] QStringList packSearchPaths() const
		{
			return m_packSearchPaths;
		}
		/// Register packs from all search paths. Returns total newly attempted registrations.
		int scanPackSearchPaths();
		[[nodiscard]] QStringList registeredPacks() const;

		/// Snapshot / restore appearance (pack, scheme, accent, pack paths).
		[[nodiscard]] AppearancePrefs appearancePrefs() const;
		bool applyAppearancePrefs(const AppearancePrefs& prefs);
		bool savePreferences(QSettings* settings = nullptr) const;
		bool loadPreferences(QSettings* settings = nullptr);
		void setAutoSavePreferences(bool enable);
		[[nodiscard]] bool autoSavePreferences() const
		{
			return m_autoSavePreferences;
		}

		/// Read-only view of the active store. Writes go through Engine (setAccent /
		/// switchPack / setColorScheme); the facade must not let callers mutate the
		/// table behind the engine's back.
		[[nodiscard]] const ThemeStore* store() const
		{
			return m_store.get();
		}
		[[nodiscard]] QThemeStyle* style() const
		{
			return m_style;
		}
		[[nodiscard]] PackRegistry* packRegistry() const
		{
			return m_packs.get();
		}
		[[deprecated("Use packRegistry()")]] [[nodiscard]] PackRegistry* packs() const
		{
			return packRegistry();
		}

		static void setDefault(Engine* engine);
		static Engine* defaultEngine();

	protected:
		bool eventFilter(QObject* watched, QEvent* event) override;

	signals:
		void packChanged(const QString& previous, const QString& current);
		void accentChanged(const QColor& accent);
		void colorSchemeChanged();
		/// Emitted when logical DPI scale applied to QThemeStyle changes (1.0 = 96 DPI).
		void dpiScaleChanged(qreal scale);

	private slots:
		void onOsPaletteChanged();
		void onOsColorSchemeChanged(Qt::ColorScheme scheme);
		void onAutoSavePreferences();

	private:
		void refreshUi();
		bool rebuildStore(const QString& packId, bool force);
		bool applyPack(const QString& packId, ColorScheme scheme, bool force);
		[[nodiscard]] QString packIdForScheme(ColorScheme scheme) const;
		void applyAccentToStore();
		void installOsHooks(QGuiApplication* app);
		void syncFromOsAppearance(bool forcePackReload);
		void updateDpiScale();

		std::shared_ptr<ThemeStore> m_store;
		std::unique_ptr<PackRegistry> m_packs;
		QThemeStyle* m_style = nullptr;
		QString m_currentPack;
		ColorScheme m_colorScheme = ColorScheme::Light;
		QColor m_accent;
		bool m_accentFollowSystem = true;
		bool m_followOsHighContrast = true;
		bool m_osHooksInstalled = false;
		bool m_syncingFromOs = false;
		bool m_autoSavePreferences = false;
		bool m_loadingPreferences = false;
		QStringList m_packSearchPaths;
		QStringList m_extraPackFiles;
		Error m_lastError = Error::None;
		bool m_inited = false;
	};
} // namespace qtheme

#endif // __QTHEME_ENGINE_ENGINE_H__
