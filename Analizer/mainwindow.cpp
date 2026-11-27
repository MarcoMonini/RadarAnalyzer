#include "mainwindow.h"
#include "ui_mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    this->setWindowTitle("ILA100");
    this->setWindowIcon(QIcon(":/logo"));
    ui->setupUi(this);

}

MainWindow::~MainWindow()
{
    delete ui;
}

