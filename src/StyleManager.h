#pragma once

#include <QString>

class StyleManager
{
public:
    static StyleManager& instance();

    bool loadStyleSheet();
    QString styleSheet() const;
    QString styleFilePath() const;

private:
    StyleManager();
    ~StyleManager();
    StyleManager(const StyleManager&) = delete;
    StyleManager& operator=(const StyleManager&) = delete;

    QString m_styleSheet;
};