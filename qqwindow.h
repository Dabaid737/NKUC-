#ifndef QQWINDOW_H
#define QQWINDOW_H

#include <QWidget>
#include <QTextEdit>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QScrollBar>
#include <QLabel>
#include <QMouseEvent>
#include <QCloseEvent>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QVector>
#include <QPoint>

class QQWindow : public QWidget {
    Q_OBJECT

public:
    explicit QQWindow(QWidget *parent = nullptr);
    ~QQWindow() override;
    void triggerBossUrge();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private slots:
    void sendMessage();

private:
    // UI
    void initUI();
    void appendMessage(const QString &sender, const QString &msg, bool isUser = false);
    void appendSystemMessage(const QString &msg);
    void setWaitingState(bool waiting);

    // LLM HTTP
    void callLLMHttp(const QString &userMsg);
    QJsonArray buildMessagesJson(const QString &userMsg) const;
    QString parseLLMReply(const QByteArray &data, bool *ok, QString *errorString) const;

    // 窗口组件
    QWidget     *titleBar = nullptr;
    QLabel      *titleLabel = nullptr;
    QPushButton *btnClose = nullptr;
    QTextEdit   *chatDisplay = nullptr;
    QLineEdit   *inputLine = nullptr;
    QPushButton *sendBtn = nullptr;
    QPushButton *btnClear = nullptr;

    // HTTP 管理器
    QNetworkAccessManager *m_networkManager = nullptr;

    // llama-server 地址
    QString m_serverUrl = "http://127.0.0.1:8080/v1/chat/completions";

    // 模型名
    // llama.cpp server 对 model 字段通常不严格检查，但 OpenAI 风格接口需要带上
    QString m_modelName = "local-qwen";

    // 对话历史
    struct ChatMessage {
        QString role;
        QString content;
    };
    QVector<ChatMessage> m_messages;

    // 窗口拖动
    bool   m_dragging = false;
    QPoint m_dragStart;
    QPoint m_windowStart;

    // 状态
    bool m_waitingForReply = false;
signals:
    void bossReplyFinished();
};

#endif // QQWINDOW_H