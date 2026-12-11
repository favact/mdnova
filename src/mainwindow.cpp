#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "notetreewidget.h"
#include "markdownhighlighter.h"
#include "about.h"
#include "settings.h"


#include <QMenu>
#include <QAction>
#include <QInputDialog>
#include <QMessageBox>
#include <QCloseEvent>
#include <QStandardPaths>
#include <QDir>
#include <QSet>
#include <functional>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QTextDocument>
#include <QDialog>
#include <QSettings>
#include <QFont>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextFragment>
#include <QFileInfo>
#include <QActionGroup>
#include <QToolButton>
#include <QRegularExpression>


// Builds the main window: sets up the UI and the toolbar, opens the database, loads the
// notes and restores the saved settings.
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

   
    fixToggleButtonWidth();

    // Sets the button width again, from the text width plus the icon width and 28 px of
    // padding. This replaces the width set by fixToggleButtonWidth() above.
    const QFontMetrics fm(ui->toggleButton->font());
    const int textWidth = qMax(fm.horizontalAdvance("View HTML"),
                               fm.horizontalAdvance("View text"));
    ui->toggleButton->setFixedWidth(textWidth + ui->toggleButton->iconSize().width() + 28);

    // Connect Copy, Cut and Paste to the editor (only when Qt was built with clipboard
    // support).
#if QT_CONFIG(clipboard)
    connect(ui->textEditor, &QPlainTextEdit::copyAvailable, ui->actionCopy, &QAction::setEnabled);
    connect(ui->textEditor, &QPlainTextEdit::copyAvailable, ui->actionCut,  &QAction::setEnabled);
    connect(ui->actionCopy,  &QAction::triggered, ui->textEditor, &QPlainTextEdit::copy);
    connect(ui->actionCut,   &QAction::triggered, ui->textEditor, &QPlainTextEdit::cut);
    connect(ui->actionPaste, &QAction::triggered, ui->textEditor, &QPlainTextEdit::paste);

    ui->actionCopy->setEnabled(false);
    ui->actionCut->setEnabled(false);
#else
    ui->actionCut->setEnabled(false);
    ui->actionCopy->setEnabled(false);
    ui->actionPaste->setEnabled(false);
#endif

    setupMarkdownToolbar();

    m_autosaveTimer = new QTimer(this);
    m_autosaveTimer->setSingleShot(true);
    m_autosaveTimer->setInterval(2000);
    connect(m_autosaveTimer, &QTimer::timeout, this, &MainWindow::onAutosaveTimeout);

    ui->splitter->setSizes({250, 650});

    ui->splitter->setStretchFactor(0, 0);
    ui->splitter->setStretchFactor(1, 1);

    const QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    const QString dbPath = dataDir + "/mdnova.db";

    if (!m_db.openDatabase(dbPath))
        QMessageBox::critical(this, "Error", "The database could not be opened.");


    // Connect the signals, fill the tree, and only then load the settings: restoring the
    // last open note needs the tree to exist.
    connectSignals();
    loadTreeFromDatabase();
    loadSettings();

    m_highlighter = new MarkdownHighlighter(ui->textEditor->document());
    m_highlighter->setTheme(m_settingsTheme == QStringLiteral("Dark")
                                ? MarkdownHighlighter::Theme::Dark
                                : MarkdownHighlighter::Theme::Light);

    ui->textEditor->setFont(m_settingsFont);

    ui->htmlViewer->setOpenExternalLinks(true);

    if ( m_currentNoteId == -1) {
        ui->titleEdit->setEnabled(false);
        ui->textEditor->setEnabled(false);
        ui->toggleButton->setEnabled(false);
    }

    updateFormatActions();

}

// Close the database and free the UI.
MainWindow::~MainWindow()
{
    m_db.closeDatabase();
    delete ui;
}

// Connects the signals that are not connected automatically. (Slots named
// on_<object>_<signal> are connected by Qt itself.)
void MainWindow::connectSignals()
{
    connect(ui->treeWidget, &QTreeWidget::itemSelectionChanged,
            this, &MainWindow::onTreeItemSelectionChanged);
    connect(ui->treeWidget, &QTreeWidget::customContextMenuRequested,
            this, &MainWindow::onTreeContextMenuRequested);
    connect(ui->titleEdit, &QLineEdit::editingFinished,
            this, &MainWindow::onTitleEdited);
    // connect(ui->toggleButton, &QToolButton::clicked,
    //         this, &MainWindow::onToggleView);
    connect(ui->toggleButton, &QAbstractButton::clicked,
            this, &MainWindow::onToggleView);
    connect(ui->textEditor, &QPlainTextEdit::textChanged,
            this, &MainWindow::onEditorTextChanged);
    connect(ui->treeWidget, &NoteTreeWidget::itemsReordered,
            this, &MainWindow::onTreeReordered);
    connect(ui->searchEdit, &QLineEdit::textChanged, this, &MainWindow::onSearchTextChanged);
}

// Fixes the width of the view button to the wider of its two possible texts, so the button
// does not change size when it is toggled.
void MainWindow::fixToggleButtonWidth()
{
    ui->toggleButton->setIconSize(QSize(24, 24));
    updateToggleButton();

    int maxWidth = 0;
    for (const QString &text : {QStringLiteral("View HTML"), QStringLiteral("View text")}) {
        ui->toggleButton->setText(text);
        maxWidth = qMax(maxWidth, ui->toggleButton->sizeHint().width());
    }
    ui->toggleButton->setFixedWidth(maxWidth);

    updateToggleButton();
}

// Saves the user settings to an .ini file (QSettings, user scope): theme, font, horizontal
// scroll option, window geometry, splitter sizes and the last open note.
void MainWindow::saveSettings()
{
    QSettings settings(QSettings::IniFormat, QSettings::UserScope, "MDNova", "MDNova");
    settings.setValue("editor/Theme", m_settingsTheme);
    settings.setValue("editor/font", m_settingsFont.toString());
    settings.setValue("editor/horizontalScroll", m_settingsHScroll);
    settings.setValue("window/geometry", window()->saveGeometry());
    settings.setValue("state/lastNoteId", m_currentNoteId);
    QVariantList sizes;
    for (int size : ui->splitter->sizes())
        sizes.append(size);
    settings.setValue("window/splitterSizes", sizes);
}

// Reads the saved settings and applies them.
void MainWindow::loadSettings()
{
    QSettings settings(QSettings::IniFormat, QSettings::UserScope, "MDNova", "MDNova");
    // Always pass a default to value(): without it, a missing key returns an empty value
    // that would replace the default.
    m_settingsTheme = settings.value("editor/Theme", "Dark").toString();
    if (m_settingsTheme.isEmpty())
        m_settingsTheme = "Dark";
    if (settings.contains("window/geometry")){
        MainWindow::restoreGeometry(settings.value("window/geometry").toByteArray());
    } else {
        resize(900, 600);
    }

    const QString fontStr = settings.value("editor/font").toString();
    if (!fontStr.isEmpty())
        m_settingsFont.fromString(fontStr);

    m_settingsHScroll = settings.value("editor/horizontalScroll", false).toBool();
    applyHorizontalScroll();

    setTheme(m_settingsTheme);


    const int lastNoteId = settings.value("state/lastNoteId", -1).toInt();
    if (lastNoteId != -1)
        selectNoteInTree(lastNoteId);

    const QVariantList sizes = settings.value("window/splitterSizes").toList();
    if (!sizes.isEmpty()) {
        QList<int> splitterSizes;
        splitterSizes.reserve(sizes.size());
        for (const QVariant &v : sizes)
            splitterSizes.append(v.toInt());
        ui->splitter->setSizes(splitterSizes);
    }
}

// Applies the theme ("Dark" or "Light") to the editor and the HTML viewer using QPalette
// (background and text colors). A palette is used instead of a style sheet so the widgets
// keep their native look and scrollbars.
void MainWindow::setTheme(const QString &theme){
    if (theme == "Dark") {
        QPalette pal = ui->textEditor->palette();
        pal.setColor(QPalette::Base, QColor("#272f30"));
        pal.setColor(QPalette::Text, QColor("#ffffff"));
        pal.setColor(QPalette::PlaceholderText, QColor("#939798"));
        ui->textEditor->setPalette(pal);
        //setBreezeTheme(BreezeTheme::Dark);
    } else {
        QPalette pal = ui->textEditor->palette();
        pal.setColor(QPalette::Base, QColor("#FFFFFF"));
        pal.setColor(QPalette::Text, QColor("#000000"));
        pal.setColor(QPalette::PlaceholderText, QColor("#272f30"));
        ui->textEditor->setPalette(pal);
        //setBreezeTheme(BreezeTheme::Light);
    }


    if (theme == "Dark") {
        QPalette palHtml = ui->htmlViewer->palette();
        palHtml.setColor(QPalette::Base, QColor("#272f30"));
        palHtml.setColor(QPalette::Text, QColor("#ffffff"));
        ui->htmlViewer->setPalette(palHtml);
        //setBreezeTheme(BreezeTheme::Dark);
    } else {
        QPalette palHtml = ui->htmlViewer->palette();
        palHtml.setColor(QPalette::Base, QColor("#ffffff"));
        palHtml.setColor(QPalette::Text, QColor("#000000"));
        ui->htmlViewer->setPalette(palHtml);
        //setBreezeTheme(BreezeTheme::Light);
    }
}


// Rebuilds the tree from the database: first the root notes (parent_id = -1), then their
// children recursively.
void MainWindow::loadTreeFromDatabase()
{
    ui->treeWidget->clear();

    const QVector<NoteItem> roots = m_db.getChildren(-1);
    for (const NoteItem &note : roots) {
        QTreeWidgetItem *item = createTreeItem(note);
        ui->treeWidget->addTopLevelItem(item);
        loadChildrenIntoItem(item, note.id);
    }
}

// Adds the children of parentId under parentItem, then repeats for each child (recursive).
void MainWindow::loadChildrenIntoItem(QTreeWidgetItem *parentItem, int parentId)
{
    const QVector<NoteItem> children = m_db.getChildren(parentId);
    for (const NoteItem &note : children) {
        QTreeWidgetItem *item = createTreeItem(note);
        parentItem->addChild(item);
        loadChildrenIntoItem(item, note.id);
    }
}

// Creates a tree item for a note: the title is the text, the note id is hidden in
// Qt::UserRole (to find the note later) and a note icon is set.
QTreeWidgetItem *MainWindow::createTreeItem(const NoteItem &note)
{
    auto *item = new QTreeWidgetItem();
    item->setText(0, note.title);
    item->setData(0, Qt::UserRole, note.id);
    item->setIcon(0, QIcon(":/icons/images/icon-note.svg"));
    return item;
}

// Searches this item and its descendants for the one that holds noteId.
QTreeWidgetItem *MainWindow::findTreeItemByNoteId(QTreeWidgetItem *item, int noteId) const
{
    if (item->data(0, Qt::UserRole).toInt() == noteId)
        return item;

    for (int i = 0; i < item->childCount(); ++i) {
        if (QTreeWidgetItem *found = findTreeItemByNoteId(item->child(i), noteId))
            return found;
    }
    return nullptr;
}

// Selects the tree item of a note. setCurrentItem() triggers onTreeItemSelectionChanged(),
// which loads the note. The tree must already be loaded.
void MainWindow::selectNoteInTree(int noteId)
{
    for (int i = 0; i < ui->treeWidget->topLevelItemCount(); ++i) {
        QTreeWidgetItem *topItem = ui->treeWidget->topLevelItem(i);
        QTreeWidgetItem *found = findTreeItemByNoteId(topItem, noteId);

        if (found) {
            QTreeWidgetItem *parent = found->parent();
            while (parent) {
                parent->setExpanded(true);
                parent = parent->parent();
            }

            ui->treeWidget->setCurrentItem(found);
            ui->treeWidget->scrollToItem(found);
            return;
        }
    }
}

// Runs whenever the selection changes. The note that was open is saved first; then the
// editor is either cleared and disabled (nothing selected) or loaded with the new note.
void MainWindow::onTreeItemSelectionChanged()
{
    saveCurrentNote();

    const QList<QTreeWidgetItem *> selected = ui->treeWidget->selectedItems();
    if (selected.isEmpty()) {
        m_currentNoteId = -1;
        updateFormatActions();
        ui->titleEdit->clear();
        ui->textEditor->clear();
        ui->titleEdit->setEnabled(false);
        ui->textEditor->setEnabled(false);
        ui->toggleButton->setEnabled(false);
        return;
    }

    const int noteId = selected.first()->data(0, Qt::UserRole).toInt();
    loadNoteIntoEditor(noteId);
}

// Loads a note from the database into the title field and the editor, and shows the text
// view.
void MainWindow::loadNoteIntoEditor(int noteId)
{
    // setPlainText() fires textChanged; this flag stops that from being treated as a user
    // edit.
    m_loadingNote = true;

    const NoteItem note = m_db.getNote(noteId);
    m_currentNoteId = note.id;

    ui->titleEdit->setEnabled(true);
    ui->textEditor->setEnabled(true);
    ui->toggleButton->setEnabled(true);

    ui->titleEdit->setText(note.title);
    ui->textEditor->setPlainText(note.content);

    m_htmlMode = false;

    updateToggleButton();

    updateFormatActions();

    ui->toggleButton->setChecked(false);
    //ui->toggleButton->setText("View HTML");
    ui->stackedWidget->setCurrentIndex(0);

    m_dirty = false;
    m_loadingNote = false;
}

// Called on every change of the text.
void MainWindow::onEditorTextChanged()
{
    if (m_loadingNote)
        return;
    m_dirty = true;
    m_autosaveTimer->start();
}

// Saves the editor text to the database, only if there are unsaved changes.
void MainWindow::saveCurrentNote()
{
    m_autosaveTimer->stop();

    if (m_currentNoteId == -1 || !m_dirty)
        return;

    m_db.updateNoteContent(m_currentNoteId, ui->textEditor->toPlainText());
    m_dirty = false;
}

// Called when the user finishes editing the title: saves it (an empty title becomes
// "Untitled") and updates the text of the selected tree item.
void MainWindow::onTitleEdited()
{
    if (m_currentNoteId == -1)
        return;

    QString newTitle = ui->titleEdit->text().trimmed();
    if (newTitle.isEmpty())
        newTitle = "Untitled";

    m_db.updateNoteTitle(m_currentNoteId, newTitle);

    const QList<QTreeWidgetItem *> selected = ui->treeWidget->selectedItems();
    if (!selected.isEmpty())
        selected.first()->setText(0, newTitle);
}

// Sets the text and icon of the view button.
void MainWindow::updateToggleButton()
{
    if (m_htmlMode) {
        ui->toggleButton->setText("View text");
        //ui->toggleButton->setIcon(QIcon(":/icons/images/icon-markdown-16.png"));
        ui->toggleButton->setIcon(QIcon(":/icons/images/icon-toggle-on.svg"));
    } else {
        ui->toggleButton->setText("View HTML");
        //ui->toggleButton->setIcon(QIcon(":/icons/images/icon-html-16.png"));
        ui->toggleButton->setIcon(QIcon(":/icons/images/icon-toggle-off.svg"));
    }
}

// Switches between the Markdown editor (page 0 of the stacked widget) and the rendered HTML
// view (page 1). Entering HTML mode saves the note first and renders its Markdown with
// setMarkdown().
void MainWindow::onToggleView()
{
    if (m_currentNoteId == -1)
        return;

    m_htmlMode = !m_htmlMode;

    updateToggleButton();

    updateFormatActions();

    if (m_htmlMode) {
        saveCurrentNote();
        ui->htmlViewer->setMarkdown(ui->textEditor->toPlainText());
        // Give code a background color: a default stylesheet does not apply to content
        // loaded with setMarkdown().
        styleRenderedMarkdown();
        ui->stackedWidget->setCurrentIndex(1);
        //ui->toggleButton->setText("View text");
        //ui->toggleButton->setIcon(QIcon(":/icons/images/icon-toggle-on.svg"));
    } else {
        ui->stackedWidget->setCurrentIndex(0);
        //ui->toggleButton->setText("View HTML");
        //ui->toggleButton->setIcon(QIcon(":/icons/images/icon-toggle-off.svg"));
    }
}

// Builds and shows the right-click menu of the tree.
void MainWindow::onTreeContextMenuRequested(const QPoint &pos)
{
    QTreeWidgetItem *item = ui->treeWidget->itemAt(pos);

    if (item)
        ui->treeWidget->setCurrentItem(item);

    QMenu menu(this);
    QAction *newRootAction = menu.addAction(QIcon(":/icons/images/icon-tree.svg"), "New note");
    QAction *newChildAction = menu.addAction(QIcon(":/icons/images/icon-add-note.svg"), "New sub-note");
    QAction *deleteAction = menu.addAction(QIcon(":/icons/images/icon-delete-note.svg"), "Delete");
    menu.addSeparator();
    QAction *exportMdAction = menu.addAction(QIcon(":/icons/images/icon-markdown.svg"), "Export to Markdown (.md)");
    QAction *exportHtmlAction = menu.addAction(QIcon(":/icons/images/icon-html.svg"), "Export to HTML (.html)");

    newChildAction->setEnabled(item != nullptr);
    deleteAction->setEnabled(item != nullptr);
    exportMdAction->setEnabled(item != nullptr);
    exportHtmlAction->setEnabled(item != nullptr);

    connect(newRootAction, &QAction::triggered, this, &MainWindow::onNewRootNote);
    connect(newChildAction, &QAction::triggered, this, &MainWindow::onNewChildNote);
    connect(deleteAction, &QAction::triggered, this, &MainWindow::onDeleteNote);
    connect(exportMdAction, &QAction::triggered, this, &MainWindow::onExportMarkdown);
    connect(exportHtmlAction, &QAction::triggered, this, &MainWindow::onExportHtml);

    menu.exec(ui->treeWidget->viewport()->mapToGlobal(pos));
}

// Asks for a title and creates a new root note (parent_id = -1), adds it to the tree and
// selects it.
void MainWindow::onNewRootNote()
{
    bool ok = false;
    const QString title = QInputDialog::getText(this, "New note", "Title:",
                                                QLineEdit::Normal, "New note", &ok);
    if (!ok || title.trimmed().isEmpty())
        return;

    const int newId = m_db.addNote(-1, title.trimmed());
    if (newId == -1)
        return;

    const NoteItem note = m_db.getNote(newId);
    QTreeWidgetItem *item = createTreeItem(note);
    ui->treeWidget->addTopLevelItem(item);
    ui->treeWidget->setCurrentItem(item);
}

// Like onNewRootNote(), but the new note is created under the selected note.
void MainWindow::onNewChildNote()
{
    QTreeWidgetItem *parentItem = ui->treeWidget->currentItem();
    if (!parentItem)
        return;

    bool ok = false;
    const QString title = QInputDialog::getText(this, "New sub-note", "Title:",
                                                QLineEdit::Normal, "New note", &ok);
    if (!ok || title.trimmed().isEmpty())
        return;

    const int parentId = parentItem->data(0, Qt::UserRole).toInt();
    const int newId = m_db.addNote(parentId, title.trimmed());
    if (newId == -1)
        return;

    const NoteItem note = m_db.getNote(newId);
    QTreeWidgetItem *item = createTreeItem(note);
    parentItem->addChild(item);
    parentItem->setExpanded(true);
    ui->treeWidget->setCurrentItem(item);
}

// Deletes the selected note and all its sub-notes, after asking for confirmation.
void MainWindow::onDeleteNote()
{
    QTreeWidgetItem *item = ui->treeWidget->currentItem();
    if (!item)
        return;

    const int ret = QMessageBox::question(this, "Delete note",
                                          "Delete this note and all its sub-notes?",
                                          QMessageBox::Yes | QMessageBox::No);
    if (ret != QMessageBox::Yes)
        return;

    const int noteId = item->data(0, Qt::UserRole).toInt();
    m_db.deleteNote(noteId);

    // If the open note was deleted, forget it so its text is not saved again (it no longer
    // exists).
    if (noteId == m_currentNoteId) {
        m_currentNoteId = -1;
        m_dirty = false;
    }

    delete item;
}

// The user finished a drag & drop: save the new structure of the tree.
void MainWindow::onTreeReordered()
{
    syncTreeOrderToDatabase();
}

// Writes the parent and position of every note so the database matches the tree as it is
// now.
void MainWindow::syncTreeOrderToDatabase()
{
    for (int i = 0; i < ui->treeWidget->topLevelItemCount(); ++i) {
        QTreeWidgetItem *item = ui->treeWidget->topLevelItem(i);
        syncItemAndChildren(item, -1, i);
    }
}

// Saves the parent and position of one item, then does the same for its children, using
// this item's id as their parent id.
void MainWindow::syncItemAndChildren(QTreeWidgetItem *item, int parentId, int position)
{
    const int noteId = item->data(0, Qt::UserRole).toInt();
    m_db.updateNoteParentAndPosition(noteId, parentId, position);

    for (int i = 0; i < item->childCount(); ++i)
        syncItemAndChildren(item->child(i), noteId, i);
}

// Filters the tree while the user types in the search box: only notes whose title or
// content match (and their ancestors) stay visible.
void MainWindow::onSearchTextChanged(const QString &text)
{
    const QString trimmed = text.trimmed();

    if (trimmed.isEmpty()) {
        const QVector<int> allIds;
        std::function<void(QTreeWidgetItem*)> showAll = [&](QTreeWidgetItem *item) {
            item->setHidden(false);
            for (int i = 0; i < item->childCount(); ++i)
                showAll(item->child(i));
        };
        for (int i = 0; i < ui->treeWidget->topLevelItemCount(); ++i)
            showAll(ui->treeWidget->topLevelItem(i));
        return;
    }

    const QVector<int> matches = m_db.searchNotes(trimmed);
    const QSet<int> matchingIds(matches.begin(), matches.end());

    for (int i = 0; i < ui->treeWidget->topLevelItemCount(); ++i)
        filterTreeItem(ui->treeWidget->topLevelItem(i), matchingIds);
}

// Shows the item if it matches or if any descendant does, and returns whether it ended up
// visible.
bool MainWindow::filterTreeItem(QTreeWidgetItem *item, const QSet<int> &matchingIds)
{
    const int noteId = item->data(0, Qt::UserRole).toInt();

    bool anyChildVisible = false;
    for (int i = 0; i < item->childCount(); ++i) {
        if (filterTreeItem(item->child(i), matchingIds))
            anyChildVisible = true;
    }

    const bool selfMatches = matchingIds.contains(noteId);
    const bool visible = selfMatches || anyChildVisible;

    item->setHidden(!visible);

    if (anyChildVisible)
        item->setExpanded(true);

    return visible;
}

// Exports the selected note as a .md file.
void MainWindow::onExportMarkdown()
{
    exportNote(false);
}

// Exports the selected note as an .html file.
void MainWindow::onExportHtml()
{
    exportNote(true);
}

// Gives code (code blocks and inline code) a background color in the rendered view.
// setMarkdown() ignores default stylesheets, so the formats are changed directly on the
// document after rendering.
void MainWindow::styleRenderedMarkdown()
{
    QTextDocument *doc = ui->htmlViewer->document();
    const QColor codeBg = (m_settingsTheme == "Dark") ? QColor("#3c3c3c")
                                                      : QColor("#f0f0f0");

    // First pass: collect the ranges (start, length) of text that is code, meaning
    // fragments inside a code block or written with a fixed-pitch (monospace) font.
    QVector<QPair<int, int>> ranges;
    for (QTextBlock block = doc->begin(); block.isValid(); block = block.next()) {
        const bool inCodeBlock =
            block.blockFormat().hasProperty(QTextFormat::BlockCodeLanguage);

        for (QTextBlock::iterator it = block.begin(); !it.atEnd(); ++it) {
            const QTextFragment frag = it.fragment();
            if (inCodeBlock || frag.charFormat().fontFixedPitch())
                ranges.append({frag.position(), frag.length()});
        }
    }

    QTextCharFormat fmt;
    fmt.setBackground(codeBg);

    QTextCursor cursor(doc);
    cursor.beginEditBlock();
    for (const auto &r : ranges) {
        cursor.setPosition(r.first);
        cursor.setPosition(r.first + r.second, QTextCursor::KeepAnchor);
        cursor.mergeCharFormat(fmt);
    }
    cursor.endEditBlock();
}

// Exports the selected note to a file chosen by the user, either as raw Markdown or
// converted to HTML.
void MainWindow::exportNote(bool asHtml)
{
    QTreeWidgetItem *item = ui->treeWidget->currentItem();
    if (!item)
        return;

    const int noteId = item->data(0, Qt::UserRole).toInt();

    if (noteId == m_currentNoteId)
        saveCurrentNote();

    const NoteItem note = m_db.getNote(noteId);

    const QString filter = asHtml ? "HTML Files (*.html)" : "Markdown Files (*.md)";
    QString safeTitle = note.title;
    safeTitle.replace('/', '-');
    const QString defaultName = safeTitle + (asHtml ? ".html" : ".md");
    //const QString defaultPath = QDir(QDir::homePath()).filePath(defaultName);

    //const QString filePath = QFileDialog::getSaveFileName(this, "Export note", defaultName, filter);
    //const QString filePath = QFileDialog::getSaveFileName(this, "Export note", defaultPath, filter);
    //if (filePath.isEmpty())
    //    return;

    QSettings settings(QSettings::IniFormat, QSettings::UserScope, "MDNova", "MDNova");
    const QString startDir = settings.value("export/lastDir", QDir::homePath()).toString();

    const QString filePath = QFileDialog::getSaveFileName(
        this, "Export note", QDir(startDir).filePath(defaultName), filter);
    if (filePath.isEmpty())
        return;

    settings.setValue("export/lastDir", QFileInfo(filePath).absolutePath());

    QString outputText;
    if (asHtml) {
        QTextDocument doc;
        doc.setMarkdown(note.content);
        outputText = doc.toHtml();
    } else {
        outputText = note.content;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "Error", "The file could not be created.");
        return;
    }

    QTextStream out(&file);
    out << outputText;
    file.close();

    QMessageBox::information(this, "Exported", "The note was exported successfully.");
}

// The autosave timer fired (2 seconds without typing): save the open note.
void MainWindow::onAutosaveTimeout()
{
    saveCurrentNote();
}

// Before the window closes: save the open note and the settings, then let Qt close the
// window as usual.
void MainWindow::closeEvent(QCloseEvent *event)
{
    saveCurrentNote();

    saveSettings();

    QMainWindow::closeEvent(event);
}

// Slots connected automatically by name to the actions of mainwindow.ui.
void MainWindow::on_actionAdd_Root_Note_triggered()
{
    MainWindow::onNewRootNote();
}


// Opens the About window as a separate, application-modal window that deletes itself when
// it is closed.
void MainWindow::on_actionAbout_triggered()
{
    QWidget *dialog = new About(this);
    // About is a QWidget, so it must be told to behave as a top-level window.
    dialog->setWindowFlag(Qt::Window, true);
    dialog->setWindowModality(Qt::ApplicationModal);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->show();
}


// Opens the settings dialog with the current values.
void MainWindow::on_actionSettings_triggered()
{
    // The dialog is a local object and is destroyed when this function ends, so the chosen
    // values are copied into members below.
    Settings dialog(this);
    dialog.setTheme(m_settingsTheme);
    dialog.setFontValue(m_settingsFont);
    dialog.setHScrollValue(m_settingsHScroll);

    if (dialog.exec() == QDialog::Accepted) {
        m_settingsFont = dialog.fontValue();

        ui->textEditor->setFont(m_settingsFont);

        m_settingsHScroll = dialog.hScrollValue();
        applyHorizontalScroll();

        m_settingsTheme = dialog.themeValue();

        m_highlighter->setTheme(m_settingsTheme == QStringLiteral("Dark")
                                    ? MarkdownHighlighter::Theme::Dark
                                    : MarkdownHighlighter::Theme::Light);

        if (m_settingsTheme == "Dark") {
            // QPalette pal = ui->textEditor->palette();
            // pal.setColor(QPalette::Base, QColor("#272f30"));
            // pal.setColor(QPalette::Text, QColor("#ffffff"));
            // pal.setColor(QPalette::PlaceholderText, QColor("#939798"));
            // ui->textEditor->setPalette(pal);
            setTheme(m_settingsTheme);

        } else {
            // QPalette pal = ui->textEditor->palette();
            // pal.setColor(QPalette::Base, QColor("#FFFFFF"));
            // pal.setColor(QPalette::Text, QColor("#000000"));
            // pal.setColor(QPalette::PlaceholderText, QColor("#272f30"));
            // ui->textEditor->setPalette(pal);
            setTheme(m_settingsTheme);
        }

        // if (m_settingsTheme == "Dark") {
        //     QPalette palHtml = ui->htmlViewer->palette();
        //     palHtml.setColor(QPalette::Base, QColor("#272f30"));
        //     palHtml.setColor(QPalette::Text, QColor("#ffffff"));
        //     ui->htmlViewer->setPalette(palHtml);
        // } else {
        //     QPalette palHtml = ui->htmlViewer->palette();
        //     palHtml.setColor(QPalette::Base, QColor("#ffffff"));
        //     palHtml.setColor(QPalette::Text, QColor("#000000"));
        //     ui->htmlViewer->setPalette(palHtml);
        // }
        if (m_htmlMode) {
            ui->htmlViewer->setMarkdown(ui->textEditor->toPlainText());
            styleRenderedMarkdown();
        }
    }
}


void MainWindow::on_actionAdd_Child_Note_triggered()
{
    MainWindow::onNewChildNote();
}


void MainWindow::on_actionDelete_Note_triggered()
{
    MainWindow::onDeleteNote();
}


void MainWindow::on_actionExport_HTML_triggered()
{
    MainWindow::onExportHtml();
}


void MainWindow::on_actionExport_Markdown_triggered()
{
    MainWindow::onExportMarkdown();
}


// Creates the formatting actions (lists, quote, heading, bold, italic, code, link, code
// block, table, horizontal rule) and adds each one to the toolbar and to the Insert menu.
void MainWindow::setupMarkdownToolbar()
{
    // Group used to enable or disable all formatting actions at once.
    m_formatGroup = new QActionGroup(this);
    m_formatGroup->setExclusive(false);

    // Helper lambda: creates an action with the icon icon-<iconName>.svg and an optional
    // shortcut, and registers it in the group, the toolbar and the Insert menu.
    auto addFormatAction = [this](const QString &iconName, const QString &text,
                                  const QKeySequence &shortcut = QKeySequence()) {
        auto *action = new QAction(
            QIcon(QStringLiteral(":/icons/images/icon-%1.svg").arg(iconName)), text, this);
        action->setShortcut(shortcut);
        m_formatGroup->addAction(action);
        ui->toolBar->addAction(action);
        ui->menuInsert->addAction(action);
        return action;
    };


    QAction *bullet = addFormatAction("bullet-list", "Bullet list");
    connect(bullet, &QAction::triggered, this,
            [this] { prefixSelectedLines(QStringLiteral("- ")); });

    QAction *numbered = addFormatAction("numbered-list", "Numbered list");
    connect(numbered, &QAction::triggered, this,
            [this] { prefixSelectedLines(QString(), true); });

    QAction *quote = addFormatAction("quote", "Quote");
    connect(quote, &QAction::triggered, this,
            [this] { prefixSelectedLines(QStringLiteral("> ")); });

    ui->toolBar->addSeparator();

    // Heading: a single toolbar button that opens a drop-down menu with levels 1 to 6.
    QAction *heading = addFormatAction("heading", "Heading");
    auto *headingMenu = new QMenu(this);
    for (int level = 1; level <= 6; ++level) {
        QAction *a = headingMenu->addAction(QStringLiteral("Heading %1").arg(level));
        connect(a, &QAction::triggered, this, [this, level] { setHeading(level); });
    }
    heading->setMenu(headingMenu);
    if (auto *button = qobject_cast<QToolButton *>(ui->toolBar->widgetForAction(heading)))
        button->setPopupMode(QToolButton::InstantPopup);   // a single click opens the menu directly

    QAction *bold = addFormatAction("bold", "Bold", QKeySequence("Ctrl+B"));
    connect(bold, &QAction::triggered, this,
            [this] { wrapSelection("**", "**", "bold text"); });

    QAction *italic = addFormatAction("italic", "Italic", QKeySequence("Ctrl+I"));
    connect(italic, &QAction::triggered, this,
            [this] { wrapSelection("*", "*", "italic text"); });

    QAction *code = addFormatAction("code", "Inline code");
    connect(code, &QAction::triggered, this,
            [this] { wrapSelection("`", "`", "code"); });

    ui->toolBar->addSeparator();

    QAction *link = addFormatAction("link", "Link", QKeySequence("Ctrl+L"));
    connect(link, &QAction::triggered, this, &MainWindow::insertLink);

    QAction *codeBlock = addFormatAction("code-block", "Code block");
    connect(codeBlock, &QAction::triggered, this, &MainWindow::insertCodeBlock);

    QAction *table = addFormatAction("table", "Table");
    connect(table, &QAction::triggered, this, &MainWindow::insertTable);

    QAction *hr = addFormatAction("hr", "Horizontal rule");
    connect(hr, &QAction::triggered, this, &MainWindow::insertHorizontalRule);
}

// The formatting buttons only make sense when a note is open and the text editor (not the
// HTML view) is visible.
void MainWindow::updateFormatActions()
{
    if (!m_formatGroup)
        return;
    m_formatGroup->setEnabled(m_currentNoteId != -1 && !m_htmlMode);
}

// Wraps the selected text with a prefix and a suffix (for example ** and ** for bold).
void MainWindow::wrapSelection(const QString &prefix, const QString &suffix,
                               const QString &placeholder)
{
    QTextCursor cursor = ui->textEditor->textCursor();
    const int start = cursor.selectionStart();
    const QString selected = cursor.selectedText();

    QString inner;
    cursor.beginEditBlock();

    const bool alreadyWrapped = cursor.hasSelection()
                                && selected.size() >= prefix.size() + suffix.size()
                                && selected.startsWith(prefix)
                                && selected.endsWith(suffix);
    if (alreadyWrapped) {
        inner = selected.mid(prefix.size(), selected.size() - prefix.size() - suffix.size());
        cursor.insertText(inner);
        cursor.setPosition(start);
    } else {
        inner = cursor.hasSelection() ? selected : placeholder;
        cursor.insertText(prefix + inner + suffix);
        cursor.setPosition(start + prefix.size());
    }
    // Select the inner text so formats can be chained (for example bold and then italic).
    cursor.setPosition(cursor.position() + inner.size(), QTextCursor::KeepAnchor);
    cursor.endEditBlock();

    ui->textEditor->setTextCursor(cursor);
    ui->textEditor->setFocus();
}

// Adds a prefix to the start of every selected line ("- " for bullets, "> " for quotes) or,
// when numbered is true, numbers them "1. ", "2. ", ...
void MainWindow::prefixSelectedLines(const QString &prefix, bool numbered)
{
    QTextDocument *doc = ui->textEditor->document();
    const QTextCursor cursor = ui->textEditor->textCursor();

    int first = doc->findBlock(cursor.selectionStart()).blockNumber();
    int last = doc->findBlock(cursor.selectionEnd()).blockNumber();

    if (cursor.hasSelection() && last > first
        && cursor.selectionEnd() == doc->findBlock(cursor.selectionEnd()).position())
        --last;

    // With several lines, empty lines are left alone.
    const bool skipBlank = last > first;

    const QRegularExpression marker(
        numbered ? QStringLiteral("^\\d+\\.\\s")
                 : QStringLiteral("^") + QRegularExpression::escape(prefix));

    bool allHaveMarker = true;
    for (int n = first; n <= last; ++n) {
        const QString text = doc->findBlockByNumber(n).text();
        if (skipBlank && text.trimmed().isEmpty())
            continue;
        if (!marker.match(text).hasMatch()) {
            allHaveMarker = false;
            break;
        }
    }

    // Edit through a separate cursor so the user's selection is not disturbed.
    QTextCursor edit(doc);
    edit.beginEditBlock();
    int number = 1;
    for (int n = first; n <= last; ++n) {
        const QTextBlock block = doc->findBlockByNumber(n);
        const QString text = block.text();
        if (skipBlank && text.trimmed().isEmpty())
            continue;

        edit.setPosition(block.position());
        if (allHaveMarker) {
            const int len = marker.match(text).capturedLength();
            edit.setPosition(block.position() + len, QTextCursor::KeepAnchor);
            edit.removeSelectedText();
        } else {
            edit.insertText(numbered ? QString::number(number++) + QStringLiteral(". ")
                                     : prefix);
        }
    }
    edit.endEditBlock();

    ui->textEditor->setFocus();
}

// Sets the heading level of the current line: any existing '#' marker is replaced.
void MainWindow::setHeading(int level)
{
    QTextCursor cursor = ui->textEditor->textCursor();
    const QTextBlock block = cursor.block();

    static const QRegularExpression headingMarker(QStringLiteral("^#{1,6}\\s+"));
    const QRegularExpressionMatch m = headingMarker.match(block.text());
    const bool sameLevel = m.hasMatch() && m.captured(0).trimmed().size() == level;

    QTextCursor edit(block);
    edit.beginEditBlock();
    if (m.hasMatch()) {
        edit.setPosition(block.position() + m.capturedLength(), QTextCursor::KeepAnchor);
        edit.removeSelectedText();
    }
    if (!sameLevel)
        edit.insertText(QString(level, QLatin1Char('#')) + QLatin1Char(' '));
    edit.endEditBlock();

    ui->textEditor->setFocus();
}

// Inserts a Markdown link [text](https://).
void MainWindow::insertLink()
{
    QTextCursor cursor = ui->textEditor->textCursor();
    const bool hadSelection = cursor.hasSelection();
    const QString label = hadSelection ? cursor.selectedText() : QStringLiteral("link text");
    const QString url = QStringLiteral("https://");
    const int start = cursor.selectionStart();

    cursor.beginEditBlock();
    cursor.insertText(QStringLiteral("[") + label + QStringLiteral("](") + url + QStringLiteral(")"));
    if (hadSelection) {
        cursor.setPosition(start + 1 + label.size() + 2);
        cursor.setPosition(cursor.position() + url.size(), QTextCursor::KeepAnchor);
    } else {
        cursor.setPosition(start + 1);
        cursor.setPosition(start + 1 + label.size(), QTextCursor::KeepAnchor);
    }
    cursor.endEditBlock();

    ui->textEditor->setTextCursor(cursor);
    ui->textEditor->setFocus();
}

// Inserts a fenced code block (``` ... ```) on its own lines.
void MainWindow::insertCodeBlock()
{
    QTextCursor cursor = ui->textEditor->textCursor();
    const QString selected = cursor.selectedText().replace(QChar(0x2029), QLatin1Char('\n'));

    QTextCursor probe(ui->textEditor->document());
    probe.setPosition(cursor.selectionStart());
    const QString lead = probe.atBlockStart() ? QString() : QStringLiteral("\n");

    const int inner = cursor.selectionStart() + lead.size() + 4;   // 4 = "```\n"

    cursor.beginEditBlock();
    cursor.insertText(lead + QStringLiteral("```\n") + selected + QStringLiteral("\n```\n"));
    if (selected.isEmpty())
        cursor.setPosition(inner);
    cursor.endEditBlock();

    ui->textEditor->setTextCursor(cursor);
    ui->textEditor->setFocus();
}

// Inserts a horizontal rule (---) after the current line, surrounded by blank lines.
void MainWindow::insertHorizontalRule()
{
    QTextCursor cursor = ui->textEditor->textCursor();
    cursor.beginEditBlock();
    cursor.movePosition(QTextCursor::EndOfBlock);
    cursor.insertText(QStringLiteral("\n\n---\n\n"));
    cursor.endEditBlock();

    ui->textEditor->setTextCursor(cursor);
    ui->textEditor->setFocus();
}

// Inserts a 2-column Markdown table template after the current line (with a blank line
// before it) and selects "Column 1" so it can be typed over.
void MainWindow::insertTable()
{
    QTextCursor cursor = ui->textEditor->textCursor();
    cursor.beginEditBlock();
    cursor.movePosition(QTextCursor::EndOfBlock);

    const int headerStart = cursor.position() + 4;   // 4 = "\n\n| "
    cursor.insertText(QStringLiteral("\n\n| Column 1 | Column 2 |\n| --- | --- |\n|  |  |\n"));

    cursor.setPosition(headerStart);
    cursor.setPosition(headerStart + 8, QTextCursor::KeepAnchor);
    cursor.endEditBlock();

    ui->textEditor->setTextCursor(cursor);
    ui->textEditor->setFocus();
}

// Applies the horizontal scroll option to the editor.
void MainWindow::applyHorizontalScroll()
{
    if (m_settingsHScroll) {
        ui->textEditor->setLineWrapMode(QPlainTextEdit::NoWrap);
        ui->textEditor->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    } else {
        ui->textEditor->setLineWrapMode(QPlainTextEdit::WidgetWidth);
        ui->textEditor->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }
}
