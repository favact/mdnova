#pragma once

#include <QTreeWidget>
#include <QDropEvent>

// QTreeWidget set up for drag & drop inside the tree, which also reports when the user
// reorders items.
class NoteTreeWidget : public QTreeWidget
{
    Q_OBJECT

public:
    explicit NoteTreeWidget(QWidget *parent = nullptr);

signals:
    // Emitted after an item is dropped so MainWindow can save the new order to the
    // database.
    void itemsReordered();

protected:
    void dropEvent(QDropEvent *event) override;
};
