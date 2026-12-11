#ifndef ABOUT_H
#define ABOUT_H

#include <QWidget>

namespace Ui {
class About;
}

// Small "About" window: version, project URL and a donate button.
class About : public QWidget
{
    Q_OBJECT

public:
    explicit About(QWidget *parent = nullptr);
    ~About();

private slots:
    // Slots connected automatically by name (on_<object>_<signal>) to the buttons btnDonate
    // and btnClose of about.ui.
    void on_btnDonate_clicked();

    void on_btnClose_clicked();

private:
    Ui::About *ui;
};

#endif // ABOUT_H
