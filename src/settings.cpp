#include "settings.h"
#include "ui_settings.h"
#include "markdownhighlighter.h"


#include <QColorDialog>
#include <QColor>
#include <QDebug>
#include <QFontDialog>

// Builds the dialog: fills the preview with sample Markdown and attaches a syntax
// highlighter to it.
Settings::Settings(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Settings)
{
    ui->setupUi(this);

    // Sample text with every highlighted Markdown element.
    ui->textEdit->setPlainText("Sample Text\r\n"
                               "# Header\r\n"
                               "- Bullet list\r\n"
                               "*Italic text*\r\n"
                               "**Bold text**\r\n\r\n"
                               "> Quoted text\r\n"
                               "> Another line\r\n\r\n"
                               "```\r\n"
                               "Code Block\r\n"
                               "```\r\n\r\n"
                               "`Inline Code`\r\n\r\n"
                               "[Link](https://google.com)");
    ui->textEdit->setEnabled(false);
    ui->textEdit->setFont(m_font);

    m_selTheme = ui->comboTheme->currentText();
    m_highlighter = new MarkdownHighlighter(ui->textEdit->document());
    m_highlighter->setTheme(m_selTheme == QStringLiteral("Dark")
                                ? MarkdownHighlighter::Theme::Dark
                                : MarkdownHighlighter::Theme::Light);
}

// Free the UI object created in the constructor.
Settings::~Settings()
{
    delete ui;
}

// Cancel button: close the dialog without applying anything (exec() returns Rejected).
void Settings::on_btnCancel_clicked()
{
    reject();
}


// Save button: close the dialog accepting the changes (exec() returns Accepted).
void Settings::on_btnSave_clicked()
{
    accept();
}


// Returns the selected theme.
QString Settings::themeValue() const
{
    return m_selTheme;
}

// Called by MainWindow before showing the dialog: selects the current theme in the combo
// box and paints the preview with its colors.
void Settings::setTheme(const QString &selTheme)
{
     m_selTheme = selTheme;
    // Select the matching combo box item.
    if (!m_selTheme.isEmpty()) {
        if (m_selTheme == "Light"){
            ui->comboTheme->setCurrentIndex(1);
        } else {
            ui->comboTheme->setCurrentIndex(0);
        }
    }
    if (m_selTheme == "Dark") {
        QPalette pal = ui->textEdit->palette();
        pal.setColor(QPalette::Base, QColor("#272f30"));
        pal.setColor(QPalette::Text, QColor("#ffffff"));
        pal.setColor(QPalette::PlaceholderText, QColor("#939798"));
        ui->textEdit->setPalette(pal);
    } else {
        QPalette pal = ui->textEdit->palette();
        pal.setColor(QPalette::Base, QColor("#FFFFFF"));
        pal.setColor(QPalette::Text, QColor("#000000"));
        pal.setColor(QPalette::PlaceholderText, QColor("#272f30"));
        ui->textEdit->setPalette(pal);
    }


}


// Runs when the user picks another theme in the combo box: updates the preview colors and
// the syntax highlighter immediately.
void Settings::on_comboTheme_currentIndexChanged(int index)
{
    m_selTheme = ui->comboTheme->currentText();

    if (m_selTheme == "Dark") {
        QPalette pal = ui->textEdit->palette();
        pal.setColor(QPalette::Base, QColor("#272f30"));
        pal.setColor(QPalette::Text, QColor("#ffffff"));
        pal.setColor(QPalette::PlaceholderText, QColor("#939798"));
        ui->textEdit->setPalette(pal);
    } else {
        QPalette pal = ui->textEdit->palette();
        pal.setColor(QPalette::Base, QColor("#FFFFFF"));
        pal.setColor(QPalette::Text, QColor("#000000"));
        pal.setColor(QPalette::PlaceholderText, QColor("#272f30"));
        ui->textEdit->setPalette(pal);
    }

    m_settingsTheme = m_selTheme;

    m_highlighter->setTheme(m_settingsTheme == QStringLiteral("Dark")
                                ? MarkdownHighlighter::Theme::Dark
                                : MarkdownHighlighter::Theme::Light);

}

// Returns the chosen font.
QFont Settings::fontValue() const
{
    return m_font;
}

// Stores the font and shows it in the preview.
void Settings::setFontValue(const QFont &font)
{
    m_font = font;
    ui->textEdit->setFont(m_font);
}

// Opens the standard font dialog, starting from the current font.
void Settings::on_btnFont_clicked()
{
    bool ok = false;
    QFont selectedFont = QFontDialog::getFont(&ok, m_font, this);

    if (ok) {
        m_font = selectedFont;
        ui->textEdit->setFont(m_font);
    } else {
        qDebug() << "Font selection cancelled";
    }
}

// Returns whether the horizontal scroll option is checked.
bool Settings::hScrollValue() const
{
    return ui->checkHScroll->isChecked();
}

// Checks or unchecks the horizontal scroll option.
void Settings::setHScrollValue(bool enabled)
{
    ui->checkHScroll->setChecked(enabled);
}
