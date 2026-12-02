#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QHash>
#include <QObject>
#include <QProcess>
#include <QStringList>
#include <QTimer>

// The Omarchy theme, live: the window's colors come from the theme's
// colors.toml, its corners from Hyprland's rounding, and the "Omarchy theme"
// lighting from the same palette.
class Theme : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString accentForeground READ accentForeground NOTIFY changed)
    Q_PROPERTY(int radius READ radius NOTIFY changed)
    Q_PROPERTY(bool dark READ dark NOTIFY changed)

    // Surfaces, from the window down to the most raised.
    Q_PROPERTY(QColor background READ background NOTIFY changed)
    Q_PROPERTY(QColor sunken READ sunken NOTIFY changed)
    Q_PROPERTY(QColor darkest READ darkest NOTIFY changed)
    Q_PROPERTY(QColor surface READ surface NOTIFY changed)
    Q_PROPERTY(QColor raised READ raised NOTIFY changed)
    Q_PROPERTY(QColor border READ border NOTIFY changed)
    Q_PROPERTY(QColor borderStrong READ borderStrong NOTIFY changed)
    Q_PROPERTY(QColor selection READ selection NOTIFY changed)

    // Text, from headings down to hints.
    Q_PROPERTY(QColor textStrong READ textStrong NOTIFY changed)
    Q_PROPERTY(QColor text READ text NOTIFY changed)
    Q_PROPERTY(QColor textMuted READ textMuted NOTIFY changed)
    Q_PROPERTY(QColor textFaint READ textFaint NOTIFY changed)

    // States.
    Q_PROPERTY(QColor danger READ danger NOTIFY changed)
    Q_PROPERTY(QColor dangerText READ dangerText NOTIFY changed)
    Q_PROPERTY(QColor dangerSurface READ dangerSurface NOTIFY changed)
    Q_PROPERTY(QColor dangerBorder READ dangerBorder NOTIFY changed)
    Q_PROPERTY(QColor infoSurface READ infoSurface NOTIFY changed)

    // The theme's own colors, in hue order, and its window-border gradient.
    Q_PROPERTY(QStringList palette READ palette NOTIFY changed)
    Q_PROPERTY(QStringList gradient READ gradient NOTIFY changed)

public:
    explicit Theme(const QString &currentDirectory = {}, QObject *parent = nullptr, const QString &hyprctl = {});
    ~Theme() override;

    QString accent() const { return m_accent; }
    QString accentForeground() const;
    int radius() const { return m_radius; }
    bool dark() const { return m_dark; }

    QColor background() const { return color("background"); }
    QColor sunken() const { return color("dark_background"); }
    QColor darkest() const { return color("darker_background"); }
    QColor surface() const { return mix(background(), raised(), 0.5); }
    QColor raised() const { return color("lighter_background"); }
    QColor border() const { return mix(raised(), text(), 0.10); }
    QColor borderStrong() const { return mix(raised(), text(), 0.24); }
    QColor selection() const { return color("selection"); }
    QColor textStrong() const { return color("bright_foreground"); }
    QColor text() const { return color("foreground"); }
    QColor textMuted() const { return mix(text(), background(), 0.36); }
    QColor textFaint() const { return mix(text(), background(), 0.56); }
    QColor danger() const { return color("red"); }
    QColor dangerText() const { return mix(color("bright_red"), textStrong(), 0.3); }
    QColor dangerSurface() const { return mix(background(), danger(), 0.16); }
    QColor dangerBorder() const { return mix(background(), danger(), 0.45); }
    QColor infoSurface() const { return mix(background(), QColor(m_accent), 0.16); }
    QStringList palette() const;
    QStringList gradient() const { return m_gradient; }

    // a blended toward b by t (0 is a, 1 is b).
    Q_INVOKABLE static QColor mix(const QColor &a, const QColor &b, double t);
    // Black or white, whichever reads on the color (WCAG relative luminance).
    Q_INVOKABLE static QString onColor(const QColor &color);

    // The colors the "Omarchy theme" lighting puts on the mouse, one per LED
    // in matrix order (logo, wheel, then the underglow left to right).
    // style is "accent" (every LED the accent), "palette" (the underglow
    // runs through the theme's colors) or "gradient" (the underglow blends
    // along the theme's window-border gradient). vivid drives the LEDs at
    // full strength, since soft theme colors wash out to white on an LED.
    Q_INVOKABLE QStringList ledColors(const QString &style, bool vivid, int count = 13) const;
    static QColor vivid(const QColor &color);

    // The theme's colors by name, as colors.toml spells them, with every
    // name the window uses filled in even for older or partial themes.
    static QHash<QString, QString> readColors(const QString &path);
    static QString readAccent(const QString &path);

signals:
    void changed();
    // Only when the theme's colors change, not its rounding.
    void colorsChanged();

private:
    void reload();
    void refreshRounding();
    QColor color(const QString &name) const { return QColor(m_colors.value(name)); }

    QString m_directory;
    QString m_accent = "#FFD60A";
    QHash<QString, QString> m_colors;
    QStringList m_gradient;
    bool m_dark = true;
    QFileSystemWatcher m_watcher;
    QTimer m_debounce;
    QString m_hyprctl;
    int m_radius = 0;
    QProcess m_roundingProcess;
    QTimer m_roundingPoll, m_roundingTimeout;
};
