#include "notetreewidget.h"

NoteTreeWidget::NoteTreeWidget(QWidget *parent)
    : QTreeWidget(parent)
{
    setDragDropMode(QAbstractItemView::InternalMove);
    setDefaultDropAction(Qt::MoveAction);
    setDragEnabled(true);
    setAcceptDrops(true);
    setDropIndicatorShown(true);
}

// Handles a drop: lets Qt move the item, restores the selection and tells MainWindow the
// tree changed.
void NoteTreeWidget::dropEvent(QDropEvent *event)
{
    // Remember the dragged item: the move removes and re-inserts it, which can lose the
    // selection.
    QTreeWidgetItem *draggedItem = currentItem();

    QTreeWidget::dropEvent(event);

    if (draggedItem) {
        setCurrentItem(draggedItem);
        draggedItem->setSelected(true);
        scrollToItem(draggedItem);
    }

    // Notify MainWindow so it can save parent_id and position of every note.
    emit itemsReordered();
}
