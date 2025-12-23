#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include <QMap>

class QLabel;
class QLineEdit;
class QComboBox;
class QPushButton;
class QListWidget;
class QCloseEvent;
class QProgressBar;
class QTimer;

class MainWindow : public QMainWindow {
public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    QLineEdit *editMoney;
    QComboBox *comboProduct;
    QPushButton *orderButton;
    QPushButton *clearButton;
    QPushButton *cancelButton;
    QPushButton *refillButton;
    QProgressBar *progressBar;
    QTimer *brewTimer;
    QList<QPushButton*> productButtons;
    QListWidget *historyList;
    QLabel *totalLabel;
    QLabel *selectedProductLabel;
    QMap<char, double> productPrices;
    QMap<char, QString> productNames;
    double totalSpent;
};

#endif // MAINWINDOW_H