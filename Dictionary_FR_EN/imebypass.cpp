#include "imebypass.h"
#include <QApplication>
#include <QDebug>
#include <QSet>
#include <functional>

#ifdef Q_OS_WINDOWS
#include <windows.h>
#endif

// Initialize static members
bool IMEBypassLineEdit::s_mappingsInitialized = false;
QMap<InputLanguage, QMap<int, QString>> IMEBypassLineEdit::s_lowerCaseMappings;
QMap<InputLanguage, QMap<int, QString>> IMEBypassLineEdit::s_upperCaseMappings;
QMap<InputLanguage, QMap<int, QString>> IMEBypassLineEdit::s_shiftMappings;
QMap<InputLanguage, std::function<QString(int, bool, bool&, QString&)>> IMEBypassLineEdit::s_accentHandlers;

IMEBypassLineEdit::IMEBypassLineEdit(QWidget *parent)
    : QLineEdit(parent), m_language(InputLanguage::English),
      m_waitingForAccent(false)
{
    initialize();
}

IMEBypassLineEdit::IMEBypassLineEdit(InputLanguage lang, QWidget *parent)
    : QLineEdit(parent), m_language(lang),
      m_waitingForAccent(false)
{
    initialize();
}

void IMEBypassLineEdit::initialize()
{
    // Configure to bypass IME
    setAttribute(Qt::WA_InputMethodEnabled, false);
    setInputMethodHints(Qt::ImhNoAutoUppercase | Qt::ImhNoPredictiveText |
                       Qt::ImhSensitiveData | Qt::ImhNoEditMenu);

    // Initialize language mappings
    initializeLanguageMappings();
}

void IMEBypassLineEdit::initializeLanguageMappings()
{
    if (s_mappingsInitialized) return;

    // ========== ENGLISH ==========
    QMap<int, QString> engLower;
    QMap<int, QString> engUpper;
    QMap<int, QString> engShift;

    // Letters
    for (int i = Qt::Key_A; i <= Qt::Key_Z; i++) {
        engLower[i] = QString(QChar('a' + (i - Qt::Key_A)));
        engUpper[i] = QString(QChar('A' + (i - Qt::Key_A)));
    }

    // Numbers and symbols
    engLower[Qt::Key_0] = "0"; engUpper[Qt::Key_0] = "0"; engShift[Qt::Key_0] = ")";
    engLower[Qt::Key_1] = "1"; engUpper[Qt::Key_1] = "1"; engShift[Qt::Key_1] = "!";
    engLower[Qt::Key_2] = "2"; engUpper[Qt::Key_2] = "2"; engShift[Qt::Key_2] = "@";
    engLower[Qt::Key_3] = "3"; engUpper[Qt::Key_3] = "3"; engShift[Qt::Key_3] = "#";
    engLower[Qt::Key_4] = "4"; engUpper[Qt::Key_4] = "4"; engShift[Qt::Key_4] = "$";
    engLower[Qt::Key_5] = "5"; engUpper[Qt::Key_5] = "5"; engShift[Qt::Key_5] = "%";
    engLower[Qt::Key_6] = "6"; engUpper[Qt::Key_6] = "6"; engShift[Qt::Key_6] = "^";
    engLower[Qt::Key_7] = "7"; engUpper[Qt::Key_7] = "7"; engShift[Qt::Key_7] = "&";
    engLower[Qt::Key_8] = "8"; engUpper[Qt::Key_8] = "8"; engShift[Qt::Key_8] = "*";
    engLower[Qt::Key_9] = "9"; engUpper[Qt::Key_9] = "9"; engShift[Qt::Key_9] = "(";

    engLower[Qt::Key_Minus] = "-"; engUpper[Qt::Key_Minus] = "-"; engShift[Qt::Key_Minus] = "_";
    engLower[Qt::Key_Equal] = "="; engUpper[Qt::Key_Equal] = "="; engShift[Qt::Key_Equal] = "+";
    engLower[Qt::Key_Comma] = ","; engUpper[Qt::Key_Comma] = ","; engShift[Qt::Key_Comma] = "<";
    engLower[Qt::Key_Period] = "."; engUpper[Qt::Key_Period] = "."; engShift[Qt::Key_Period] = ">";
    engLower[Qt::Key_Slash] = "/"; engUpper[Qt::Key_Slash] = "/"; engShift[Qt::Key_Slash] = "?";
    engLower[Qt::Key_Semicolon] = ";"; engUpper[Qt::Key_Semicolon] = ";"; engShift[Qt::Key_Semicolon] = ":";
    engLower[Qt::Key_Apostrophe] = "'"; engUpper[Qt::Key_Apostrophe] = "'"; engShift[Qt::Key_Apostrophe] = "\"";
    engLower[Qt::Key_BracketLeft] = "["; engUpper[Qt::Key_BracketLeft] = "["; engShift[Qt::Key_BracketLeft] = "{";
    engLower[Qt::Key_BracketRight] = "]"; engUpper[Qt::Key_BracketRight] = "]"; engShift[Qt::Key_BracketRight] = "}";
    engLower[Qt::Key_Backslash] = "\\"; engUpper[Qt::Key_Backslash] = "\\"; engShift[Qt::Key_Backslash] = "|";
    engLower[Qt::Key_QuoteLeft] = "`"; engUpper[Qt::Key_QuoteLeft] = "`"; engShift[Qt::Key_QuoteLeft] = "~";
    engLower[Qt::Key_Space] = " "; engUpper[Qt::Key_Space] = " ";

    s_lowerCaseMappings[InputLanguage::English] = engLower;
    s_upperCaseMappings[InputLanguage::English] = engUpper;
    s_shiftMappings[InputLanguage::English] = engShift;

    // ========== RUSSIAN (Cyrillic) ==========
    QMap<int, QString> rusLower;
    QMap<int, QString> rusUpper;
    QMap<int, QString> rusShift;

    // Russian keyboard layout mapping (QWERTY-based)
    // Lowercase
    rusLower[Qt::Key_A] = "ф"; rusUpper[Qt::Key_A] = "Ф";
    rusLower[Qt::Key_B] = "и"; rusUpper[Qt::Key_B] = "И";
    rusLower[Qt::Key_C] = "с"; rusUpper[Qt::Key_C] = "С";
    rusLower[Qt::Key_D] = "в"; rusUpper[Qt::Key_D] = "В";
    rusLower[Qt::Key_E] = "у"; rusUpper[Qt::Key_E] = "У";
    rusLower[Qt::Key_F] = "а"; rusUpper[Qt::Key_F] = "А";
    rusLower[Qt::Key_G] = "п"; rusUpper[Qt::Key_G] = "П";
    rusLower[Qt::Key_H] = "р"; rusUpper[Qt::Key_H] = "Р";
    rusLower[Qt::Key_I] = "ш"; rusUpper[Qt::Key_I] = "Ш";
    rusLower[Qt::Key_J] = "о"; rusUpper[Qt::Key_J] = "О";
    rusLower[Qt::Key_K] = "л"; rusUpper[Qt::Key_K] = "Л";
    rusLower[Qt::Key_L] = "д"; rusUpper[Qt::Key_L] = "Д";
    rusLower[Qt::Key_M] = "ь"; rusUpper[Qt::Key_M] = "Ь";
    rusLower[Qt::Key_N] = "т"; rusUpper[Qt::Key_N] = "Т";
    rusLower[Qt::Key_O] = "щ"; rusUpper[Qt::Key_O] = "Щ";
    rusLower[Qt::Key_P] = "з"; rusUpper[Qt::Key_P] = "З";
    rusLower[Qt::Key_Q] = "й"; rusUpper[Qt::Key_Q] = "Й";
    rusLower[Qt::Key_R] = "к"; rusUpper[Qt::Key_R] = "К";
    rusLower[Qt::Key_S] = "ы"; rusUpper[Qt::Key_S] = "Ы";
    rusLower[Qt::Key_T] = "е"; rusUpper[Qt::Key_T] = "Е";
    rusLower[Qt::Key_U] = "г"; rusUpper[Qt::Key_U] = "Г";
    rusLower[Qt::Key_V] = "м"; rusUpper[Qt::Key_V] = "М";
    rusLower[Qt::Key_W] = "ц"; rusUpper[Qt::Key_W] = "Ц";
    rusLower[Qt::Key_X] = "ч"; rusUpper[Qt::Key_X] = "Ч";
    rusLower[Qt::Key_Y] = "н"; rusUpper[Qt::Key_Y] = "Н";
    rusLower[Qt::Key_Z] = "я"; rusUpper[Qt::Key_Z] = "Я";

    // Russian symbols
    rusLower[Qt::Key_0] = "0"; rusUpper[Qt::Key_0] = "0"; rusShift[Qt::Key_0] = ")";
    rusLower[Qt::Key_1] = "1"; rusUpper[Qt::Key_1] = "1"; rusShift[Qt::Key_1] = "!";
    rusLower[Qt::Key_2] = "2"; rusUpper[Qt::Key_2] = "2"; rusShift[Qt::Key_2] = "\"";
    rusLower[Qt::Key_3] = "3"; rusUpper[Qt::Key_3] = "3"; rusShift[Qt::Key_3] = "№";
    rusLower[Qt::Key_4] = "4"; rusUpper[Qt::Key_4] = "4"; rusShift[Qt::Key_4] = ";";
    rusLower[Qt::Key_5] = "5"; rusUpper[Qt::Key_5] = "5"; rusShift[Qt::Key_5] = "%";
    rusLower[Qt::Key_6] = "6"; rusUpper[Qt::Key_6] = "6"; rusShift[Qt::Key_6] = ":";
    rusLower[Qt::Key_7] = "7"; rusUpper[Qt::Key_7] = "7"; rusShift[Qt::Key_7] = "?";
    rusLower[Qt::Key_8] = "8"; rusUpper[Qt::Key_8] = "8"; rusShift[Qt::Key_8] = "*";
    rusLower[Qt::Key_9] = "9"; rusUpper[Qt::Key_9] = "9"; rusShift[Qt::Key_9] = "(";

    rusLower[Qt::Key_Minus] = "-"; rusUpper[Qt::Key_Minus] = "-"; rusShift[Qt::Key_Minus] = "_";
    rusLower[Qt::Key_Equal] = "="; rusUpper[Qt::Key_Equal] = "="; rusShift[Qt::Key_Equal] = "+";
    rusLower[Qt::Key_Comma] = ","; rusUpper[Qt::Key_Comma] = ","; rusShift[Qt::Key_Comma] = "<";
    rusLower[Qt::Key_Period] = "."; rusUpper[Qt::Key_Period] = "."; rusShift[Qt::Key_Period] = ">";
    rusLower[Qt::Key_Slash] = "/"; rusUpper[Qt::Key_Slash] = "/"; rusShift[Qt::Key_Slash] = "?";
    rusLower[Qt::Key_Semicolon] = ";"; rusUpper[Qt::Key_Semicolon] = ";"; rusShift[Qt::Key_Semicolon] = ":";
    rusLower[Qt::Key_Apostrophe] = "'"; rusUpper[Qt::Key_Apostrophe] = "'"; rusShift[Qt::Key_Apostrophe] = "\"";
    rusLower[Qt::Key_BracketLeft] = "["; rusUpper[Qt::Key_BracketLeft] = "["; rusShift[Qt::Key_BracketLeft] = "{";
    rusLower[Qt::Key_BracketRight] = "]"; rusUpper[Qt::Key_BracketRight] = "]"; rusShift[Qt::Key_BracketRight] = "}";
    rusLower[Qt::Key_Backslash] = "\\"; rusUpper[Qt::Key_Backslash] = "\\"; rusShift[Qt::Key_Backslash] = "/";
    rusLower[Qt::Key_QuoteLeft] = "`"; rusUpper[Qt::Key_QuoteLeft] = "`"; rusShift[Qt::Key_QuoteLeft] = "~";
    rusLower[Qt::Key_Space] = " "; rusUpper[Qt::Key_Space] = " ";

    s_lowerCaseMappings[InputLanguage::Russian] = rusLower;
    s_upperCaseMappings[InputLanguage::Russian] = rusUpper;
    s_shiftMappings[InputLanguage::Russian] = rusShift;

    // ========== FRENCH (AZERTY layout) ==========
    QMap<int, QString> freLower;
    QMap<int, QString> freUpper;
    QMap<int, QString> freShift;

    // French AZERTY layout
    freLower[Qt::Key_A] = "q"; freUpper[Qt::Key_A] = "Q";
    freLower[Qt::Key_B] = "b"; freUpper[Qt::Key_B] = "B";
    freLower[Qt::Key_C] = "c"; freUpper[Qt::Key_C] = "C";
    freLower[Qt::Key_D] = "d"; freUpper[Qt::Key_D] = "D";
    freLower[Qt::Key_E] = "e"; freUpper[Qt::Key_E] = "E";
    freLower[Qt::Key_F] = "f"; freUpper[Qt::Key_F] = "F";
    freLower[Qt::Key_G] = "g"; freUpper[Qt::Key_G] = "G";
    freLower[Qt::Key_H] = "h"; freUpper[Qt::Key_H] = "H";
    freLower[Qt::Key_I] = "i"; freUpper[Qt::Key_I] = "I";
    freLower[Qt::Key_J] = "j"; freUpper[Qt::Key_J] = "J";
    freLower[Qt::Key_K] = "k"; freUpper[Qt::Key_K] = "K";
    freLower[Qt::Key_L] = "l"; freUpper[Qt::Key_L] = "L";
    freLower[Qt::Key_M] = ","; freUpper[Qt::Key_M] = "?";
    freLower[Qt::Key_N] = "n"; freUpper[Qt::Key_N] = "N";
    freLower[Qt::Key_O] = "o"; freUpper[Qt::Key_O] = "O";
    freLower[Qt::Key_P] = "p"; freUpper[Qt::Key_P] = "P";
    freLower[Qt::Key_Q] = "a"; freUpper[Qt::Key_Q] = "A";
    freLower[Qt::Key_R] = "r"; freUpper[Qt::Key_R] = "R";
    freLower[Qt::Key_S] = "s"; freUpper[Qt::Key_S] = "S";
    freLower[Qt::Key_T] = "t"; freUpper[Qt::Key_T] = "T";
    freLower[Qt::Key_U] = "u"; freUpper[Qt::Key_U] = "U";
    freLower[Qt::Key_V] = "v"; freUpper[Qt::Key_V] = "V";
    freLower[Qt::Key_W] = "z"; freUpper[Qt::Key_W] = "Z";
    freLower[Qt::Key_X] = "x"; freUpper[Qt::Key_X] = "X";
    freLower[Qt::Key_Y] = "y"; freUpper[Qt::Key_Y] = "Y";
    freLower[Qt::Key_Z] = "w"; freUpper[Qt::Key_Z] = "W";

    // French symbols
    freLower[Qt::Key_0] = "à"; freUpper[Qt::Key_0] = "0"; freShift[Qt::Key_0] = ")";
    freLower[Qt::Key_1] = "&"; freUpper[Qt::Key_1] = "1"; freShift[Qt::Key_1] = "!";
    freLower[Qt::Key_2] = "é"; freUpper[Qt::Key_2] = "2"; freShift[Qt::Key_2] = "\"";
    freLower[Qt::Key_3] = "\""; freUpper[Qt::Key_3] = "3"; freShift[Qt::Key_3] = "#";
    freLower[Qt::Key_4] = "'"; freUpper[Qt::Key_4] = "4"; freShift[Qt::Key_4] = "$";
    freLower[Qt::Key_5] = "("; freUpper[Qt::Key_5] = "5"; freShift[Qt::Key_5] = "%";
    freLower[Qt::Key_6] = "-"; freUpper[Qt::Key_6] = "6"; freShift[Qt::Key_6] = "^";
    freLower[Qt::Key_7] = "è"; freUpper[Qt::Key_7] = "7"; freShift[Qt::Key_7] = "&";
    freLower[Qt::Key_8] = "_"; freUpper[Qt::Key_8] = "8"; freShift[Qt::Key_8] = "*";
    freLower[Qt::Key_9] = "ç"; freUpper[Qt::Key_9] = "9"; freShift[Qt::Key_9] = "(";

    freLower[Qt::Key_Minus] = ")"; freUpper[Qt::Key_Minus] = "°"; freShift[Qt::Key_Minus] = "_";
    freLower[Qt::Key_Equal] = "="; freUpper[Qt::Key_Equal] = "+"; freShift[Qt::Key_Equal] = "+";
    freLower[Qt::Key_Comma] = ","; freUpper[Qt::Key_Comma] = "?"; freShift[Qt::Key_Comma] = ";";
    freLower[Qt::Key_Period] = ";"; freUpper[Qt::Key_Period] = "."; freShift[Qt::Key_Period] = ":";
    freLower[Qt::Key_Slash] = ":"; freUpper[Qt::Key_Slash] = "/"; freShift[Qt::Key_Slash] = "!";
    freLower[Qt::Key_Semicolon] = "m"; freUpper[Qt::Key_Semicolon] = "M"; freShift[Qt::Key_Semicolon] = "M";
    freLower[Qt::Key_Apostrophe] = "ù"; freUpper[Qt::Key_Apostrophe] = "%"; freShift[Qt::Key_Apostrophe] = "£";
    freLower[Qt::Key_BracketLeft] = "^"; freUpper[Qt::Key_BracketLeft] = "¨"; freShift[Qt::Key_BracketLeft] = "{";
    freLower[Qt::Key_BracketRight] = "$"; freUpper[Qt::Key_BracketRight] = "£"; freShift[Qt::Key_BracketRight] = "}";
    freLower[Qt::Key_Backslash] = "*"; freUpper[Qt::Key_Backslash] = "µ"; freShift[Qt::Key_Backslash] = "|";
    freLower[Qt::Key_QuoteLeft] = "²"; freUpper[Qt::Key_QuoteLeft] = "~"; freShift[Qt::Key_QuoteLeft] = "~";
    freLower[Qt::Key_Space] = " "; freUpper[Qt::Key_Space] = " ";

    s_lowerCaseMappings[InputLanguage::French] = freLower;
    s_upperCaseMappings[InputLanguage::French] = freUpper;
    s_shiftMappings[InputLanguage::French] = freShift;

    // ========== GERMAN (QWERTZ layout) ==========
    QMap<int, QString> gerLower;
    QMap<int, QString> gerUpper;
    QMap<int, QString> gerShift;

    // German QWERTZ layout
    gerLower[Qt::Key_A] = "a"; gerUpper[Qt::Key_A] = "A";
    gerLower[Qt::Key_B] = "b"; gerUpper[Qt::Key_B] = "B";
    gerLower[Qt::Key_C] = "c"; gerUpper[Qt::Key_C] = "C";
    gerLower[Qt::Key_D] = "d"; gerUpper[Qt::Key_D] = "D";
    gerLower[Qt::Key_E] = "e"; gerUpper[Qt::Key_E] = "E";
    gerLower[Qt::Key_F] = "f"; gerUpper[Qt::Key_F] = "F";
    gerLower[Qt::Key_G] = "g"; gerUpper[Qt::Key_G] = "G";
    gerLower[Qt::Key_H] = "h"; gerUpper[Qt::Key_H] = "H";
    gerLower[Qt::Key_I] = "i"; gerUpper[Qt::Key_I] = "I";
    gerLower[Qt::Key_J] = "j"; gerUpper[Qt::Key_J] = "J";
    gerLower[Qt::Key_K] = "k"; gerUpper[Qt::Key_K] = "K";
    gerLower[Qt::Key_L] = "l"; gerUpper[Qt::Key_L] = "L";
    gerLower[Qt::Key_M] = "m"; gerUpper[Qt::Key_M] = "M";
    gerLower[Qt::Key_N] = "n"; gerUpper[Qt::Key_N] = "N";
    gerLower[Qt::Key_O] = "o"; gerUpper[Qt::Key_O] = "O";
    gerLower[Qt::Key_P] = "p"; gerUpper[Qt::Key_P] = "P";
    gerLower[Qt::Key_Q] = "q"; gerUpper[Qt::Key_Q] = "Q";
    gerLower[Qt::Key_R] = "r"; gerUpper[Qt::Key_R] = "R";
    gerLower[Qt::Key_S] = "s"; gerUpper[Qt::Key_S] = "S";
    gerLower[Qt::Key_T] = "t"; gerUpper[Qt::Key_T] = "T";
    gerLower[Qt::Key_U] = "u"; gerUpper[Qt::Key_U] = "U";
    gerLower[Qt::Key_V] = "v"; gerUpper[Qt::Key_V] = "V";
    gerLower[Qt::Key_W] = "w"; gerUpper[Qt::Key_W] = "W";
    gerLower[Qt::Key_X] = "x"; gerUpper[Qt::Key_X] = "X";
    gerLower[Qt::Key_Y] = "z"; gerUpper[Qt::Key_Y] = "Z";  // Y and Z swapped
    gerLower[Qt::Key_Z] = "y"; gerUpper[Qt::Key_Z] = "Y";

    // German symbols
    gerLower[Qt::Key_0] = "0"; gerUpper[Qt::Key_0] = "0"; gerShift[Qt::Key_0] = "=";
    gerLower[Qt::Key_1] = "1"; gerUpper[Qt::Key_1] = "1"; gerShift[Qt::Key_1] = "!";
    gerLower[Qt::Key_2] = "2"; gerUpper[Qt::Key_2] = "2"; gerShift[Qt::Key_2] = "\"";
    gerLower[Qt::Key_3] = "3"; gerUpper[Qt::Key_3] = "3"; gerShift[Qt::Key_3] = "§";
    gerLower[Qt::Key_4] = "4"; gerUpper[Qt::Key_4] = "4"; gerShift[Qt::Key_4] = "$";
    gerLower[Qt::Key_5] = "5"; gerUpper[Qt::Key_5] = "5"; gerShift[Qt::Key_5] = "%";
    gerLower[Qt::Key_6] = "6"; gerUpper[Qt::Key_6] = "6"; gerShift[Qt::Key_6] = "&";
    gerLower[Qt::Key_7] = "7"; gerUpper[Qt::Key_7] = "7"; gerShift[Qt::Key_7] = "/";
    gerLower[Qt::Key_8] = "8"; gerUpper[Qt::Key_8] = "8"; gerShift[Qt::Key_8] = "(";
    gerLower[Qt::Key_9] = "9"; gerUpper[Qt::Key_9] = "9"; gerShift[Qt::Key_9] = ")";

    gerLower[Qt::Key_Minus] = "-"; gerUpper[Qt::Key_Minus] = "-"; gerShift[Qt::Key_Minus] = "_";
    gerLower[Qt::Key_Equal] = "ß"; gerUpper[Qt::Key_Equal] = "?"; gerShift[Qt::Key_Equal] = "`";
    gerLower[Qt::Key_Comma] = ","; gerUpper[Qt::Key_Comma] = ","; gerShift[Qt::Key_Comma] = ";";
    gerLower[Qt::Key_Period] = "."; gerUpper[Qt::Key_Period] = "."; gerShift[Qt::Key_Period] = ":";
    gerLower[Qt::Key_Slash] = "-"; gerUpper[Qt::Key_Slash] = "_"; gerShift[Qt::Key_Slash] = "?";
    gerLower[Qt::Key_Semicolon] = "ü"; gerUpper[Qt::Key_Semicolon] = "Ü"; gerShift[Qt::Key_Semicolon] = "Ü";
    gerLower[Qt::Key_Apostrophe] = "ä"; gerUpper[Qt::Key_Apostrophe] = "Ä"; gerShift[Qt::Key_Apostrophe] = "Ä";
    gerLower[Qt::Key_BracketLeft] = "ö"; gerUpper[Qt::Key_BracketLeft] = "Ö"; gerShift[Qt::Key_BracketLeft] = "Ö";
    gerLower[Qt::Key_BracketRight] = "+"; gerUpper[Qt::Key_BracketRight] = "*"; gerShift[Qt::Key_BracketRight] = "~";
    gerLower[Qt::Key_Backslash] = "#"; gerUpper[Qt::Key_Backslash] = "'"; gerShift[Qt::Key_Backslash] = "'";
    gerLower[Qt::Key_QuoteLeft] = "^"; gerUpper[Qt::Key_QuoteLeft] = "°"; gerShift[Qt::Key_QuoteLeft] = "°";
    gerLower[Qt::Key_Space] = " "; gerUpper[Qt::Key_Space] = " ";

    s_lowerCaseMappings[InputLanguage::German] = gerLower;
    s_upperCaseMappings[InputLanguage::German] = gerUpper;
    s_shiftMappings[InputLanguage::German] = gerShift;

    // ========== SPANISH (QWERTY layout) ==========
    QMap<int, QString> espLower;
    QMap<int, QString> espUpper;
    QMap<int, QString> espShift;

    // Spanish QWERTY layout (same as English but with special characters)
    for (int i = Qt::Key_A; i <= Qt::Key_Z; i++) {
        espLower[i] = QString(QChar('a' + (i - Qt::Key_A)));
        espUpper[i] = QString(QChar('A' + (i - Qt::Key_A)));
    }

    // Spanish symbols - mostly same as English
    espLower[Qt::Key_0] = "0"; espUpper[Qt::Key_0] = "0"; espShift[Qt::Key_0] = ")";
    espLower[Qt::Key_1] = "1"; espUpper[Qt::Key_1] = "1"; espShift[Qt::Key_1] = "!";
    espLower[Qt::Key_2] = "2"; espUpper[Qt::Key_2] = "2"; espShift[Qt::Key_2] = "\"";
    espLower[Qt::Key_3] = "3"; espUpper[Qt::Key_3] = "3"; espShift[Qt::Key_3] = "·";
    espLower[Qt::Key_4] = "4"; espUpper[Qt::Key_4] = "4"; espShift[Qt::Key_4] = "$";
    espLower[Qt::Key_5] = "5"; espUpper[Qt::Key_5] = "5"; espShift[Qt::Key_5] = "%";
    espLower[Qt::Key_6] = "6"; espUpper[Qt::Key_6] = "6"; espShift[Qt::Key_6] = "&";
    espLower[Qt::Key_7] = "7"; espUpper[Qt::Key_7] = "7"; espShift[Qt::Key_7] = "/";
    espLower[Qt::Key_8] = "8"; espUpper[Qt::Key_8] = "8"; espShift[Qt::Key_8] = "(";
    espLower[Qt::Key_9] = "9"; espUpper[Qt::Key_9] = "9"; espShift[Qt::Key_9] = ")";

    espLower[Qt::Key_Minus] = "-"; espUpper[Qt::Key_Minus] = "-"; espShift[Qt::Key_Minus] = "_";
    espLower[Qt::Key_Equal] = "="; espUpper[Qt::Key_Equal] = "="; espShift[Qt::Key_Equal] = "+";
    espLower[Qt::Key_Comma] = ","; espUpper[Qt::Key_Comma] = ","; espShift[Qt::Key_Comma] = ";";
    espLower[Qt::Key_Period] = "."; espUpper[Qt::Key_Period] = "."; espShift[Qt::Key_Period] = ":";
    espLower[Qt::Key_Slash] = "/"; espUpper[Qt::Key_Slash] = "/"; espShift[Qt::Key_Slash] = "?";
    espLower[Qt::Key_Semicolon] = "ñ"; espUpper[Qt::Key_Semicolon] = "Ñ"; espShift[Qt::Key_Semicolon] = "Ñ";
    espLower[Qt::Key_Apostrophe] = "'"; espUpper[Qt::Key_Apostrophe] = "'"; espShift[Qt::Key_Apostrophe] = "\"";
    espLower[Qt::Key_BracketLeft] = "`"; espUpper[Qt::Key_BracketLeft] = "´"; espShift[Qt::Key_BracketLeft] = "[";
    espLower[Qt::Key_BracketRight] = "+"; espUpper[Qt::Key_BracketRight] = "¨"; espShift[Qt::Key_BracketRight] = "]";
    espLower[Qt::Key_Backslash] = "ç"; espUpper[Qt::Key_Backslash] = "Ç"; espShift[Qt::Key_Backslash] = "}";
    espLower[Qt::Key_QuoteLeft] = "<"; espUpper[Qt::Key_QuoteLeft] = ">"; espShift[Qt::Key_QuoteLeft] = "\\";
    espLower[Qt::Key_Space] = " "; espUpper[Qt::Key_Space] = " ";

    s_lowerCaseMappings[InputLanguage::Spanish] = espLower;
    s_upperCaseMappings[InputLanguage::Spanish] = espUpper;
    s_shiftMappings[InputLanguage::Spanish] = espShift;

    // Initialize accent handlers
    s_accentHandlers[InputLanguage::French] = &handleFrenchAccent;
    s_accentHandlers[InputLanguage::German] = &handleGermanAccent;
    s_accentHandlers[InputLanguage::Spanish] = &handleGermanAccent;  // Similar to German
    s_accentHandlers[InputLanguage::English] = &handleDefaultAccent;
    s_accentHandlers[InputLanguage::Russian] = &handleDefaultAccent;

    s_mappingsInitialized = true;
}

QString IMEBypassLineEdit::handleFrenchAccent(int key, bool isShift, bool &waitingForAccent, QString &currentAccent)
{
    qDebug() << "=== French Accent Handler ===";
    qDebug() << "Input - Key:" << key << ", Shift:" << isShift;
    qDebug() << "State - Waiting:" << waitingForAccent << ", Current Accent:" << currentAccent;

    // ==============================================
    // 1. 处理重音组合状态（已经按了重音键，等待字母）
    // ==============================================
    if (waitingForAccent) {
        // 获取基础字母
        QString baseChar;

        // 只处理字母键 (A-Z)
        if (key >= Qt::Key_A && key <= Qt::Key_Z) {
            baseChar = QString(QChar('a' + (key - Qt::Key_A)));
            if (isShift) baseChar = baseChar.toUpper();

            qDebug() << "Base character for accent:" << baseChar;

            if (!baseChar.isEmpty() && baseChar.length() == 1) {
                QChar baseLetter = baseChar[0];
                QChar accentedLetter;

                // 法语所有重音映射
                static const QMap<QString, QMap<QChar, QChar>> frenchAccentMap = {
                    // 长音符 Accent circonflexe (^)
                    {"^", {
                        {'a', QChar(0x00E2)}, {'e', QChar(0x00EA)}, {'i', QChar(0x00EE)},
                        {'o', QChar(0x00F4)}, {'u', QChar(0x00FB)}, {'A', QChar(0x00C2)},
                        {'E', QChar(0x00CA)}, {'I', QChar(0x00CE)}, {'O', QChar(0x00D4)},
                        {'U', QChar(0x00DB)}
                    }},
                    // 分音符 Tréma (¨)
                    {"¨", {
                        {'a', QChar(0x00E4)}, {'e', QChar(0x00EB)}, {'i', QChar(0x00EF)},
                        {'o', QChar(0x00F6)}, {'u', QChar(0x00FC)}, {'y', QChar(0x00FF)},
                        {'A', QChar(0x00C4)}, {'E', QChar(0x00CB)}, {'I', QChar(0x00CF)},
                        {'O', QChar(0x00D6)}, {'U', QChar(0x00DC)}, {'Y', QChar(0x0178)}
                    }},
                    // 钝音符 Accent grave (`)
                    {"`", {
                        {'a', QChar(0x00E0)}, {'e', QChar(0x00E8)}, {'i', QChar(0x00EC)},
                        {'o', QChar(0x00F2)}, {'u', QChar(0x00F9)}, {'A', QChar(0x00C0)},
                        {'E', QChar(0x00C8)}, {'I', QChar(0x00CC)}, {'O', QChar(0x00D2)},
                        {'U', QChar(0x00D9)}
                    }},
                    // 尖音符 Accent aigu (´) - 只能用于 e/E
                    {"´", {
                        {'e', QChar(0x00E9)}, {'E', QChar(0x00C9)}
                    }}
                };

                // 检查是否支持的重音组合
                if (frenchAccentMap.contains(currentAccent) &&
                    frenchAccentMap[currentAccent].contains(baseLetter)) {

                    accentedLetter = frenchAccentMap[currentAccent][baseLetter];

                    qDebug() << "Created accented character: " << accentedLetter
                             << " (U+" << QString::number(accentedLetter.unicode(), 16).toUpper() << ")"
                             << " for combination: " << currentAccent << " + " << baseLetter;

                    // 重置重音状态
                    waitingForAccent = false;
                    currentAccent.clear();

                    return QString(accentedLetter);
                } else {
                    qDebug() << "Unsupported accent combination: " << currentAccent << " + " << baseLetter;
                    qDebug() << "Supported combinations for '" << currentAccent << "':";
                    if (frenchAccentMap.contains(currentAccent)) {
                        for (auto it = frenchAccentMap[currentAccent].constBegin();
                             it != frenchAccentMap[currentAccent].constEnd(); ++it) {
                            qDebug() << "  " << it.key() << " → " << it.value();
                        }
                    }
                }
            }
        }

        // 如果不支持的重音组合或不是字母键，重置状态
        qDebug() << "Resetting accent state (unsupported key or combination)";
        waitingForAccent = false;
        currentAccent.clear();

        // 对于非字母键，返回空字符串，让常规处理
        return "";
    }

    // ==============================================
    // 2. 检查是否是重音键（开始重音组合）
    // ==============================================

    // 2.1 长音符 ^ (circumflex) - 法语键盘上的 [ 键
    if (key == Qt::Key_BracketLeft && !isShift) {
        qDebug() << "Setting circumflex accent (^) state";
        waitingForAccent = true;
        currentAccent = "^";
        return ""; // 不立即输出，等待下一个字母
    }

    // 2.2 分音符 ¨ (trema/diaeresis) - Shift + [
    else if (key == Qt::Key_BracketLeft && isShift) {
        qDebug() << "Setting trema accent (¨) state";
        waitingForAccent = true;
        currentAccent = "¨";
        return "";
    }

    // 2.3 尖音符 ´ (accent aigu) - 可能需要特殊处理
    // 在法语AZERTY键盘上，é 通常直接映射到数字键 2
    // 但如果要支持 ´ + e 的组合，可以这样处理：
    else if (key == Qt::Key_QuoteLeft && !isShift) {
        // ` 键（通常用于钝音符，但也可以用于尖音符组合）
        // 在实际法语键盘上，尖音符通常有专用键
        qDebug() << "Setting acute accent (´) state";
        waitingForAccent = true;
        currentAccent = "´";
        return "";
    }

    // 2.4 钝音符 ` (accent grave) - 可能已经有直接映射
    // 在法语键盘上，è, à, ù 通常有直接映射

    // ==============================================
    // 3. 检查是否是已经直接映射的法语特殊字符
    // ==============================================
    if (!isShift) {
        switch (key) {
            // 数字键上的直接映射（法语AZERTY布局）
            case Qt::Key_2:
                qDebug() << "Direct mapping: 2 → é";
                return "é";  // é
            case Qt::Key_7:
                qDebug() << "Direct mapping: 7 → è";
                return "è";  // è
            case Qt::Key_0:
                qDebug() << "Direct mapping: 0 → à";
                return "à";  // à
            case Qt::Key_9:
                qDebug() << "Direct mapping: 9 → ç";
                return "ç";  // ç
            case Qt::Key_Apostrophe:
                qDebug() << "Direct mapping: ' → ù";
                return "ù";  // ù
            case Qt::Key_6:
                qDebug() << "Direct mapping: 6 → - (hyphen)";
                return "-";  // 连字符
            case Qt::Key_8:
                qDebug() << "Direct mapping: 8 → _ (underscore)";
                return "_";  // 下划线
        }
    } else {
        // Shift + 数字键的映射
        switch (key) {
            case Qt::Key_2:
                qDebug() << "Direct mapping: Shift+2 → \"";
                return "\"";  // 引号
            case Qt::Key_7:
                qDebug() << "Direct mapping: Shift+7 → &";
                return "&";   // and符号
            case Qt::Key_0:
                qDebug() << "Direct mapping: Shift+0 → )";
                return ")";   // 右括号
            case Qt::Key_9:
                qDebug() << "Direct mapping: Shift+9 → (";
                return "(";   // 左括号
        }
    }

    // ==============================================
    // 4. 特殊符号键的直接映射
    // ==============================================
    if (!isShift) {
        switch (key) {
            case Qt::Key_Minus:
                qDebug() << "Direct mapping: - → )";
                return ")";   // 右括号
            case Qt::Key_Comma:
                qDebug() << "Direct mapping: , → ,";
                return ",";   // 逗号
            case Qt::Key_Period:
                qDebug() << "Direct mapping: . → ;";
                return ";";   // 分号
            case Qt::Key_Slash:
                qDebug() << "Direct mapping: / → :";
                return ":";   // 冒号
            case Qt::Key_Semicolon:
                qDebug() << "Direct mapping: ; → m";
                return "m";   // m 键的特殊位置
            case Qt::Key_QuoteLeft:
                qDebug() << "Direct mapping: ` → ²";
                return "²";   // 平方符号
        }
    } else {
        // Shift + 符号键
        switch (key) {
            case Qt::Key_Minus:
                qDebug() << "Direct mapping: Shift+- → °";
                return "°";   // 度符号
            case Qt::Key_Comma:
                qDebug() << "Direct mapping: Shift+, → ?";
                return "?";   // 问号
            case Qt::Key_Period:
                qDebug() << "Direct mapping: Shift+. → .";
                return ".";   // 句点
            case Qt::Key_Slash:
                qDebug() << "Direct mapping: Shift+/ → !";
                return "!";   // 感叹号
            case Qt::Key_Semicolon:
                qDebug() << "Direct mapping: Shift+; → M";
                return "M";   // 大写 M
            case Qt::Key_QuoteLeft:
                qDebug() << "Direct mapping: Shift+` → ~";
                return "~";   // 波浪号
        }
    }

    // 不是重音键或法语特殊字符，返回空字符串让常规处理
    qDebug() << "Not a French accent key, passing to regular handler";
    return "";
}



// ========== 德语重音处理函数 ==========
QString IMEBypassLineEdit::handleGermanAccent(int key, bool isShift, bool &waitingForAccent, QString &currentAccent)
{
    // 定义德语重音映射 (Umlauts)
    static const QMap<QString, QMap<QChar, QChar>> germanAccentMap = {
        {"¨", { // Umlaut (变音符号)
            {'a', 0x00E4}, {'e', 0x00EB}, {'i', 0x00EF},
            {'o', 0x00F6}, {'u', 0x00FC}, {'A', 0x00C4},
            {'E', 0x00CB}, {'I', 0x00CF}, {'O', 0x00D6},
            {'U', 0x00DC}, {'y', 0x00FF}, {'Y', 0x0178}
        }}
    };

    // 处理重音组合状态
    if (waitingForAccent) {
        // 获取基础字母
        QString baseChar;

        if (key >= Qt::Key_A && key <= Qt::Key_Z) {
            baseChar = QString(QChar('a' + (key - Qt::Key_A)));
            if (isShift) baseChar = baseChar.toUpper();

            // 德语QWERTZ的特殊映射
            if (key == Qt::Key_Y) baseChar = isShift ? "Z" : "z";
            if (key == Qt::Key_Z) baseChar = isShift ? "Y" : "y";
        }

        if (!baseChar.isEmpty() && baseChar.length() == 1) {
            QChar baseLetter = baseChar[0];

            // 检查是否支持的重音组合
            if (germanAccentMap.contains(currentAccent) &&
                germanAccentMap[currentAccent].contains(baseLetter)) {

                QChar accentedLetter = germanAccentMap[currentAccent][baseLetter];

                // 重置重音状态
                waitingForAccent = false;
                currentAccent.clear();

                return QString(accentedLetter);
            }
        }

        // 如果不支持的重音组合，重置状态并返回原字母
        waitingForAccent = false;
        QString originalChar = baseChar.isEmpty() ? "" : baseChar;
        currentAccent.clear();
        return originalChar;
    }

    // 检查是否是重音键
    if (key == Qt::Key_BracketLeft && isShift) {
        // ¨ 键 (Umlaut) with Shift
        waitingForAccent = true;
        currentAccent = "¨";
        return ""; // 不立即输出，等待下一个字母
    }

    // 检查是否已经是直接映射的德语特殊字符
    if (!isShift) {
        switch (key) {
            case Qt::Key_Semicolon: return "ü";
            case Qt::Key_Apostrophe: return "ä";
            case Qt::Key_BracketLeft: return "ö";
            case Qt::Key_Equal: return "ß";
        }
    } else {
        switch (key) {
            case Qt::Key_Semicolon: return "Ü";
            case Qt::Key_Apostrophe: return "Ä";
            case Qt::Key_BracketLeft: return "Ö";
        }
    }

    // 不是重音键，返回空字符串让主函数处理
    return "";
}

// ========== 默认重音处理函数 ==========
QString IMEBypassLineEdit::handleDefaultAccent(int key, bool isShift, bool &waitingForAccent, QString &currentAccent)
{
    // 默认语言（英语、俄语等）不需要重音处理
    Q_UNUSED(waitingForAccent);
    Q_UNUSED(currentAccent);

    // 返回空字符串，让主函数处理常规字符
    return "";
}

InputLanguage IMEBypassLineEdit::language() const
{
    return m_language;
}

void IMEBypassLineEdit::setLanguage(InputLanguage lang)
{
    if (m_language != lang) {
        m_language = lang;
        // 重置重音状态
        resetAccentState();
        emit languageChanged(lang);
    }
}

void IMEBypassLineEdit::setLanguage(const QString &langName)
{
    InputLanguage lang = stringToLanguage(langName);
    if (lang != m_language) {
        m_language = lang;
        // 重置重音状态
        resetAccentState();
        emit languageChanged(lang);
    }
}

void IMEBypassLineEdit::resetAccentState()
{
    m_waitingForAccent = false;
    m_currentAccent.clear();
}

void IMEBypassLineEdit::convertToIMEBypass(QLineEdit *lineEdit, InputLanguage lang)
{
    if (!lineEdit) return;

    // Disable IME
    lineEdit->setAttribute(Qt::WA_InputMethodEnabled, false);
    lineEdit->setInputMethodHints(Qt::ImhNoAutoUppercase | Qt::ImhNoPredictiveText |
                                 Qt::ImhSensitiveData | Qt::ImhNoEditMenu);

    // Create a custom event filter
    class IMEEventFilter : public QObject {
    public:
        IMEEventFilter(InputLanguage lang, QObject *parent = nullptr)
            : QObject(parent), m_language(lang), m_waitingForAccent(false) {}

        bool eventFilter(QObject *obj, QEvent *event) override {
            if (event->type() == QEvent::KeyPress) {
                QKeyEvent *keyEvent = static_cast<QKeyEvent*>(event);

                // Don't process if Ctrl or Alt is pressed
                if (keyEvent->modifiers() & (Qt::ControlModifier | Qt::AltModifier)) {
                    return QObject::eventFilter(obj, event);
                }

                QString ch = IMEBypassLineEdit::keyCodeToString(
                    keyEvent->key(), m_language, keyEvent->modifiers() & Qt::ShiftModifier);

                if (!ch.isEmpty()) {
                    QLineEdit *le = qobject_cast<QLineEdit*>(obj);
                    if (le) {
                        if (ch == " ") {
                            le->insert(" ");
                        } else {
                            le->insert(ch);
                        }
                        return true;
                    }
                }
            }
            return QObject::eventFilter(obj, event);
        }

    private:
        InputLanguage m_language;
        bool m_waitingForAccent;
        QString m_currentAccent;
    };

    // Install the event filter
    lineEdit->installEventFilter(new IMEEventFilter(lang, lineEdit));
}

QString IMEBypassLineEdit::keyCodeToString(int keyCode, InputLanguage lang, bool shiftPressed)
{
    // Handle special keys first
    switch(keyCode) {
        case Qt::Key_Space: return " ";
        case Qt::Key_Backspace: return "";
        case Qt::Key_Delete: return "";
        case Qt::Key_Return:
        case Qt::Key_Enter: return "";
        case Qt::Key_Tab: return "\t";
        case Qt::Key_Escape: return "";
    }

    // Check if we have mapping for this language
    if (!s_lowerCaseMappings.contains(lang)) {
        lang = InputLanguage::English; // Fallback
    }

    // Get caps lock state
#ifdef Q_OS_WINDOWS
    bool capsLockOn = (GetKeyState(VK_CAPITAL) & 0x0001) != 0;
#else
    bool capsLockOn = false;
#endif

    bool isUpperCase = (shiftPressed && !capsLockOn) || (!shiftPressed && capsLockOn);

    // Check shift mappings first (special symbols with shift)
    if (shiftPressed && s_shiftMappings[lang].contains(keyCode)) {
        return s_shiftMappings[lang][keyCode];
    }

    // Check upper/lower case mappings
    if (isUpperCase && s_upperCaseMappings[lang].contains(keyCode)) {
        return s_upperCaseMappings[lang][keyCode];
    }

    if (s_lowerCaseMappings[lang].contains(keyCode)) {
        return s_lowerCaseMappings[lang][keyCode];
    }

    return "";
}

QStringList IMEBypassLineEdit::supportedLanguages()
{
    return {"English", "Russian", "French", "German", "Spanish", "Chinese", "Japanese", "Custom"};
}

QString IMEBypassLineEdit::languageToString(InputLanguage lang)
{
    switch(lang) {
        case InputLanguage::English: return "English";
        case InputLanguage::Russian: return "Russian";
        case InputLanguage::French: return "French";
        case InputLanguage::German: return "German";
        case InputLanguage::Spanish: return "Spanish";
        case InputLanguage::Chinese: return "Chinese";
        case InputLanguage::Japanese: return "Japanese";
        case InputLanguage::Custom: return "Custom";
        default: return "English";
    }
}

InputLanguage IMEBypassLineEdit::stringToLanguage(const QString &langStr)
{
    QString lower = langStr.toLower();
    if (lower == "english" || lower == "en") return InputLanguage::English;
    if (lower == "russian" || lower == "ru") return InputLanguage::Russian;
    if (lower == "french" || lower == "fr") return InputLanguage::French;
    if (lower == "german" || lower == "de") return InputLanguage::German;
    if (lower == "spanish" || lower == "es") return InputLanguage::Spanish;
    if (lower == "chinese" || lower == "zh") return InputLanguage::Chinese;
    if (lower == "japanese" || lower == "ja") return InputLanguage::Japanese;
    if (lower == "custom") return InputLanguage::Custom;
    return InputLanguage::English;
}

void IMEBypassLineEdit::keyPressEvent(QKeyEvent *event)
{
    int key = event->key();
    bool shift = event->modifiers() & Qt::ShiftModifier;

    qDebug() << "Key:" << key << "Shift:" << shift << "Text:" << event->text();

    // 法语模式下的特殊处理
    if (m_language == InputLanguage::French) {
        // 处理 [ 键和 Shift+[ ({)
        if (key == Qt::Key_BracketLeft || key == Qt::Key_BraceLeft) {
            event->accept();

            if (key == Qt::Key_BraceLeft) {  // Shift+[
                m_waitingForAccent = true;
                m_currentAccent = "¨";  // Trema
                qDebug() << "French: TREMA (¨) accent activated";
            } else {  // [
                m_waitingForAccent = true;
                m_currentAccent = "^";  // Circumflex
                qDebug() << "French: CIRCUMFLEX (^) accent activated";
            }
            return;
        }

        // 如果正在等待重音，处理字母
        if (m_waitingForAccent && key >= Qt::Key_A && key <= Qt::Key_Z) {
            event->accept();

            // 基础字母
            char letter = 'a' + (key - Qt::Key_A);
            if (shift) letter = toupper(letter);

            // 生成重音字符
            QString result;
            if (m_currentAccent == "^") {
                // 长音符
                switch (tolower(letter)) {
                    case 'a': result = (isupper(letter)) ? "Â" : "â"; break;
                    case 'e': result = (isupper(letter)) ? "Ê" : "ê"; break;
                    case 'i': result = (isupper(letter)) ? "Î" : "î"; break;
                    case 'o': result = (isupper(letter)) ? "Ô" : "ô"; break;
                    case 'u': result = (isupper(letter)) ? "Û" : "û"; break;
                    default: result = QChar(letter);
                }
            } else if (m_currentAccent == "¨") {
                // 分音符
                switch (tolower(letter)) {
                    case 'a': result = (isupper(letter)) ? "Ä" : "ä"; break;
                    case 'e': result = (isupper(letter)) ? "Ë" : "ë"; break;
                    case 'i': result = (isupper(letter)) ? "Ï" : "ï"; break;
                    case 'o': result = (isupper(letter)) ? "Ö" : "ö"; break;
                    case 'u': result = (isupper(letter)) ? "Ü" : "ü"; break;
                    default: result = QChar(letter);
                }
            }

            // 插入字符
            if (!result.isEmpty()) {
                insert(result);
                qDebug() << "Inserted:" << result;
            }

            // 重置状态
            m_waitingForAccent = false;
            m_currentAccent.clear();
            return;
        }

        // 直接映射的字符
        if (!shift) {
            switch (key) {
                case Qt::Key_2: insert("é"); return;
                case Qt::Key_7: insert("è"); return;
                case Qt::Key_0: insert("à"); return;
                case Qt::Key_9: insert("ç"); return;
            }
        }
    }

    // 默认处理
    QLineEdit::keyPressEvent(event);
}
