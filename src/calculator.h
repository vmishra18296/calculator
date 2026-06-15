#ifndef CALCULATOR_H
#define CALCULATOR_H

#include <QLineEdit>
#include <QMainWindow>
#include <QVector>
#include <QString>

class QKeyEvent;

class CalculatorWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit CalculatorWindow(QWidget *parent = nullptr);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private slots:
    void onButtonClicked();

private:
    void buildInterface();
    void appendText(const QString &text);
    void clearDisplay();
    void backspace();
    void calculateResult();
    bool isSafeExpression(const QString &expression) const;
    double evaluateExpression(const QString &expression, bool &ok) const;
    QVector<QString> convertToRpn(const QString &expression, bool &ok) const;
    double evaluateRpn(const QVector<QString> &rpn, bool &ok) const;

    QLineEdit *display;
};

#endif // CALCULATOR_H
