#include "qqwindow.h"

#include <QFont>
#include <QDateTime>
#include <QApplication>
#include <QDir>
#include <QTimer>
#include <QTextCursor>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonDocument>
#include <QJsonValue>
#include <QNetworkRequest>
#include <QUrl>
#include <QDebug>

QQWindow::QQWindow(QWidget *parent)
    : QWidget(parent)
{
    setWindowFlags(Qt::FramelessWindowHint);
    setFixedSize(520, 620);
    setAutoFillBackground(true);

    QPalette p;
    p.setColor(QPalette::Window, QColor("#2c2c2c"));
    setPalette(p);

    m_networkManager = new QNetworkAccessManager(this);

    initUI();

    appendMessage("Q-AI", "✅ 聊天窗口已就绪。请确认 llama-server 已在本地启动。");
    appendSystemMessage("默认请求地址：" + m_serverUrl);
}

QQWindow::~QQWindow() {}

void QQWindow::closeEvent(QCloseEvent *event) {
    deleteLater();
    event->accept();
}

void QQWindow::initUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // ---- 标题栏 ----
    titleBar = new QWidget(this);
    titleBar->setFixedHeight(36);
    titleBar->setStyleSheet("background: #1a1a2e;");

    QHBoxLayout *titleLayout = new QHBoxLayout(titleBar);
    titleLayout->setContentsMargins(10, 0, 5, 0);

    QLabel *iconLabel = new QLabel("💬", titleBar);
    iconLabel->setStyleSheet("font-size: 18px;");
    titleLayout->addWidget(iconLabel);

    titleLabel = new QLabel("Q-AI  本地大模型聊天", titleBar);
    titleLabel->setStyleSheet("color: white; font-size: 14px; font-weight: bold;");
    titleLayout->addWidget(titleLabel);
    titleLayout->addStretch();

    btnClose = new QPushButton("✕", titleBar);
    btnClose->setFixedSize(24, 24);
    btnClose->setStyleSheet(
        "QPushButton { background: #c0392b; color: white; border-radius: 12px; "
        "font-weight: bold; } "
        "QPushButton:hover { background: #e74c3c; }"
        );
    connect(btnClose, &QPushButton::clicked, this, &QWidget::close);
    titleLayout->addWidget(btnClose);
    mainLayout->addWidget(titleBar);

    // ---- 聊天显示区 ----
    chatDisplay = new QTextEdit(this);
    chatDisplay->setReadOnly(true);
    chatDisplay->setStyleSheet(
        "QTextEdit { "
        "background: #1e1e1e; "
        "color: #e0e0e0; "
        "font-size: 14px; "
        "border: none; "
        "padding: 10px; "
        "}"
        "QScrollBar:vertical { "
        "background: #2c2c2c; "
        "width: 8px; "
        "border: none; "
        "}"
        "QScrollBar::handle:vertical { "
        "background: #555; "
        "border-radius: 4px; "
        "min-height: 20px; "
        "}"
        "QScrollBar::add-line:vertical, "
        "QScrollBar::sub-line:vertical { "
        "height: 0px; "
        "}"
        );
    mainLayout->addWidget(chatDisplay);

    // ---- 输入区 ----
    QWidget *inputArea = new QWidget(this);
    inputArea->setFixedHeight(60);
    inputArea->setStyleSheet("background: #333;");

    QHBoxLayout *inputLayout = new QHBoxLayout(inputArea);
    inputLayout->setContentsMargins(10, 8, 10, 8);
    inputLayout->setSpacing(8);

    inputLine = new QLineEdit(inputArea);
    inputLine->setPlaceholderText("输入消息，按 Enter 发送...");
    inputLine->setStyleSheet(
        "QLineEdit { "
        "background: #3a3a3a; "
        "color: white; "
        "font-size: 14px; "
        "border: 1px solid #555; "
        "border-radius: 8px; "
        "padding: 8px 12px; "
        "}"
        "QLineEdit:focus { "
        "border: 1px solid #4a9eff; "
        "}"
        );
    connect(inputLine, &QLineEdit::returnPressed, this, &QQWindow::sendMessage);

    sendBtn = new QPushButton("发送", inputArea);
    sendBtn->setFixedSize(60, 36);
    sendBtn->setStyleSheet(
        "QPushButton { "
        "background: #4a9eff; "
        "color: white; "
        "font-size: 13px; "
        "border: none; "
        "border-radius: 8px; "
        "font-weight: bold; "
        "}"
        "QPushButton:hover { "
        "background: #3a8eef; "
        "}"
        "QPushButton:disabled { "
        "background: #555; "
        "color: #888; "
        "}"
        );
    connect(sendBtn, &QPushButton::clicked, this, &QQWindow::sendMessage);

    btnClear = new QPushButton("🗑", inputArea);
    btnClear->setFixedSize(36, 36);
    btnClear->setStyleSheet(
        "QPushButton { "
        "background: #555; "
        "color: white; "
        "border-radius: 8px; "
        "font-size: 16px; "
        "}"
        "QPushButton:hover { "
        "background: #777; "
        "}"
        );
    connect(btnClear, &QPushButton::clicked, this, [this]() {
        chatDisplay->clear();
        m_messages.clear();
        appendMessage("Q-AI", "对话已清空！");
    });

    inputLayout->addWidget(inputLine, 1);
    inputLayout->addWidget(sendBtn);
    inputLayout->addWidget(btnClear);
    mainLayout->addWidget(inputArea);
}

void QQWindow::sendMessage() {
    if (m_waitingForReply) {
        return;
    }

    QString text = inputLine->text().trimmed();
    if (text.isEmpty()) {
        return;
    }

    appendMessage("你", text, true);
    inputLine->clear();

    setWaitingState(true);
    appendMessage("Q-AI", "🤔 思考中...");

    callLLMHttp(text);
}

void QQWindow::setWaitingState(bool waiting) {
    m_waitingForReply = waiting;

    if (sendBtn) {
        sendBtn->setEnabled(!waiting);
        sendBtn->setText(waiting ? "..." : "发送");
    }

    if (inputLine) {
        inputLine->setEnabled(!waiting);
    }
}

QJsonArray QQWindow::buildMessagesJson(const QString &userMsg) const {
    QJsonArray messages;

    // system prompt
    QJsonObject systemMsg;
    systemMsg["role"] = "system";
    systemMsg["content"] = "你是一个友好的AI助手，请使用简洁、自然、准确的中文回答用户。";
    messages.append(systemMsg);

    // 限制历史长度，避免上下文太长
    int start = qMax(0, m_messages.size() - 10);
    for (int i = start; i < m_messages.size(); ++i) {
        QJsonObject msg;
        msg["role"] = m_messages[i].role;
        msg["content"] = m_messages[i].content;
        messages.append(msg);
    }

    // 当前用户消息
    QJsonObject currentUserMsg;
    currentUserMsg["role"] = "user";
    currentUserMsg["content"] = userMsg;
    messages.append(currentUserMsg);

    return messages;
}

void QQWindow::callLLMHttp(const QString &userMsg) {
    QUrl url(m_serverUrl);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    /*
     * llama-server 的 OpenAI 兼容接口：
     * POST /v1/chat/completions
     *
     * 请求格式类似：
     * {
     *   "model": "local-qwen",
     *   "messages": [
     *     {"role": "system", "content": "..."},
     *     {"role": "user", "content": "..."}
     *   ],
     *   "temperature": 0.7,
     *   "max_tokens": 512,
     *   "stream": false
     * }
     */
    QJsonObject body;
    body["model"] = m_modelName;
    body["messages"] = buildMessagesJson(userMsg);
    body["temperature"] = 0.7;
    body["top_p"] = 0.9;
    body["max_tokens"] = 512;
    body["stream"] = false;

    QJsonDocument doc(body);
    QByteArray data = doc.toJson(QJsonDocument::Compact);

    qDebug() << "=== llama-server 请求 ===";
    qDebug() << "URL:" << m_serverUrl;
    qDebug() << "Body:" << QString::fromUtf8(data);

    QNetworkReply *reply = m_networkManager->post(request, data);

    // 设置超时，避免服务器没有响应时一直卡着
    QTimer *timeoutTimer = new QTimer(reply);
    timeoutTimer->setSingleShot(true);
    timeoutTimer->setInterval(180000); // 180 秒

    connect(timeoutTimer, &QTimer::timeout, reply, [reply]() {
        if (reply->isRunning()) {
            reply->abort();
        }
    });

    timeoutTimer->start();

    connect(reply, &QNetworkReply::finished, this, [this, reply, userMsg]() {
        reply->deleteLater();

        setWaitingState(false);

        // 注意：这里不强行删除“思考中...”，而是直接追加结果。
        // 如果你想删除“思考中...”，后面可以再优化 UI 消息结构。

        if (reply->error() != QNetworkReply::NoError) {
            QString err = reply->errorString();

            QString msg;
            msg += "❌ 请求本地大模型失败。\n\n";
            msg += "错误信息：\n" + err + "\n\n";
            msg += "请检查：\n";
            msg += "1. llama-server.exe 是否已经启动；\n";
            msg += "2. 地址是否是 " + m_serverUrl + "；\n";
            msg += "3. 端口 8080 是否被防火墙或其他程序占用；\n";
            msg += "4. 终端里是否能看到 llama-server 收到请求。";

            appendMessage("Q-AI", msg);
            return;
        }

        QByteArray responseData = reply->readAll();

        qDebug() << "=== llama-server 响应 ===";
        qDebug() << QString::fromUtf8(responseData);

        bool ok = false;
        QString errorString;
        QString assistantReply = parseLLMReply(responseData, &ok, &errorString);

        if (!ok) {
            QString msg;
            msg += "⚠️ 收到了服务器响应，但解析失败。\n\n";
            msg += "原因：\n" + errorString + "\n\n";
            msg += "原始响应前 2000 字符：\n";
            msg += QString::fromUtf8(responseData).left(2000);

            appendMessage("Q-AI", msg);
            return;
        }

        assistantReply = assistantReply.trimmed();

        if (assistantReply.isEmpty()) {
            appendMessage("Q-AI", "⚠️ 模型返回了空回复。");
            return;
        }

        appendMessage("Q-AI", assistantReply);

        // 只有成功回复后才写入历史
        m_messages.append({"user", userMsg});
        m_messages.append({"assistant", assistantReply});
    });
}

QString QQWindow::parseLLMReply(const QByteArray &data, bool *ok, QString *errorString) const {
    if (ok) {
        *ok = false;
    }

    if (errorString) {
        errorString->clear();
    }

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        if (errorString) {
            *errorString = "JSON 解析失败：" + parseError.errorString();
        }
        return QString();
    }

    if (!doc.isObject()) {
        if (errorString) {
            *errorString = "响应不是 JSON 对象。";
        }
        return QString();
    }

    QJsonObject root = doc.object();

    /*
     * 正常 OpenAI-compatible 响应格式：
     *
     * {
     *   "choices": [
     *     {
     *       "message": {
     *         "role": "assistant",
     *         "content": "..."
     *       }
     *     }
     *   ]
     * }
     */
    if (root.contains("choices") && root["choices"].isArray()) {
        QJsonArray choices = root["choices"].toArray();

        if (choices.isEmpty()) {
            if (errorString) {
                *errorString = "choices 数组为空。";
            }
            return QString();
        }

        QJsonObject firstChoice = choices[0].toObject();

        if (firstChoice.contains("message") && firstChoice["message"].isObject()) {
            QJsonObject message = firstChoice["message"].toObject();

            QString content = message["content"].toString();

            if (ok) {
                *ok = true;
            }

            return content;
        }

        /*
         * 有些 completion 接口可能是：
         * {
         *   "choices": [
         *     {
         *       "text": "..."
         *     }
         *   ]
         * }
         */
        if (firstChoice.contains("text")) {
            QString text = firstChoice["text"].toString();

            if (ok) {
                *ok = true;
            }

            return text;
        }

        if (errorString) {
            *errorString = "choices[0] 中没有 message.content 或 text 字段。";
        }
        return QString();
    }

    /*
     * 如果服务器返回错误：
     * {
     *   "error": {
     *     "message": "...",
     *     ...
     *   }
     * }
     */
    if (root.contains("error")) {
        QJsonValue errVal = root["error"];

        if (errVal.isObject()) {
            QJsonObject errObj = errVal.toObject();
            QString msg = errObj["message"].toString();

            if (msg.isEmpty()) {
                msg = QString::fromUtf8(QJsonDocument(errObj).toJson(QJsonDocument::Compact));
            }

            if (errorString) {
                *errorString = "服务器返回错误：" + msg;
            }

            return QString();
        } else {
            if (errorString) {
                *errorString = "服务器返回错误：" + errVal.toString();
            }

            return QString();
        }
    }

    if (errorString) {
        *errorString = "响应中没有 choices 字段。";
    }

    return QString();
}

// ==================== 显示消息 ====================

void QQWindow::appendMessage(const QString &sender, const QString &msg, bool isUser) {
    if (!chatDisplay) {
        return;
    }

    QTextCursor cursor(chatDisplay->document());
    cursor.movePosition(QTextCursor::End);

    QString time = QDateTime::currentDateTime().toString("HH:mm");
    QString alignment = isUser ? "right" : "left";
    QString bgColor = isUser ? "#3a8eef" : "#3a3a3a";
    QString textColor = isUser ? "white" : "#e0e0e0";

    QString safeMsg = msg.toHtmlEscaped();
    safeMsg.replace("\n", "<br>");

    QString html = QString(
                       "<div style='text-align: %1; margin: 6px 0;'>"
                       "  <div style='display: inline-block; background: %2; color: %3; "
                       "    padding: 8px 14px; border-radius: 12px; max-width: 80%%; "
                       "    text-align: left; font-size: 14px;'>"
                       "    <b>%4</b>  <span style='color: #999; font-size: 11px;'>%5</span><br>%6"
                       "  </div>"
                       "</div>"
                       ).arg(alignment, bgColor, textColor, sender.toHtmlEscaped(), time, safeMsg);

    cursor.insertHtml(html);
    cursor.insertBlock();

    QScrollBar *scrollBar = chatDisplay->verticalScrollBar();
    scrollBar->setValue(scrollBar->maximum());
}

void QQWindow::appendSystemMessage(const QString &msg) {
    if (!chatDisplay) {
        return;
    }

    QTextCursor cursor(chatDisplay->document());
    cursor.movePosition(QTextCursor::End);

    QString safeMsg = msg.toHtmlEscaped();
    safeMsg.replace("\n", "<br>");

    QString html = QString(
                       "<div style='text-align: center; margin: 6px 0;'>"
                       "  <span style='color: #888; font-size: 12px;'>%1</span>"
                       "</div>"
                       ).arg(safeMsg);

    cursor.insertHtml(html);
    cursor.insertBlock();

    QScrollBar *scrollBar = chatDisplay->verticalScrollBar();
    scrollBar->setValue(scrollBar->maximum());
}

// ==================== 窗口拖动 ====================

void QQWindow::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && event->pos().y() <= 36) {
        m_dragging = true;
        m_dragStart = event->globalPosition().toPoint();
        m_windowStart = pos();
    }

    QWidget::mousePressEvent(event);
}

void QQWindow::mouseMoveEvent(QMouseEvent *event) {
    if (m_dragging) {
        QPoint delta = event->globalPosition().toPoint() - m_dragStart;
        QPoint newPos = m_windowStart + delta;

        if (QWidget *pw = parentWidget()) {
            newPos.setX(qBound(0, newPos.x(), pw->width()  - width()));
            newPos.setY(qBound(0, newPos.y(), pw->height() - height()));
        }

        move(newPos);
    }

    QWidget::mouseMoveEvent(event);
}

void QQWindow::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
    }

    QWidget::mouseReleaseEvent(event);
}