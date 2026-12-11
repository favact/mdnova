#include "databasemanager.h"

#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>

// Opens the database file and prepares the schema.
bool DatabaseManager::openDatabase(const QString &path)
{
    // Register the default connection with Qt's SQLite driver (at runtime this needs the
    // plugin package libqt6sql6-sqlite).
    db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName(path);

    if (!db.open()) {
        qWarning() << "Could not open the database:" << db.lastError().text();
        return false;
    }

    return createTableIfNeeded();
}

// Close the connection if it is open.
void DatabaseManager::closeDatabase()
{
    if (db.isOpen())
        db.close();
}

// Creates the notes table if it is missing, so it is safe to call on every start.
bool DatabaseManager::createTableIfNeeded()
{
    QSqlQuery query;
    // parent_id = -1 marks a root note; position keeps the order among siblings.
    const QString sql = R"(
        CREATE TABLE IF NOT EXISTS notes (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            parent_id  INTEGER NOT NULL DEFAULT -1,
            title      TEXT    NOT NULL DEFAULT 'Untitled',
            content    TEXT    NOT NULL DEFAULT '',
            position   INTEGER NOT NULL DEFAULT 0
        )
    )";

    if (!query.exec(sql)) {
        qWarning() << "Error creating the table notes:" << query.lastError().text();
        return false;
    }
    return true;
}

// Inserts a new note and returns its id (or -1 on error).
int DatabaseManager::addNote(int parentId, const QString &title, const QString &content)
{
    int nextPosition = 0;
    {
        QSqlQuery countQuery;
        countQuery.prepare("SELECT COUNT(*) FROM notes WHERE parent_id = :parentId");
        countQuery.bindValue(":parentId", parentId);
        if (countQuery.exec() && countQuery.next())
            nextPosition = countQuery.value(0).toInt();
    }

    QSqlQuery query;
    query.prepare("INSERT INTO notes (parent_id, title, content, position) "
                  "VALUES (:parentId, :title, :content, :position)");
    query.bindValue(":parentId", parentId);
    query.bindValue(":title", title);
    // A null QString would be stored as SQL NULL and break the NOT NULL constraint, so an
    // empty string is used instead.
    query.bindValue(":content", content.isNull() ? QString("") : content);
    query.bindValue(":position", nextPosition);

    if (!query.exec()) {
        qWarning() << "Error inserting note:" << query.lastError().text();
        return -1;
    }
    return query.lastInsertId().toInt();
}

// Saves the text of a note.
bool DatabaseManager::updateNoteContent(int noteId, const QString &content)
{
    QSqlQuery query;
    query.prepare("UPDATE notes SET content = :content WHERE id = :id");
    query.bindValue(":content", content);
    query.bindValue(":id", noteId);

    if (!query.exec()) {
        qWarning() << "Error updating content:" << query.lastError().text();
        return false;
    }
    return true;
}

// Saves the title of a note.
bool DatabaseManager::updateNoteTitle(int noteId, const QString &title)
{
    QSqlQuery query;
    query.prepare("UPDATE notes SET title = :title WHERE id = :id");
    query.bindValue(":title", title);
    query.bindValue(":id", noteId);

    if (!query.exec()) {
        qWarning() << "Error updating title:" << query.lastError().text();
        return false;
    }
    return true;
}

// Saves the new parent and position of a note.
bool DatabaseManager::updateNoteParentAndPosition(int noteId, int parentId, int position)
{
    QSqlQuery query;
    query.prepare("UPDATE notes SET parent_id = :parentId, position = :position WHERE id = :id");
    query.bindValue(":parentId", parentId);
    query.bindValue(":position", position);
    query.bindValue(":id", noteId);

    if (!query.exec()) {
        qWarning() << "Error updating position:" << query.lastError().text();
        return false;
    }
    return true;
}

// Deletes a note and all its descendants.
bool DatabaseManager::deleteNote(int noteId)
{
    // Delete the descendants first (recursively): the table has no ON DELETE CASCADE rule.
    const QVector<NoteItem> children = getChildren(noteId);
    for (const NoteItem &child : children)
        deleteNote(child.id);

    QSqlQuery query;
    query.prepare("DELETE FROM notes WHERE id = :id");
    query.bindValue(":id", noteId);

    if (!query.exec()) {
        qWarning() << "Error deleting note:" << query.lastError().text();
        return false;
    }
    return true;
}

// Returns the direct children of a note, in the order they should appear in the tree.
QVector<NoteItem> DatabaseManager::getChildren(int parentId) const
{
    QVector<NoteItem> result;

    QSqlQuery query;
    query.prepare("SELECT id, parent_id, title, content, position FROM notes "
                  "WHERE parent_id = :parentId ORDER BY position, id");
    query.bindValue(":parentId", parentId);

    if (!query.exec()) {
        qWarning() << "Error querying children:" << query.lastError().text();
        return result;
    }

    while (query.next()) {
        NoteItem item;
        item.id       = query.value(0).toInt();
        item.parentId = query.value(1).toInt();
        item.title    = query.value(2).toString();
        item.content  = query.value(3).toString();
        item.position = query.value(4).toInt();
        result.append(item);
    }
    return result;
}

// Returns one note by id.
NoteItem DatabaseManager::getNote(int noteId) const
{
    NoteItem item;

    QSqlQuery query;
    query.prepare("SELECT id, parent_id, title, content, position FROM notes WHERE id = :id");
    query.bindValue(":id", noteId);

    if (query.exec() && query.next()) {
        item.id       = query.value(0).toInt();
        item.parentId = query.value(1).toInt();
        item.title    = query.value(2).toString();
        item.content  = query.value(3).toString();
        item.position = query.value(4).toInt();
    }
    return item;
}

// Returns the ids of the notes whose title or content contains the text.
QVector<int> DatabaseManager::searchNotes(const QString &searchText) const
{
    QVector<int> result;

    QSqlQuery query;
    query.prepare("SELECT id FROM notes WHERE title LIKE :pattern OR content LIKE :pattern");
    // % on both sides makes LIKE a substring search (case-insensitive for plain ASCII
    // letters in SQLite).
    query.bindValue(":pattern", "%" + searchText + "%");

    if (!query.exec()) {
        qWarning() << "Error searching notes:" << query.lastError().text();
        return result;
    }

    while (query.next())
        result.append(query.value(0).toInt());

    return result;
}
