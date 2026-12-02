#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QElapsedTimer>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantMap>

#include "inputlistener.h"
#include "razerdevice.h"
#include "remapper.h"

class Theme;

// The app's state: the active profile, the macros, undo history, and the job
// of pushing every change to the mouse (through OpenRazer) and to the button
// remapper (through input-remapper) as soon as it's made.
class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(RazerDevice *device READ device CONSTANT)
    Q_PROPERTY(Remapper *remapper READ remapper CONSTANT)
    Q_PROPERTY(QVariantMap profile READ profile NOTIFY profileChanged)
    Q_PROPERTY(QString activeProfile READ activeProfile NOTIFY profileChanged)
    Q_PROPERTY(QStringList profiles READ profiles NOTIFY profileChanged)
    Q_PROPERTY(QVariantList macros READ macros NOTIFY profileChanged)
    Q_PROPERTY(QVariantList buttons READ buttons NOTIFY profileChanged)
    Q_PROPERTY(QVariantList lightingPresets READ lightingPresets NOTIFY profileChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
    Q_PROPERTY(bool learning READ learning NOTIFY learningChanged)
    Q_PROPERTY(QString learnError READ learnError NOTIFY learningChanged)
    Q_PROPERTY(bool themeHook READ themeHook NOTIFY themeHookChanged)

public:
    explicit Backend(Theme *theme = nullptr, const QString &configPath = {}, QObject *parent = nullptr,
                     RazerDevice *device = nullptr, Remapper *remapper = nullptr);
    ~Backend() override;

    RazerDevice *device() const { return m_device; }
    Remapper *remapper() const { return m_remapper; }
    QVariantMap profile() const { return m_profile.toVariantMap(); }
    QJsonObject profileJson() const { return m_profile; }
    QString activeProfile() const { return m_doc.value("activeProfile").toString(); }
    QStringList profiles() const;
    QVariantList macros() const { return m_doc.value("macros").toArray().toVariantList(); }
    QVariantList buttons() const;
    // The user's presets, then the built-in ones, each with "active" set when the
    // current lighting is exactly that preset.
    QVariantList lightingPresets() const;
    QJsonArray lightingPresetsJson() const;
    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    bool learning() const { return m_listener.listening(); }
    QString learnError() const { return m_learnError; }
    bool themeHook() const;

    // Changes one setting of the active profile ("lighting.mode",
    // "dpi.stages", ...), saves it, and applies it to the mouse.
    Q_INVOKABLE void set(const QString &path, const QVariant &value);
    Q_INVOKABLE void setLed(int index, const QString &color);
    Q_INVOKABLE void selectStage(int stage);
    Q_INVOKABLE void cycleStage(int step = 1);
    // hypershift: the binding for while the Hypershift button is held.
    Q_INVOKABLE void setBinding(const QString &input, const QVariantMap &binding, bool hypershift = false);
    // The button to hold for Hypershift, or empty for none.
    Q_INVOKABLE void setHypershiftButton(const QString &input);
    // Let OmaRazer remap the trigger, DPI and scroll-mode buttons.
    Q_INVOKABLE void setTakeOverButtons(bool on);
    Q_INVOKABLE void forgetButton(const QString &input);

    Q_INVOKABLE QString saveMacro(const QVariantMap &macro);
    Q_INVOKABLE void deleteMacro(const QString &id);

    // Lighting presets belong to one effect and are shared by all profiles.
    // Saving under a name the effect already has replaces that preset.
    Q_INVOKABLE QString saveLightingPreset(const QString &name);
    Q_INVOKABLE bool applyLightingPreset(const QString &id);
    Q_INVOKABLE void deleteLightingPreset(const QString &id);

    Q_INVOKABLE bool switchProfile(const QString &name);
    Q_INVOKABLE bool newProfile(const QString &name, bool copyCurrent = true);
    Q_INVOKABLE bool renameProfile(const QString &from, const QString &to);
    Q_INVOKABLE bool deleteProfile(const QString &name);

    Q_INVOKABLE void undo();
    Q_INVOKABLE void redo();

    // Everything in the active profile, to the mouse and the remapper.
    Q_INVOKABLE bool applyAll(bool wait = false);
    Q_INVOKABLE bool applyLighting();
    bool applyDevice();
    // Lights one LED so the user can see which one a dot on screen is.
    Q_INVOKABLE void identifyLed(int index);
    // The colors the "Omarchy theme" lighting puts on the LEDs right now.
    QStringList themeLedColors() const;
    Q_INVOKABLE void endIdentify();

    Q_INVOKABLE void startLearning();
    Q_INVOKABLE void stopLearning();

    Q_INVOKABLE QString keyName(int nativeScanCode) const;
    Q_INVOKABLE QString keyLabel(const QString &name) const;
    Q_INVOKABLE QString describeBinding(const QVariantMap &binding) const;
    Q_INVOKABLE QString describeStep(const QVariantMap &step) const;
    Q_INVOKABLE QStringList commonKeys() const;

    Q_INVOKABLE bool setThemeHook(bool enabled);
    QString themeHookPath() const;

    QJsonObject document() const { return m_doc; }

signals:
    void profileChanged();
    void historyChanged();
    void learningChanged();
    void learned(const QString &input);
    void themeHookChanged();
    void message(const QString &text);

private:
    void load();
    void commit(const QJsonObject &doc, const QString &coalesceKey = {});
    void restore(const QJsonObject &doc);
    void applyDifferences(const QJsonObject &before, const QJsonObject &after, const QJsonArray &macrosBefore);
    bool applySection(const QString &section);
    bool applyButtons(bool wait = false);
    QJsonObject activeProfileFrom(const QJsonObject &doc) const;
    void syncFromDevice();
    void deviceWoke();
    void takePendingSnapshot();
    // Starts, updates or stops the background animation for the lighting.
    // Starts, updates or stops the background service (lightingservice.h)
    // for the profile's lighting and driver mode.
    void driveService();

    Theme *m_theme;
    QString m_path;
    RazerDevice *m_device;
    Remapper *m_remapper;
    InputListener m_listener;
    QString m_learnError;
    QJsonObject m_doc;
    QJsonObject m_profile;
    QList<QJsonObject> m_undo, m_redo;
    QString m_lastCoalesceKey;
    QElapsedTimer m_lastCommit;
    QTimer m_saveTimer;
    QFileSystemWatcher m_fileWatcher;
    QTimer m_reloadTimer;
    void watchFile();
    QTimer m_liveTimer;
    bool m_identifying = false;
    QElapsedTimer m_serviceStarted;
};
