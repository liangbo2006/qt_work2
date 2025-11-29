// loginwindow.h
#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QMessageBox>
#include <QDialog>
#include <QStackedWidget>

class LoginWindow : public QWidget
{
    Q_OBJECT

public:
    explicit LoginWindow(QWidget *parent = nullptr);

signals:
    void loginSuccess();

private slots:
    void onLoginClicked();
    void showSoftKeyboard();
    void onKeyboardKeyClicked(const QString &key);
    void onKeyboardSpecialKeyClicked(const QString &key);
    void switchInputField();

private:
    void createSoftKeyboard();
    void createNumpad();

    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QPushButton *loginBtn;
    QPushButton *keyboardBtn;
    QPushButton *numpadBtn;
    QPushButton *switchFieldBtn;

    QDialog *keyboardDialog;
    QStackedWidget *inputStack;
    QLineEdit *currentEdit;

    bool isPasswordMode;
};

#endif // LOGINWINDOW_H
