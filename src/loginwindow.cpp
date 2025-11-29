#include "loginwindow.h"
#include <QApplication>
#include <QScreen>  // Qt6 替代 QDesktopWidget
#include <QMessageBox>
#include <QDialog>
#include <QGridLayout>

LoginWindow::LoginWindow(QWidget *parent) : QWidget(parent), isPasswordMode(false)
{
    setWindowTitle("工业生产监控系统 - 登录");
    setFixedSize(400, 350);

    // Qt6 居中显示
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->geometry();
    move(screenGeometry.center() - rect().center());

    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QLabel *titleLabel = new QLabel("🏭 工业生产监控系统");
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("font-size: 24px; font-weight: bold; color: #2E8B57; margin: 20px;");

    usernameEdit = new QLineEdit();
    usernameEdit->setPlaceholderText("🔒 请输入用户名");
    usernameEdit->setMinimumHeight(40);
    usernameEdit->setStyleSheet("QLineEdit { border: 2px solid #CCCCCC; border-radius: 5px; padding: 5px; font-size: 14px; }"
                                "QLineEdit:focus { border-color: #2E8B57; }");

    passwordEdit = new QLineEdit();
    passwordEdit->setPlaceholderText("🔑 请输入密码");
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setMinimumHeight(40);
    passwordEdit->setStyleSheet("QLineEdit { border: 2px solid #CCCCCC; border-radius: 5px; padding: 5px; font-size: 14px; }"
                                "QLineEdit:focus { border-color: #2E8B57; }");

    // 按钮区域
    QWidget *buttonWidget = new QWidget();
    QHBoxLayout *buttonLayout = new QHBoxLayout(buttonWidget);

    loginBtn = new QPushButton("登录");
    loginBtn->setMinimumHeight(40);
    loginBtn->setStyleSheet("QPushButton { background-color: #2E8B57; color: white; border: none; border-radius: 5px; font-size: 16px; font-weight: bold; }"
                            "QPushButton:hover { background-color: #3CB371; }"
                            "QPushButton:pressed { background-color: #228B22; }");

    keyboardBtn = new QPushButton("软键盘");
    keyboardBtn->setMinimumHeight(40);
    keyboardBtn->setStyleSheet("QPushButton { background-color: #4682B4; color: white; border: none; border-radius: 5px; }");

    switchFieldBtn = new QPushButton("切换输入框");
    switchFieldBtn->setMinimumHeight(40);
    switchFieldBtn->setStyleSheet("QPushButton { background-color: #696969; color: white; border: none; border-radius: 5px; }");

    mainLayout->addWidget(titleLabel);
    mainLayout->addWidget(usernameEdit);
    mainLayout->addWidget(passwordEdit);
    mainLayout->addWidget(buttonWidget);

    buttonLayout->addWidget(loginBtn);
    buttonLayout->addWidget(keyboardBtn);
    buttonLayout->addWidget(switchFieldBtn);

    currentEdit = usernameEdit;

    connect(loginBtn, &QPushButton::clicked, this, &LoginWindow::onLoginClicked);
    connect(keyboardBtn, &QPushButton::clicked, this, &LoginWindow::showSoftKeyboard);
    connect(switchFieldBtn, &QPushButton::clicked, this, &LoginWindow::switchInputField);
}

void LoginWindow::onLoginClicked()
{
    QString username = usernameEdit->text();
    QString password = passwordEdit->text();

    if ((username == "ADMIN" && password == "123456") ||
        (username == "USER" && password == "USER123") ||
        (username == "OPERATOR" && password == "OP123")) {
        emit loginSuccess();
    } else {
        QMessageBox::warning(this, "登录失败", "用户名或密码错误！\n\n可用账号：\nadmin/123456\nuser/user123\noperator/op123");
    }
}

void LoginWindow::showSoftKeyboard()
{
    createSoftKeyboard();
}

void LoginWindow::createSoftKeyboard()
{
    QDialog *keyboardDialog = new QDialog(this);
    keyboardDialog->setWindowTitle("软键盘");
    keyboardDialog->setFixedSize(500, 300);

    QVBoxLayout *mainLayout = new QVBoxLayout(keyboardDialog);

    // 当前输入显示
    QLineEdit *displayEdit = new QLineEdit();
    displayEdit->setReadOnly(true);
    displayEdit->setText(currentEdit->text());
    displayEdit->setStyleSheet("font-size: 16px; padding: 5px;");
    mainLayout->addWidget(displayEdit);

    // 键盘布局
    QWidget *keyboardWidget = new QWidget();
    QGridLayout *keyboardLayout = new QGridLayout(keyboardWidget);
    keyboardLayout->setSpacing(2);

    // 键盘按键定义
    QStringList row1 = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "0"};
    QStringList row2 = {"Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P"};
    QStringList row3 = {"A", "S", "D", "F", "G", "H", "J", "K", "L", "退格"};
    QStringList row4 = {"Z", "X", "C", "V", "B", "N", "M", "空格", "清除", "确定"};

    int row = 0;
    // 第一行
    for (int i = 0; i < row1.size(); ++i) {
        QPushButton *btn = new QPushButton(row1[i]);
        btn->setFixedSize(45, 40);
        btn->setStyleSheet("QPushButton { font-size: 14px; }");
        keyboardLayout->addWidget(btn, row, i);
        connect(btn, &QPushButton::clicked, [this, displayEdit, row1, i]() {
            onKeyboardKeyClicked(row1[i]);
            displayEdit->setText(currentEdit->text());
        });
    }
    row++;

    // 第二行
    for (int i = 0; i < row2.size(); ++i) {
        QPushButton *btn = new QPushButton(row2[i]);
        btn->setFixedSize(45, 40);
        btn->setStyleSheet("QPushButton { font-size: 14px; }");
        keyboardLayout->addWidget(btn, row, i);
        connect(btn, &QPushButton::clicked, [this, displayEdit, row2, i]() {
            onKeyboardKeyClicked(row2[i]);
            displayEdit->setText(currentEdit->text());
        });
    }
    row++;

    // 第三行
    for (int i = 0; i < row3.size(); ++i) {
        QPushButton *btn = new QPushButton(row3[i]);
        btn->setFixedSize(45, 40);
        btn->setStyleSheet("QPushButton { font-size: 14px; }");
        keyboardLayout->addWidget(btn, row, i);
        if (row3[i] == "退格") {
            connect(btn, &QPushButton::clicked, [this, displayEdit]() {
                onKeyboardSpecialKeyClicked("BACKSPACE");
                displayEdit->setText(currentEdit->text());
            });
        } else {
            connect(btn, &QPushButton::clicked, [this, displayEdit, row3, i]() {
                onKeyboardKeyClicked(row3[i]);
                displayEdit->setText(currentEdit->text());
            });
        }
    }
    row++;

    // 第四行
    for (int i = 0; i < row4.size(); ++i) {
        QPushButton *btn = new QPushButton(row4[i]);
        if (row4[i] == "空格") {
            btn->setFixedSize(90, 40);
        } else if (row4[i] == "清除" || row4[i] == "确定") {
            btn->setFixedSize(65, 40);
        } else {
            btn->setFixedSize(45, 40);
        }
        btn->setStyleSheet("QPushButton { font-size: 14px; }");
        keyboardLayout->addWidget(btn, row, i);

        if (row4[i] == "空格") {
            connect(btn, &QPushButton::clicked, [this, displayEdit]() {
                onKeyboardKeyClicked(" ");
                displayEdit->setText(currentEdit->text());
            });
        } else if (row4[i] == "清除") {
            connect(btn, &QPushButton::clicked, [this, displayEdit]() {
                onKeyboardSpecialKeyClicked("CLEAR");
                displayEdit->setText(currentEdit->text());
            });
        } else if (row4[i] == "确定") {
            connect(btn, &QPushButton::clicked, keyboardDialog, &QDialog::accept);
        } else {
            connect(btn, &QPushButton::clicked, [this, displayEdit, row4, i]() {
                onKeyboardKeyClicked(row4[i]);
                displayEdit->setText(currentEdit->text());
            });
        }
    }

    mainLayout->addWidget(keyboardWidget);
    keyboardDialog->exec();
}

void LoginWindow::onKeyboardKeyClicked(const QString &key)
{
    if (currentEdit) {
        currentEdit->insert(key);
    }
}

void LoginWindow::onKeyboardSpecialKeyClicked(const QString &key)
{
    if (!currentEdit) return;

    if (key == "BACKSPACE") {
        currentEdit->backspace();
    } else if (key == "CLEAR") {
        currentEdit->clear();
    }
}

void LoginWindow::switchInputField()
{
    if (currentEdit == usernameEdit) {
        currentEdit = passwordEdit;
        switchFieldBtn->setText("切换到用户名");
    } else {
        currentEdit = usernameEdit;
        switchFieldBtn->setText("切换到密码");
    }
}
