#ifndef SETTINGS_H
#define SETTINGS_H

#include "markdownhighlighter.h"

#include <QDialog>
#include <QFont>

namespace Ui {
class Settings;
}

// Configuration dialog: editor theme, font and horizontal-scroll option, with a live
// preview.
class Settings : public QDialog
{
    Q_OBJECT

public:
    explicit Settings(QWidget *parent = nullptr);
    ~Settings();

     QString themeValue() const;
    void setTheme(const QString &selTheme);

    QFont fontValue() const;
    void setFontValue(const QFont &font);

    bool hScrollValue() const;
    void setHScrollValue(bool enabled);

private slots:
    void on_btnCancel_clicked();

    void on_btnSave_clicked();

    void on_comboTheme_currentIndexChanged(int index);

    void on_btnFont_clicked();

private:
    Ui::Settings *ui;
    QString m_selTheme;
    QFont m_font = QFont("Monospace", 11);

    QString m_settingsTheme;
    //QFont m_settingsFont = QFont("Monospace", 11);

    MarkdownHighlighter *m_highlighter = nullptr;
};

#endif // SETTINGS_H
