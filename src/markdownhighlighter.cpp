#include "markdownhighlighter.h"

namespace {

// Block state stored for each line: 1 = the line is a fence or lies inside a fenced code
// block, 0 = normal text.
constexpr int CodeBlockState = 1;

// Position of each rule inside m_rules.
enum RuleIndex {
    HeaderRule = 0,
    BoldRule,
    ItalicRule,
    InlineCodeRule,
    LinkRule,
    QuoteRule,
    ListRule,
    HrRule
};
}

// Builds the highlighter: compiles the patterns once and sets the initial colors.
MarkdownHighlighter::MarkdownHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent)
{
     HighlightRule rule;

    // Heading: 1 to 6 '#' at the start of the line followed by a space; the whole line is
    // highlighted.
    rule.pattern = QRegularExpression(QStringLiteral("^#{1,6}\\s.*"));
    m_rules.push_back(rule);

    // Bold: **text** or __text__.
    rule.pattern = QRegularExpression(QStringLiteral("(\\*\\*|__)(.+?)(\\*\\*|__)"));
    m_rules.push_back(rule);

    // Italic: *text* or _text_.
    rule.pattern = QRegularExpression(
        QStringLiteral("(?<!\\*)\\*(?!\\*)(.+?)(?<!\\*)\\*(?!\\*)|(?<!_)_(?!_)(.+?)(?<!_)_(?!_)"));
    m_rules.push_back(rule);

    // Inline code: `code`.
    rule.pattern = QRegularExpression(QStringLiteral("`[^`]+`"));
    m_rules.push_back(rule);

    // Link: [text](url).
    rule.pattern = QRegularExpression(QStringLiteral("\\[[^\\]]+\\]\\([^\\)]+\\)"));
    m_rules.push_back(rule);

    // Block quote: a line that starts with '> '.
    rule.pattern = QRegularExpression(QStringLiteral("^>\\s.*"));
    m_rules.push_back(rule);

    // List marker: -, * or + (bullets) or a number followed by a dot, at the start of the
    // line.
    rule.pattern = QRegularExpression(QStringLiteral("^\\s*([-*+]|\\d+\\.)\\s"));
    m_rules.push_back(rule);

    // Horizontal rule: a line made only of three or more -, * or _ characters (spaces
    // allowed between them).
    rule.pattern = QRegularExpression(
        QStringLiteral("^\\s*((-\\s*){3,}|(\\*\\s*){3,}|(_\\s*){3,})$"));
    m_rules.push_back(rule);

    // Fence line of a code block: starts with three backticks (a language name after them
    // is allowed).
    m_codeFenceExpression = QRegularExpression(QStringLiteral("^```"));
    // Table separator row, for example |---|:---:|: groups of dashes, with optional colons,
    // separated by pipes.
    m_tableSeparatorExpression = QRegularExpression(
        QStringLiteral("^\\s*\\|?\\s*:?-{1,}:?\\s*(\\|\\s*:?-{1,}:?\\s*)+\\|?\\s*$"));

    applyTheme();
}

// Called by Qt for every line that is new or edited.
void MarkdownHighlighter::highlightBlock(const QString &text)
{
    // 1) Apply every rule: each match gets the format of its rule.
    for (const HighlightRule &rule : m_rules) {
        QRegularExpressionMatchIterator it = rule.pattern.globalMatch(text);
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }

    // 2) Fenced code blocks.
    const bool isFenceLine = m_codeFenceExpression.match(text).hasMatch();

    if (isFenceLine) {
        setFormat(0, text.length(), m_codeBlockFormat);
        setCurrentBlockState(previousBlockState() == CodeBlockState ? 0 : CodeBlockState);
        return;
    } else if (previousBlockState() == CodeBlockState) {
        setFormat(0, text.length(), m_codeBlockFormat);
        setCurrentBlockState(CodeBlockState);
        return;
    } else {
        setCurrentBlockState(0);
    }

    // 3) Tables: a line with at least two '|' is treated as a table row.
    if (text.count(QLatin1Char('|')) >= 2) {
        if (m_tableSeparatorExpression.match(text).hasMatch()) {
            setFormat(0, text.length(), m_tableSeparatorFormat);
        } else {
            const QTextBlock nextBlock = currentBlock().next();
            const bool isHeaderRow = nextBlock.isValid()
                                     && m_tableSeparatorExpression.match(nextBlock.text()).hasMatch();
            if (isHeaderRow) {
                setFormat(0, text.length(), m_tableHeaderFormat);
            }

            static const QRegularExpression pipeExpression(QStringLiteral("\\|"));
            QRegularExpressionMatchIterator it = pipeExpression.globalMatch(text);
            while (it.hasNext()) {
                const QRegularExpressionMatch match = it.next();
                setFormat(match.capturedStart(), match.capturedLength(), m_tablePipeFormat);
            }
        }
    }
}

// Changes the theme and re-highlights the document.
void MarkdownHighlighter::setTheme(Theme theme)
{
    if (m_theme == theme)
        return;

    m_theme = theme;
    applyTheme();
    rehighlight();
}

// Sets the colors and fonts of every format for the current theme.
void MarkdownHighlighter::applyTheme()
{
    const bool dark = (m_theme == Theme::Dark);

    m_rules[HeaderRule].format.setForeground(dark ? QColor("#8ab4f8") : QColor("#1a73e8"));
    m_rules[HeaderRule].format.setFontWeight(QFont::Bold);

    m_rules[BoldRule].format.setFontWeight(QFont::Bold);

    m_rules[ItalicRule].format.setFontItalic(true);

    m_rules[InlineCodeRule].format.setFontFamily(QStringLiteral("Courier New"));
    m_rules[InlineCodeRule].format.setBackground(dark ? QColor("#3c3c3c") : QColor("#f0f0f0"));
    m_rules[InlineCodeRule].format.setForeground(dark ? QColor("#f28b82") : QColor("#c7254e"));

    m_rules[LinkRule].format.setForeground(dark ? QColor("#81c995") : QColor("#0b8043"));
    m_rules[LinkRule].format.setFontUnderline(true);

    m_rules[QuoteRule].format.setForeground(dark ? QColor("#9aa0a6") : QColor("#6a737d"));
    m_rules[QuoteRule].format.setFontItalic(true);

    m_rules[ListRule].format.setForeground(dark ? QColor("#f5c663") : QColor("#e08e0b"));

    m_rules[HrRule].format.setForeground(dark ? QColor("#bbbbbb") : QColor("#8a8a8a"));
    m_rules[HrRule].format.setFontWeight(QFont::Bold);

    m_codeBlockFormat.setFontFamily(QStringLiteral("Courier New"));
    m_codeBlockFormat.setBackground(dark ? QColor("#3c3c3c") : QColor("#f0f0f0"));
    m_codeBlockFormat.setForeground(dark ? QColor("#f28b82") : QColor("#c7254e"));

    m_tableHeaderFormat.setFontWeight(QFont::Bold);
    m_tableHeaderFormat.setForeground(dark ? QColor("#8ab4f8") : QColor("#1a73e8"));

    m_tableSeparatorFormat.setForeground(dark ? QColor("#bbbbbb") : QColor("#8a8a8a"));
    m_tableSeparatorFormat.setFontWeight(QFont::Bold);

    m_tablePipeFormat.setForeground(dark ? QColor("#f5c663") : QColor("#e08e0b"));
    m_tablePipeFormat.setFontWeight(QFont::Bold);
}
