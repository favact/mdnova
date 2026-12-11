#pragma once

#include <QString>
#include <QSqlDatabase>
#include <QVector>

// One row of the notes table.
struct NoteItem {
    int id = -1;
    // Id of the parent note, or -1 for a root note.
    int parentId = -1;
    QString title;
    QString content;
    // Order among the notes that share the same parent (0 = first).
    int position = 0;
};

// Thin wrapper around the SQLite database.
class DatabaseManager
{
public:
    bool openDatabase(const QString &path);
    void closeDatabase();
    // Adds a note at the end of its parent's children.
    int addNote(int parentId, const QString &title, const QString &content = QString());
    bool updateNoteContent(int noteId, const QString &content);
    bool updateNoteTitle(int noteId, const QString &title);
    // Moves a note: changes its parent and its position among siblings (used after drag &
    // drop).
    bool updateNoteParentAndPosition(int noteId, int parentId, int position);
    // Deletes a note and, recursively, all its descendants.
    bool deleteNote(int noteId);
    // Returns the direct children of a note (use -1 for the root notes), sorted by
    // position.
    QVector<NoteItem> getChildren(int parentId) const;
    NoteItem getNote(int noteId) const;
    // Returns the ids of the notes whose title or content contains the given text.
    QVector<int> searchNotes(const QString &searchText) const;

private:
    bool createTableIfNeeded();

    QSqlDatabase db;
};

