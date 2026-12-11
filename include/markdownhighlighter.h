#pragma once

#include <QSyntaxHighlighter>
#include <QRegularExpression>
#include <QTextCharFormat>
#include <QTextBlock>
#include <vector>

// Markdown syntax highlighter.
class MarkdownHighlighter : public QSyntaxHighlighter
{
    Q_OBJECT

public:
    // Color palettes available for the highlighting.
    enum class Theme { Light, Dark };

    explicit MarkdownHighlighter(QTextDocument *parent = nullptr);

    void setTheme(Theme theme);

protected:
    void highlightBlock(const QString &text) override;

private:
    // A regular expression and the format applied to every match of it.
    struct HighlightRule {
        QRegularExpression pattern;
        QTextCharFormat format;
    };

    void applyTheme();

    // Inline and per-line rules.
    std::vector<HighlightRule> m_rules;
    Theme m_theme = Theme::Dark;

    QTextCharFormat m_codeBlockFormat;
    QRegularExpression m_codeFenceExpression;

    QTextCharFormat m_tableHeaderFormat;
    QTextCharFormat m_tableSeparatorFormat;
    QTextCharFormat m_tablePipeFormat;
    QRegularExpression m_tableSeparatorExpression;
};
