#include "calculator.h"

#include <cmath>
#include <QGridLayout>
#include <QKeyEvent>
#include <QPushButton>
#include <QRegularExpression>
#include <QStack>
#include <QVector>

CalculatorWindow::CalculatorWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Modern Scientific Calculator");
    setMinimumSize(460, 680);
    buildInterface();
}

void CalculatorWindow::buildInterface()
{
    auto *central = new QWidget(this);
    setCentralWidget(central);

    display = new QLineEdit;
    display->setReadOnly(true);
    display->setAlignment(Qt::AlignRight);
    display->setMinimumHeight(72);
    display->setText("0");
    display->setStyleSheet(
        "QLineEdit {"
        "  background: #1f1f2b;"
        "  color: #ffffff;"
        "  border: none;"
        "  padding: 0 16px;"
        "  font-size: 32px;"
        "  border-radius: 14px;"
        "}"
    );

    auto *buttonLayout = new QGridLayout;
    buttonLayout->setSpacing(10);

    const QString buttons[7][5] = {
        {"C", "⌫", "(", ")", "^"},
        {"sin", "cos", "tan", "ln", "log"},
        {"√", "π", "e", "exp", ""},
        {"7", "8", "9", "÷", ""},
        {"4", "5", "6", "×", ""},
        {"1", "2", "3", "-", ""},
        {"0", ".", "=", "+", ""},
    };

    for (int row = 0; row < 7; ++row) {
        for (int col = 0; col < 5; ++col) {
            const QString label = buttons[row][col];
            if (label.isEmpty()) {
                continue;
            }

            auto *button = new QPushButton(label);
            button->setMinimumSize(76, 64);
            button->setCursor(Qt::PointingHandCursor);
            button->setStyleSheet(
                "QPushButton {"
                "  border-radius: 14px;"
                "  color: #ffffff;"
                "  font-size: 18px;"
                "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #2f3340, stop:1 #242734);"
                "}"
                "QPushButton:hover { background: #484f68; }"
                "QPushButton:pressed { background: #202332; }"
            );

            if (label == "=") {
                button->setStyleSheet(
                    "QPushButton {"
                    "  border-radius: 14px;"
                    "  color: #ffffff;"
                    "  font-size: 22px;"
                    "  background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #ff9f1c, stop:1 #ff7b00);"
                    "}"
                    "QPushButton:hover { background: #e68b15; }"
                    "QPushButton:pressed { background: #c36a10; }"
                );
            }

            connect(button, &QPushButton::clicked, this, &CalculatorWindow::onButtonClicked);
            buttonLayout->addWidget(button, row, col);
        }
    }

    auto *outerLayout = new QVBoxLayout(central);
    outerLayout->setContentsMargins(16, 16, 16, 16);
    outerLayout->setSpacing(16);
    outerLayout->addWidget(display);
    outerLayout->addLayout(buttonLayout);

    central->setStyleSheet("background: #151623;");
}

void CalculatorWindow::onButtonClicked()
{
    auto *button = qobject_cast<QPushButton *>(sender());
    if (!button) {
        return;
    }

    const QString text = button->text();
    if (text == "C") {
        clearDisplay();
    } else if (text == "⌫") {
        backspace();
    } else if (text == "=") {
        calculateResult();
    } else if (text == "sin" || text == "cos" || text == "tan" || text == "ln" || text == "log" || text == "exp") {
        appendText(text + "(");
    } else if (text == "√") {
        appendText("sqrt(");
    } else {
        appendText(text);
    }
}

void CalculatorWindow::appendText(const QString &text)
{
    QString current = display->text();
    if (current == "0" && text != ".") {
        current.clear();
    }
    display->setText(current + text);
}

void CalculatorWindow::clearDisplay()
{
    display->setText("0");
}

void CalculatorWindow::backspace()
{
    QString current = display->text();
    current.chop(1);
    if (current.isEmpty()) {
        current = "0";
    }
    display->setText(current);
}

void CalculatorWindow::calculateResult()
{
    QString expression = display->text();
    expression.replace("×", "*");
    expression.replace("÷", "/");
    expression.replace("π", "pi");

    bool ok = false;
    const double result = evaluateExpression(expression, ok);
    if (!ok || qIsNaN(result) || qIsInf(result)) {
        display->setText("Error");
        return;
    }

    display->setText(QString::number(result, 'g', 12));
}

bool CalculatorWindow::isSafeExpression(const QString &expression) const
{
    const QRegularExpression safeRegex(R"(^[0-9A-Za-zπ\.\+\-\*/\^\(\) ]+$)");
    return safeRegex.match(expression).hasMatch();
}

QVector<QString> CalculatorWindow::convertToRpn(const QString &expression, bool &ok) const
{
    ok = false;
    QString expr = expression;
    expr.remove(' ');
    if (expr.isEmpty() || !isSafeExpression(expr)) {
        return {};
    }

    QVector<QString> output;
    QStack<QString> ops;
    QString previous;
    const QChar piChar = u'π';

    auto precedence = [&](const QString &op) {
        if (op == "+" || op == "-") {
            return 1;
        }
        if (op == "*" || op == "/") {
            return 2;
        }
        if (op == "^") {
            return 3;
        }
        return 0;
    };

    auto isRightAssociative = [&](const QString &op) {
        return op == "^";
    };

    int i = 0;
    while (i < expr.size()) {
        const QChar ch = expr[i];
        if (ch.isDigit() || ch == '.') {
            int start = i;
            while (i < expr.size() && (expr[i].isDigit() || expr[i] == '.')) {
                ++i;
            }
            output.append(expr.mid(start, i - start));
            previous = "n";
            continue;
        }

        if (ch.isLetter() || ch == piChar) {
            int start = i;
            while (i < expr.size() && (expr[i].isLetter() || expr[i] == piChar)) {
                ++i;
            }
            const QString token = expr.mid(start, i - start);
            if (token == "pi" || token == "e") {
                output.append(token);
                previous = "n";
            } else {
                ops.push(token);
                previous = "f";
            }
            continue;
        }

        if (ch == '(') {
            ops.push("(");
            previous = "(";
            ++i;
            continue;
        }

        if (ch == ')') {
            while (!ops.isEmpty() && ops.top() != "(") {
                output.append(ops.pop());
            }
            if (ops.isEmpty() || ops.top() != "(") {
                return {};
            }
            ops.pop();
            if (!ops.isEmpty() && ops.top() != "(" && ops.top()[0].isLetter()) {
                output.append(ops.pop());
            }
            previous = ")";
            ++i;
            continue;
        }

        const QString op(ch);
        if (op == "+" || op == "-" || op == "*" || op == "/" || op == "^") {
            if (op == "-" && (previous.isEmpty() || previous == "(" || previous == "+" || previous == "-" || previous == "*" || previous == "/")) {
                output.append("0");
            }

            while (!ops.isEmpty() && ops.top() != "(" && ((isRightAssociative(op) ? precedence(ops.top()) > precedence(op) : precedence(ops.top()) >= precedence(op)))) {
                output.append(ops.pop());
            }
            ops.push(op);
            previous = op;
            ++i;
            continue;
        }

        return {};
    }

    while (!ops.isEmpty()) {
        if (ops.top() == "(" || ops.top() == ")") {
            return {};
        }
        output.append(ops.pop());
    }

    ok = !output.isEmpty();
    return output;
}

double CalculatorWindow::evaluateRpn(const QVector<QString> &rpn, bool &ok) const
{
    ok = false;
    QStack<double> stack;

    for (const QString &token : rpn) {
        bool isNumber = false;
        const double value = token.toDouble(&isNumber);
        if (isNumber) {
            stack.push(value);
            continue;
        }

        if (token == "pi") {
            stack.push(M_PI);
            continue;
        }
        if (token == "e") {
            stack.push(M_E);
            continue;
        }

        if (token == "sin" || token == "cos" || token == "tan" || token == "log" || token == "ln" || token == "exp" || token == "sqrt") {
            if (stack.isEmpty()) {
                return 0.0;
            }
            const double value = stack.pop();
            double result = 0.0;
            if (token == "sin") {
                result = std::sin(value);
            } else if (token == "cos") {
                result = std::cos(value);
            } else if (token == "tan") {
                result = std::tan(value);
            } else if (token == "log") {
                if (value <= 0.0) {
                    return 0.0;
                }
                result = std::log10(value);
            } else if (token == "ln") {
                if (value <= 0.0) {
                    return 0.0;
                }
                result = std::log(value);
            } else if (token == "exp") {
                result = std::exp(value);
            } else if (token == "sqrt") {
                if (value < 0.0) {
                    return 0.0;
                }
                result = std::sqrt(value);
            }
            if (qIsNaN(result) || qIsInf(result)) {
                return 0.0;
            }
            stack.push(result);
            continue;
        }

        if (stack.size() < 2) {
            return 0.0;
        }

        const double right = stack.pop();
        const double left = stack.pop();
        double result = 0.0;

        if (token == "+") {
            result = left + right;
        } else if (token == "-") {
            result = left - right;
        } else if (token == "*") {
            result = left * right;
        } else if (token == "/") {
            if (qFuzzyIsNull(right)) {
                return 0.0;
            }
            result = left / right;
        } else if (token == "^") {
            result = std::pow(left, right);
        } else {
            return 0.0;
        }

        if (qIsNaN(result) || qIsInf(result)) {
            return 0.0;
        }
        stack.push(result);
    }

    if (stack.size() != 1) {
        return 0.0;
    }

    ok = true;
    return stack.pop();
}

double CalculatorWindow::evaluateExpression(const QString &expression, bool &ok) const
{
    const QVector<QString> rpn = convertToRpn(expression, ok);
    if (!ok) {
        return 0.0;
    }
    return evaluateRpn(rpn, ok);
}

void CalculatorWindow::keyPressEvent(QKeyEvent *event)
{
    const int key = event->key();
    if (key >= Qt::Key_0 && key <= Qt::Key_9) {
        appendText(QString::number(key - Qt::Key_0));
        return;
    }

    if (key == Qt::Key_Period || key == Qt::Key_Comma) {
        appendText(".");
        return;
    }

    if (key == Qt::Key_Plus) {
        appendText("+");
        return;
    }
    if (key == Qt::Key_Minus) {
        appendText("-");
        return;
    }
    if (key == Qt::Key_Asterisk) {
        appendText("×");
        return;
    }
    if (key == Qt::Key_Slash) {
        appendText("÷");
        return;
    }
    if (key == Qt::Key_AsciiCircum) {
        appendText("^");
        return;
    }
    if (key == Qt::Key_ParenLeft) {
        appendText("(");
        return;
    }
    if (key == Qt::Key_ParenRight) {
        appendText(")");
        return;
    }
    if (key == Qt::Key_Backspace) {
        backspace();
        return;
    }
    if (key == Qt::Key_Delete) {
        clearDisplay();
        return;
    }
    if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Equal) {
        calculateResult();
        return;
    }

    QMainWindow::keyPressEvent(event);
}
