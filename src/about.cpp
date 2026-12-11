#include "about.h"
#include "ui_about.h"
#include <QDesktopServices>
#include <QUrl>
#include <QApplication>
#include <QGuiApplication>
#include <QStyleHints>

About::About(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::About)
{
    ui->setupUi(this);

    // Show the project URL as a clickable link.
    ui->urlLabel->setText("<a href='https://mdnova.sourceforge.io/' style='color: #8ab4f8;'>https://mdnova.sourceforge.io/</a>");
    ui->urlLabel->setCursor(Qt::PointingHandCursor);
    ui->urlLabel->setOpenExternalLinks(true);
    ui->lblVersion->setText(tr("Version %1").arg(QApplication::applicationVersion()));


    // Debug leftover: reads the system color scheme (Qt 6.5 or newer) and prints it to the
    // console.
    // Qt::ColorScheme esquema = QGuiApplication::styleHints()->colorScheme();
    // if (esquema == Qt::ColorScheme::Dark) {
    //     qDebug() << "Oscuro";
    // } else {
    //     qDebug() << "Claro" << esquema;
    // }
}

// Free the UI object created in the constructor.
About::~About()
{
    delete ui;
}

// Open the PayPal donation page in the default browser.
void About::on_btnDonate_clicked()
{
    QDesktopServices::openUrl(QUrl("https://www.paypal.com/donate/?hosted_button_id=DZR3J6RL99RC6"));
}


// Close this window.
void About::on_btnClose_clicked()
{
    About::close();
}

