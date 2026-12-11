#pragma once

#include <QMainWindow>
#include <QTreeWidgetItem>
#include <QTimer>

#include "databasemanager.h"
#include "markdownhighlighter.h"
// Forward declaration: the full definition is only needed in mainwindow.cpp.
class QActionGroup;

namespace Ui {
class MainWindow;
}

// Main window: note tree on the left, title field and editor / HTML viewer on the right.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;





protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onTreeItemSelectionChanged();
    void onTreeContextMenuRequested(const QPoint &pos);
    void onNewRootNote();
    void onNewChildNote();
    void onDeleteNote();
    void onTitleEdited();
    void onToggleView();
    void onEditorTextChanged();
    void onTreeReordered();
    void onSearchTextChanged(const QString &text);
    void onExportMarkdown();
    void onExportHtml();
    void styleRenderedMarkdown();
    void onAutosaveTimeout();
    // Slots connected automatically by name (on_<action>_triggered) to the menu and toolbar
    // actions of mainwindow.ui.
    void on_actionAdd_Root_Note_triggered();
    void on_actionAdd_Child_Note_triggered();
    void on_actionDelete_Note_triggered();
    void on_actionExport_HTML_triggered();
    void on_actionExport_Markdown_triggered();
    void on_actionAbout_triggered();
    void on_actionSettings_triggered();
    void saveSettings();
    void loadSettings();
    void setTheme(const QString &theme);



private:
    void connectSignals();
    void loadTreeFromDatabase();
    void loadChildrenIntoItem(QTreeWidgetItem *parentItem, int parentId);
    void saveCurrentNote();
    void loadNoteIntoEditor(int noteId);
    QTreeWidgetItem *createTreeItem(const NoteItem &note);

    void selectNoteInTree(int noteId);
    QTreeWidgetItem *findTreeItemByNoteId(QTreeWidgetItem *item, int noteId) const;

    void syncTreeOrderToDatabase();
    void syncItemAndChildren(QTreeWidgetItem *item, int parentId, int position);
    bool filterTreeItem(QTreeWidgetItem *item, const QSet<int> &matchingIds);
    void exportNote(bool asHtml);
    void updateToggleButton();
    void fixToggleButtonWidth();

    void setupMarkdownToolbar();
    void updateFormatActions();
    void wrapSelection(const QString &prefix, const QString &suffix, const QString &placeholder);
    void prefixSelectedLines(const QString &prefix, bool numbered = false);
    void setHeading(int level);
    void insertLink();
    void insertCodeBlock();
    void insertHorizontalRule();
    void insertTable();
    // Groups all formatting actions so they can be enabled or disabled together.
    QActionGroup *m_formatGroup = nullptr;

    QTimer *m_autosaveTimer = nullptr;

    Ui::MainWindow *ui;
    DatabaseManager m_db;

    // Id of the note open in the editor, or -1 if there is none.
    int m_currentNoteId = -1;
    // True while the rendered HTML view is shown instead of the editor.
    bool m_htmlMode = false;
    // True when the editor has changes that are not saved yet.
    bool m_dirty = false;
    // True while a note is being loaded, so that loading is not mistaken for a user edit.
    bool m_loadingNote = false;

    QString m_settingsTheme;
    QFont m_settingsFont = QFont("Monospace", 11);

    MarkdownHighlighter *m_highlighter = nullptr;

    void applyHorizontalScroll();
    bool m_settingsHScroll = false;


};
