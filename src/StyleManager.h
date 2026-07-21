#pragma once

#include <QString>

class StyleManager
{
public:
    enum Theme {
        DarkTheme = 0,
        LightTheme = 1
    };

    static StyleManager& instance();

    bool loadStyleSheet(Theme theme = DarkTheme);
    void applyTheme(Theme theme);
    QString styleSheet() const;
    Theme currentTheme() const { return m_currentTheme; }

    static QString themeName(Theme theme);

private:
    StyleManager();
    ~StyleManager();
    StyleManager(const StyleManager&) = delete;
    StyleManager& operator=(const StyleManager&) = delete;

    QString resolveThemePath(const QString &fileName) const;

    QString m_styleSheet;
    Theme m_currentTheme = DarkTheme;
};
