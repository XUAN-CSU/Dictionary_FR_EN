#ifndef IMEBYPASS_H
#define IMEBYPASS_H

#include <QLineEdit>
#include <QMap>
#include <QKeyEvent>
#include <functional>

enum class InputLanguage {
    English,
    Russian,
    French,
    German,
    Spanish,
    Chinese,
    Japanese,
    Custom
};

class IMEBypassLineEdit : public QLineEdit
{
    Q_OBJECT
    Q_PROPERTY(InputLanguage language READ language WRITE setLanguage NOTIFY languageChanged)

public:
    explicit IMEBypassLineEdit(QWidget *parent = nullptr);
    explicit IMEBypassLineEdit(InputLanguage lang, QWidget *parent = nullptr);

    // 语言相关方法
    InputLanguage language() const;
    void setLanguage(InputLanguage lang);
    void setLanguage(const QString &langName);

    // 重置重音状态
    void resetAccentState();

    // 静态工具方法
    static void convertToIMEBypass(QLineEdit *lineEdit, InputLanguage lang = InputLanguage::English);
    static QString keyCodeToString(int keyCode, InputLanguage lang, bool shiftPressed);
    static QStringList supportedLanguages();
    static QString languageToString(InputLanguage lang);
    static InputLanguage stringToLanguage(const QString &langStr);

signals:
    void languageChanged(InputLanguage lang);
    void rawKeyPressed(int keyCode, const QString &keyText, int scanCode);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    void initialize();

    // 静态语言映射初始化
    static void initializeLanguageMappings();

    // 法语重音处理函数
    static QString handleFrenchAccent(int key, bool isShift, bool &waitingForAccent, QString &currentAccent);

    // 德语重音处理函数
    static QString handleGermanAccent(int key, bool isShift, bool &waitingForAccent, QString &currentAccent);

    // 默认重音处理函数
    static QString handleDefaultAccent(int key, bool isShift, bool &waitingForAccent, QString &currentAccent);

    // 静态映射存储
    static bool s_mappingsInitialized;
    static QMap<InputLanguage, QMap<int, QString>> s_lowerCaseMappings;
    static QMap<InputLanguage, QMap<int, QString>> s_upperCaseMappings;
    static QMap<InputLanguage, QMap<int, QString>> s_shiftMappings;
    static QMap<InputLanguage, std::function<QString(int, bool, bool&, QString&)>> s_accentHandlers;

    // 实例变量
    InputLanguage m_language;
    bool m_waitingForAccent;
    QString m_currentAccent;

    // 法语特殊状态（用于简化处理）
    bool m_frenchAccentWaiting;
    QString m_frenchCurrentAccent;
};

#endif // IMEBYPASS_H
