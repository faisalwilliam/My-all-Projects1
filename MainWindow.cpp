#include "MainWindow.h"
#include <QApplication>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QStatusBar>
#include <QDoubleValidator>
#include <QIcon>
#include <QString>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QKeySequence>
#include <QMessageBox>
#include <QFont>
#include <QPixmap>
#include <QTabWidget>
#include <QListWidget>
#include <QDateTime>
#include <QFile>
#include <QTextStream>
#include <QCloseEvent>
#include <QStandardPaths>
#include <QInputDialog>
#include <QProgressBar>
#include <QTimer>
#include <QDialog>
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QDialogButtonBox>

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent), totalSpent(0.0) {
    setWindowTitle("CafeMachine");
    setWindowIcon(QIcon("kaffe.png"));

    // Initialize Product Data
    productPrices = {
        {'K', 12.00}, {'E', 14.00}, {'C', 11.50}, {'L', 13.00}, {'P', 13.50}
    };

    // Load prices from file to override defaults
    QString pricePath = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/CafeMachine_prices.txt";
    QFile priceFile(pricePath);
    if (priceFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&priceFile);
        while (!in.atEnd()) {
            QString line = in.readLine();
            QStringList parts = line.split(" ");
            if (parts.size() >= 2 && !parts[0].isEmpty()) {
                char key = parts[0].at(0).toLatin1();
                double price = parts[1].toDouble();
                if (productPrices.contains(key)) {
                    productPrices[key] = price;
                }
            }
        }
        priceFile.close();
    }

    productNames = {
        {'K', "Kaffe"}, {'E', "Espresso"}, {'C', "Choklad"}, {'L', "Kaffe Latte"}, {'P', "Cappuccino"}
    };

    // Create Menu Bar
    QMenu *fileMenu = menuBar()->addMenu("File");
    QAction *exitAction = new QAction("Exit", this);
    exitAction->setShortcut(QKeySequence("Ctrl+Q"));
    fileMenu->addAction(exitAction);
    connect(exitAction, &QAction::triggered, this, &MainWindow::close);

    // Create Help Menu
    QMenu *helpMenu = menuBar()->addMenu("Help");
    QAction *aboutAction = new QAction("About", this);
    helpMenu->addAction(aboutAction);
    connect(aboutAction, &QAction::triggered, [this]() {
        QMessageBox::about(this, "About CafeMachine",
                           "CafeMachine v1.0\n\nA simple GUI for ordering coffee.\nCreated with C++ and Qt.");
    });

    // Create View Menu
    QMenu *viewMenu = menuBar()->addMenu("View");
    QAction *darkModeAction = new QAction("Dark Mode", this);
    darkModeAction->setCheckable(true);
    viewMenu->addAction(darkModeAction);
    connect(darkModeAction, &QAction::toggled, [this](bool checked) {
        if (checked) {
            qApp->setStyleSheet("QWidget { background-color: #2b2b2b; color: #ffffff; }"
                                "QLineEdit { background-color: #3b3b3b; color: #ffffff; border: 1px solid #555; }"
                                "QListWidget { background-color: #3b3b3b; color: #ffffff; }"
                                "QComboBox { background-color: #3b3b3b; color: #ffffff; }"
                                "QMenu { background-color: #2b2b2b; color: #ffffff; }"
                                "QMenuBar { background-color: #2b2b2b; color: #ffffff; }");
            centralWidget()->setStyleSheet("#centralWidget { background-color: #2b2b2b; }");
        } else {
            qApp->setStyleSheet("");
            centralWidget()->setStyleSheet("#centralWidget { background-color: #ECECEC; }");
        }
    });

    // Create Admin Menu
    QMenu *adminMenu = menuBar()->addMenu("Admin");
    QAction *loginAction = new QAction("Login", this);
    adminMenu->addAction(loginAction);
    connect(loginAction, &QAction::triggered, [this]() {
        bool ok;
        QString password = QInputDialog::getText(this, "Admin Login", "Enter Password:", QLineEdit::Password, "", &ok);
        if (ok && password == "1234") {
            refillButton->show();
            statusBar()->showMessage("Admin mode enabled.", 3000);
        }
    });
    
    QAction *settingsAction = new QAction("Settings", this);
    adminMenu->addAction(settingsAction);
    connect(settingsAction, &QAction::triggered, [this]() {
        QDialog dialog(this);
        dialog.setWindowTitle("Edit Prices");
        QFormLayout form(&dialog);

        QList<QDoubleSpinBox*> spinBoxes;
        QList<char> keys = {'K', 'E', 'C', 'L', 'P'};

        for (char key : keys) {
            QDoubleSpinBox *spin = new QDoubleSpinBox(&dialog);
            spin->setRange(0, 100);
            spin->setValue(productPrices[key]);
            spin->setPrefix("kr ");
            form.addRow(productNames[key], spin);
            spinBoxes.append(spin);
        }

        QDialogButtonBox buttonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, Qt::Horizontal, &dialog);
        QPushButton *resetButton = buttonBox.addButton("Reset Defaults", QDialogButtonBox::ResetRole);
        connect(resetButton, &QPushButton::clicked, [&]() {
            QMap<char, double> defaults = {
                {'K', 12.00}, {'E', 14.00}, {'C', 11.50}, {'L', 13.00}, {'P', 13.50}
            };
            for (int i = 0; i < keys.size(); ++i) {
                spinBoxes[i]->setValue(defaults[keys[i]]);
            }
        });

        form.addRow(&buttonBox);
        connect(&buttonBox, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
        connect(&buttonBox, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

        if (dialog.exec() == QDialog::Accepted) {
            for (int i = 0; i < keys.size(); ++i) {
                productPrices[keys[i]] = spinBoxes[i]->value();
            }

            // Save prices to file
            QString pricePath = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/CafeMachine_prices.txt";
            QFile priceFile(pricePath);
            if (priceFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&priceFile);
                for (char key : keys) {
                    out << key << " " << productPrices[key] << "\n";
                }
                priceFile.close();
            }

            // Update Combo Box Text
            for (int i = 0; i < comboProduct->count(); ++i) {
                char key = comboProduct->itemData(i).toChar().toLatin1();
                comboProduct->setItemText(i, QString("%1 (%2 kr)").arg(productNames[key]).arg(productPrices[key], 0, 'f', 2));
            }
            // Update selected label
            int idx = comboProduct->currentIndex();
            selectedProductLabel->setText("Selected: " + comboProduct->itemText(idx));
        }
    });

    QWidget *centralWidget = new QWidget(this);
    centralWidget->setObjectName("centralWidget");
    centralWidget->setStyleSheet("#centralWidget { background-color: #ECECEC; }");
    setCentralWidget(centralWidget);

    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    layout->setSizeConstraint(QLayout::SetFixedSize);

    QTabWidget *tabWidget = new QTabWidget(this);
    layout->addWidget(tabWidget);

    // --- Order Tab ---
    QWidget *orderTab = new QWidget();
    QVBoxLayout *orderLayout = new QVBoxLayout(orderTab);

    // Logo Image at the top
    QLabel *logoLabel = new QLabel(orderTab);
    logoLabel->setPixmap(QPixmap("logo.png").scaledToHeight(80, Qt::SmoothTransformation));
    logoLabel->setAlignment(Qt::AlignCenter);
    orderLayout->addWidget(logoLabel);

    // Create a larger font for the labels
    QFont labelFont;
    labelFont.setPointSize(12);

    // 1. Product Selection
    QLabel *labelProduct = new QLabel("Select Product:", orderTab);
    labelProduct->setFont(labelFont);
    orderLayout->addWidget(labelProduct);

    comboProduct = new QComboBox(orderTab);
    comboProduct->addItem(QIcon("kaffe.png"), QString("%1 (%2 kr)").arg(productNames['K']).arg(productPrices['K'], 0, 'f', 2), 'K');
    comboProduct->addItem(QIcon("espresso.png"), QString("%1 (%2 kr)").arg(productNames['E']).arg(productPrices['E'], 0, 'f', 2), 'E');
    comboProduct->addItem(QIcon("choklad.png"), QString("%1 (%2 kr)").arg(productNames['C']).arg(productPrices['C'], 0, 'f', 2), 'C');
    comboProduct->addItem(QIcon("latte.png"), QString("%1 (%2 kr)").arg(productNames['L']).arg(productPrices['L'], 0, 'f', 2), 'L');
    comboProduct->addItem(QIcon("cappuccino.png"), QString("%1 (%2 kr)").arg(productNames['P']).arg(productPrices['P'], 0, 'f', 2), 'P');

    // Create buttons for each product with different colors
    QGridLayout *productGrid = new QGridLayout();
    auto addProductBtn = [&](QString name, QString color, int index) {
        QPushButton *btn = new QPushButton(name, orderTab);
        btn->setStyleSheet(QString("background-color: %1; color: white; font-weight: bold; border-radius: 5px; padding: 8px;").arg(color));
        connect(btn, &QPushButton::clicked, [this, index]() {
            comboProduct->setCurrentIndex(index);
            selectedProductLabel->setText("Selected: " + comboProduct->itemText(index));
        });
        productGrid->addWidget(btn, index / 3, index % 3);
        productButtons.append(btn);
    };

    addProductBtn("Kaffe", "#795548", 0);      // Brown
    addProductBtn("Espresso", "#3E2723", 1);   // Dark Brown/Black
    addProductBtn("Choklad", "#E64A19", 2);    // Deep Orange
    addProductBtn("Latte", "#F57F17", 3);      // Orange/Yellow
    addProductBtn("Cappuccino", "#5D4037", 4); // Dark Brown

    orderLayout->addLayout(productGrid);
    comboProduct->hide();

    // Label to show selected product
    selectedProductLabel = new QLabel("Selected: None", orderTab);
    selectedProductLabel->setFont(labelFont);
    selectedProductLabel->setAlignment(Qt::AlignCenter);
    selectedProductLabel->setStyleSheet("font-weight: bold; color: #4CAF50;");
    orderLayout->addWidget(selectedProductLabel);

    // 2. Money Input
    QLabel *labelMoney = new QLabel("Insert Money (kr):", orderTab);
    labelMoney->setFont(labelFont);
    orderLayout->addWidget(labelMoney);

    editMoney = new QLineEdit(orderTab);
    QDoubleValidator *validator = new QDoubleValidator(0.0, 1000.0, 2, editMoney);
    validator->setNotation(QDoubleValidator::StandardNotation);
    editMoney->setValidator(validator);
    orderLayout->addWidget(editMoney);

    progressBar = new QProgressBar(orderTab);
    progressBar->setRange(0, 100);
    progressBar->setStyleSheet("QProgressBar::chunk { background-color: #795548; } QProgressBar { text-align: center; }");
    progressBar->hide();
    orderLayout->addWidget(progressBar);

    // 3. Buttons
    QHBoxLayout *buttonLayout = new QHBoxLayout();

    orderButton = new QPushButton("Order", orderTab);
    orderButton->setStyleSheet("background-color: #4CAF50; color: white; font-weight: bold; border-radius: 5px; padding: 5px;");
    orderButton->setDefault(true);
    orderButton->setEnabled(false);
    buttonLayout->addWidget(orderButton);

    clearButton = new QPushButton("Clear", orderTab);
    clearButton->setStyleSheet("background-color: #f44336; color: white; font-weight: bold; border-radius: 5px; padding: 5px;");
    buttonLayout->addWidget(clearButton);

    cancelButton = new QPushButton("Cancel", orderTab);
    cancelButton->setStyleSheet("background-color: #FF9800; color: white; font-weight: bold; border-radius: 5px; padding: 5px;");
    cancelButton->setEnabled(false);
    buttonLayout->addWidget(cancelButton);

    refillButton = new QPushButton("Refill", orderTab);
    refillButton->setStyleSheet("background-color: #2196F3; color: white; font-weight: bold; border-radius: 5px; padding: 5px;");
    refillButton->hide(); // Hidden by default
    buttonLayout->addWidget(refillButton);

    orderLayout->addLayout(buttonLayout);
    tabWidget->addTab(orderTab, "Order");

    // --- History Tab ---
    QWidget *historyTab = new QWidget();
    QVBoxLayout *historyLayout = new QVBoxLayout(historyTab);
    historyList = new QListWidget(historyTab);
    historyLayout->addWidget(historyList);

    totalLabel = new QLabel("Total Spent: 0.00 kr", historyTab);
    totalLabel->setAlignment(Qt::AlignRight);
    historyLayout->addWidget(totalLabel);

    tabWidget->addTab(historyTab, "History");

    // 4. Logic Connections
    connect(editMoney, &QLineEdit::textChanged, [this](const QString &text) {
        orderButton->setEnabled(!text.isEmpty());
    });
    connect(editMoney, &QLineEdit::returnPressed, [this]() {
        orderButton->animateClick();
    });

    brewTimer = new QTimer(this);
    connect(brewTimer, &QTimer::timeout, [this]() {
        int val = progressBar->value();
        if (val < 100) {
            progressBar->setValue(val + 2); // Increment progress
        } else {
            // Brewing finished
            brewTimer->stop();
            progressBar->hide();

            // --- Execute Transaction Logic ---
            double money = editMoney->text().toDouble();
            double price = 0.0;
            QString productName;
            char productChar = comboProduct->currentData().toChar().toLatin1();

            price = productPrices.value(productChar, 0.0);
            productName = productNames.value(productChar, "Unknown");

            double change = money - price;
            QString statusMsg = QString("Success! You bought %1. Your change is %2 kr.")
                                    .arg(productName).arg(change);
            statusBar()->showMessage(statusMsg, 10000);

            // Add to history
            QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss");
            historyList->addItem(QString("[%1] %2 - %3 kr").arg(timestamp, productName).arg(price));

            // Update total
            totalSpent += price;
            totalLabel->setText(QString("Total Spent: %1 kr").arg(totalSpent, 0, 'f', 2));

            // Reset UI
            editMoney->clear();
            comboProduct->setCurrentIndex(0);
            selectedProductLabel->setText("Selected: None");

            // Re-enable controls
            editMoney->setEnabled(true);
            clearButton->setEnabled(true);
            cancelButton->setEnabled(false);
            refillButton->setEnabled(true);
            for (auto btn : productButtons) btn->setEnabled(true);
        }
    });

    connect(orderButton, &QPushButton::clicked, [this]() {
        double money = editMoney->text().toDouble();
        double price = 0.0;
        QString productName;
        char productChar = comboProduct->currentData().toChar().toLatin1();

        price = productPrices.value(productChar, 0.0);
        productName = productNames.value(productChar, "Unknown");

        if (money < price) {
            statusBar()->showMessage("Not enough money! Please insert more.", 4000);
            return;
        }

        // Start Brewing Process
        // Disable inputs to prevent changes during brew
        orderButton->setEnabled(false);
        editMoney->setEnabled(false);
        clearButton->setEnabled(false);
        cancelButton->setEnabled(true);
        refillButton->setEnabled(false);
        for (auto btn : productButtons) btn->setEnabled(false);

        progressBar->setValue(0);
        progressBar->show();
        brewTimer->start(50); // Update every 50ms
    });

    connect(clearButton, &QPushButton::clicked, [this]() {
        editMoney->clear();
        comboProduct->setCurrentIndex(0);
        selectedProductLabel->setText("Selected: None");
        statusBar()->clearMessage();
    });

    connect(cancelButton, &QPushButton::clicked, [this]() {
        brewTimer->stop();
        progressBar->hide();
        progressBar->setValue(0);
        statusBar()->showMessage("Order Cancelled.", 3000);

        editMoney->setEnabled(true);
        clearButton->setEnabled(true);
        refillButton->setEnabled(true);
        cancelButton->setEnabled(false);
        for (auto btn : productButtons) btn->setEnabled(true);
        orderButton->setEnabled(!editMoney->text().isEmpty());
    });

    connect(refillButton, &QPushButton::clicked, [this]() {
        statusBar()->showMessage("Machine refilled successfully!", 3000);
    });

    // Load history from file
    QString path = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/CafeMachine_history.txt";
    QFile file(path);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&file);
        while (!in.atEnd()) {
            QString line = in.readLine();
            if (!line.isEmpty()) {
                historyList->addItem(line);
                // Parse price from line: "[HH:mm:ss] Product - 12.00 kr"
                int dashIndex = line.lastIndexOf(" - ");
                if (dashIndex != -1) {
                    QString priceStr = line.mid(dashIndex + 3).remove(" kr");
                    totalSpent += priceStr.toDouble();
                }
            }
        }
        file.close();
    }
    totalLabel->setText(QString("Total Spent: %1 kr").arg(totalSpent, 0, 'f', 2));
}

void MainWindow::closeEvent(QCloseEvent *event) {
    QString path = QStandardPaths::writableLocation(QStandardPaths::HomeLocation) + "/CafeMachine_history.txt";
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        for (int i = 0; i < historyList->count(); ++i) {
            out << historyList->item(i)->text() << "\n";
        }
        file.close();
    }
    event->accept();
}