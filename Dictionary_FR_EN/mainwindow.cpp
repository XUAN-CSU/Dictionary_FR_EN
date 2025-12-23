#include "mainwindow.h"
#include "imebypass.h"

#include <QShowEvent>
#include <QRegularExpression>
#include <QEvent>
#include <QKeyEvent>
#include <QNetworkRequest>
#include <QCheckBox>
#include <QMediaPlayer>
#include <QAudioOutput>
#include <QDir>
#include <QProgressBar>
#include <QApplication>
#include <QClipboard>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QListWidgetItem>
#include <QTextStream>
#include <QUrl>
#include <QProcess>
#include <QHBoxLayout>
#include <QPushButton>
#include <QMediaPlayer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , historyFile("french_word_history.txt")
    , isConverting(false)
    , networkManager(new QNetworkAccessManager())
    , ttsNetworkManager(new QNetworkAccessManager())
{
    setupUI();

    connect(networkManager, &QNetworkAccessManager::finished, this, &MainWindow::onNetworkReply);
    connect(ttsNetworkManager, &QNetworkAccessManager::finished, this, &MainWindow::onTtsReply);

    // Setup media player for audio playback
    mediaPlayer = new QMediaPlayer();

    // Qt 6 style (try this first)
    #if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    audioOutput = new QAudioOutput(this);
    mediaPlayer->setAudioOutput(audioOutput);
    audioOutput->setVolume(0.7);
    #else
    // Qt 5 style
    mediaPlayer->setVolume(70);
    #endif

    // Connect signals
    #if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    connect(mediaPlayer, &QMediaPlayer::mediaStatusChanged, this, &MainWindow::onMediaStatusChanged);
    connect(mediaPlayer, &QMediaPlayer::errorOccurred, this, &MainWindow::onPlayerError);
    #else
    connect(mediaPlayer, QOverload<QMediaPlayer::Error>::of(&QMediaPlayer::error), this, &MainWindow::onPlayerError);
    connect(mediaPlayer, &QMediaPlayer::stateChanged, this, &MainWindow::onMediaStateChanged);
    #endif

    // Create word_audio directory if it doesn't exist
    QDir audioDir("word_audio");
    if (!audioDir.exists()) {
        audioDir.mkpath(".");
    }

    loadHistory();
}

MainWindow::~MainWindow()
{
    // Clean up
    #if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    delete audioOutput;
    #endif
}

void MainWindow::setupUI()
{
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    setWindowTitle("French-English Dictionary (frenchdictionary.com)");
    setMinimumSize(900, 600);

    mainSplitter = new QSplitter(Qt::Horizontal, centralWidget);

    // Left panel - Lookup
    QWidget *leftPanel = new QWidget(mainSplitter);
    QVBoxLayout *leftLayout = new QVBoxLayout(leftPanel);

    wordInput = new IMEBypassLineEdit(InputLanguage::French, leftPanel);
    wordInput->setPlaceholderText("just type, automatically transfer");
    wordInput->setStyleSheet("QLineEdit { padding: 8px; font-size: 14px; }");

    // Audio playback checkbox
    autoPlayCheckbox = new QCheckBox("Auto-play pronunciation after lookup", leftPanel);

    // Progress bars
    lookupProgressBar = new QProgressBar(leftPanel);
    lookupProgressBar->setVisible(false);
    lookupProgressBar->setRange(0, 0);

    audioProgressBar = new QProgressBar(leftPanel);
    audioProgressBar->setVisible(false);
    audioProgressBar->setRange(0, 0);

    QLabel *lookupLabel = new QLabel("Lookup Result - French to English", leftPanel);
    lookupLabel->setStyleSheet("QLabel { font-weight: bold; font-size: 12px; padding: 5px; background-color: #e0e0e0; }");

    resultDisplay = new QTextEdit(leftPanel);
    resultDisplay->setReadOnly(true);
    resultDisplay->setStyleSheet("QTextEdit { background-color: #f5f5f5; padding: 10px; font-size: 12px; }");

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    lookupButton = new QPushButton("Lookup", leftPanel);
    copyButton = new QPushButton("Copy as Markdown", leftPanel);

    buttonLayout->addWidget(lookupButton);
    buttonLayout->addWidget(copyButton);
    buttonLayout->addStretch();

    leftLayout->addWidget(wordInput);
    leftLayout->addWidget(autoPlayCheckbox);
    leftLayout->addWidget(lookupProgressBar);
    leftLayout->addWidget(audioProgressBar);
    leftLayout->addWidget(lookupLabel);
    leftLayout->addWidget(resultDisplay);
    leftLayout->addLayout(buttonLayout);

    // Right panel - History
    QWidget *rightPanel = new QWidget(mainSplitter);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPanel);

    QLabel *historyLabel = new QLabel("Search History", rightPanel);
    historyLabel->setStyleSheet("QLabel { font-weight: bold; font-size: 14px; padding: 5px; background-color: #e0e0e0; }");

    historyList = new QListWidget(rightPanel);
    historyList->setStyleSheet("QListWidget { font-size: 11px; }");

    QLabel *historyDetailLabel = new QLabel("History Detail", rightPanel);
    historyDetailLabel->setStyleSheet("QLabel { font-weight: bold; font-size: 12px; padding: 5px; background-color: #e0e0e0; }");

    historyDetailDisplay = new QTextEdit(rightPanel);
    historyDetailDisplay->setReadOnly(true);
    historyDetailDisplay->setStyleSheet("QTextEdit { background-color: #f8f8f8; padding: 10px; font-size: 11px; border: 1px solid #ccc; }");

    copyHistoryButton = new QPushButton("Copy as Markdown", rightPanel);

    rightLayout->addWidget(historyLabel);
    rightLayout->addWidget(historyList);
    rightLayout->addWidget(historyDetailLabel);
    rightLayout->addWidget(historyDetailDisplay);
    rightLayout->addWidget(copyHistoryButton);

    mainSplitter->addWidget(leftPanel);
    mainSplitter->addWidget(rightPanel);
    mainSplitter->setSizes({600, 300});

    QVBoxLayout *mainLayout = new QVBoxLayout(centralWidget);
    mainLayout->addWidget(mainSplitter);

    statusLabel = new QLabel("Ready - Type using English keyboard, characters convert to French automatically", centralWidget);
    statusLabel->setStyleSheet("QLabel { color: #666; font-size: 10px; padding: 5px; background-color: #f0f0f0; }");
    mainLayout->addWidget(statusLabel);

    // Connect signals and slots
    connect(wordInput, &QLineEdit::returnPressed, this, &MainWindow::onLookupWord);
    connect(wordInput, &QLineEdit::textChanged, this, &MainWindow::onTextChanged);
    connect(lookupButton, &QPushButton::clicked, this, &MainWindow::onLookupWord);
    connect(copyButton, &QPushButton::clicked, this, &MainWindow::copyToClipboard);
    connect(copyHistoryButton, &QPushButton::clicked, this, &MainWindow::copyHistoryToClipboard);
    connect(historyList, &QListWidget::itemClicked, this, &MainWindow::onHistoryItemClicked);

    wordInput->setFocus();
}
void MainWindow::onLookupWord()
{
    QString frenchWord = wordInput->text().trimmed();
    if (frenchWord.isEmpty()) {
        resultDisplay->setText("Please enter a French word to lookup.");
        return;
    }

    currentWord = frenchWord;

    // Show lookup progress
    lookupProgressBar->setVisible(true);
    statusLabel->setText("Looking up French word: " + frenchWord);
    resultDisplay->setText("Searching frenchdictionary.com...");

    QString url = QString("https://www.frenchdictionary.com/translate/%1").arg(frenchWord);

    networkManager->get(QNetworkRequest(QUrl(url)));
}

void MainWindow::onNetworkReply(QNetworkReply *reply)
{
    lookupProgressBar->setVisible(false);

    if (reply->error() == QNetworkReply::NoError) {
        QByteArray data = reply->readAll();
        parseFrenchDictionaryResponse(data, currentWord);

        // Auto-play audio if checkbox is checked
        if (autoPlayCheckbox->isChecked() && !currentWord.isEmpty()) {
            downloadAndPlayAudio(currentWord, "ru");
        }
    } else {
        resultDisplay->setText("Word not found or network error: " + reply->errorString());
        statusLabel->setText("Error");
    }
    reply->deleteLater();
}

void MainWindow::downloadAndPlayAudio(const QString &text, const QString &language)
{
    if (text.isEmpty()) return;

    // Check if audio file already exists locally
    QString safeWord = text;
    safeWord.replace(QRegularExpression("[^a-zA-Z0-9а-яА-ЯёЁ]"), "_");
    QString localAudioFile = QString("word_audio/%1_%2.mp3").arg(safeWord).arg(language);
    QFile file(localAudioFile);
    if (file.exists()) {
        // Play local audio file using Qt Multimedia
        playAudioFile(localAudioFile);
        return;
    }

    statusLabel->setText("Downloading audio pronunciation...");
    audioProgressBar->setVisible(true);

    // Encode text for URL
    QString encodedText = QUrl::toPercentEncoding(text);

    // Construct Google TTS URL
    QString url;
    if (language == "ru") {
        url = QString("https://translate.google.com/translate_tts?ie=UTF-8&tl=fr&client=tw-ob&q=%1").arg(encodedText);
    } else {
        url = QString("https://translate.google.com/translate_tts?ie=UTF-8&tl=en&client=tw-ob&q=%1").arg(encodedText);
    }

    // Set headers to mimic a real browser
    QNetworkRequest request(url);
    request.setRawHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/91.0.4472.124 Safari/537.36");
    request.setRawHeader("Referer", "https://translate.google.com/");

    // Download the audio
    ttsNetworkManager->get(request);
}

void MainWindow::onTtsReply(QNetworkReply *reply)
{
    audioProgressBar->setVisible(false);

    if (reply->error() == QNetworkReply::NoError) {
        QByteArray audioData = reply->readAll();

        // Check if audio data is valid (not empty and looks like audio)
        if (audioData.isEmpty()) {
            statusLabel->setText("Audio data is empty");
            reply->deleteLater();
            return;
        }

        // Ensure the word_audio directory exists
        QDir audioDir("word_audio");
        if (!audioDir.exists()) {
            if (!audioDir.mkpath(".")) {
                statusLabel->setText("Cannot create audio directory");
                reply->deleteLater();
                return;
            }
        }

        // Create safe filename based on the word
        QString safeWord = currentWord;

        // Remove any URL-encoded characters
        safeWord = QUrl::fromPercentEncoding(safeWord.toUtf8());

        // Replace non-alphanumeric characters (including French characters)
        // Keep French accents and spaces
        safeWord = safeWord.normalized(QString::NormalizationForm_KD);
        safeWord.remove(QRegularExpression("[^\\p{L}\\p{M}\\p{N}\\s-]")); // Keep letters, marks, numbers, spaces, hyphens

        // Replace spaces with underscores
        safeWord = safeWord.simplified();
        safeWord.replace(' ', '_');

        // If safeWord is empty after cleaning, use a default
        if (safeWord.isEmpty()) {
            safeWord = "word";
        }

        // Add timestamp to avoid collisions
        QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss");
        QString localAudioFile = QString("word_audio/%1_%2_fr.mp3").arg(safeWord, timestamp);

        // Check if file already exists
        int counter = 1;
        while (QFile::exists(localAudioFile)) {
            localAudioFile = QString("word_audio/%1_%2_%3_fr.mp3").arg(safeWord, timestamp, QString::number(counter));
            counter++;
        }

        // Save the audio file
        QFile file(localAudioFile);
        if (file.open(QIODevice::WriteOnly)) {
            qint64 bytesWritten = file.write(audioData);
            file.close();

            if (bytesWritten == audioData.size()) {
                // Play the audio using Qt Multimedia
                playAudioFile(localAudioFile);
                statusLabel->setText(QString("Audio saved: %1").arg(safeWord));
            } else {
                statusLabel->setText(QString("Audio save incomplete: %1/%2 bytes")
                                     .arg(bytesWritten).arg(audioData.size()));
            }
        } else {
            QString errorMsg = file.errorString();
            statusLabel->setText("Error saving audio: " + errorMsg);
        }
    } else {
        QString errorString = reply->errorString();
        statusLabel->setText("Audio download failed: " + errorString);

        // Log detailed error information
        qDebug() << "TTS request failed:";
        qDebug() << "  URL:" << reply->url().toString();
        qDebug() << "  Error:" << errorString;
        qDebug() << "  Error code:" << reply->error();
    }

    reply->deleteLater();
}

void MainWindow::playAudioFile(const QString &filePath)
{
    statusLabel->setText("Playing pronunciation...");

    #if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
    // Qt 6
    mediaPlayer->setSource(QUrl::fromLocalFile(filePath));
    #else
    // Qt 5
    mediaPlayer->setMedia(QUrl::fromLocalFile(filePath));
    #endif

    mediaPlayer->play();
}

// Qt 5 signal handlers
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
void MainWindow::onMediaStateChanged(QMediaPlayer::State state)
{
    switch (state) {
    case QMediaPlayer::PlayingState:
        statusLabel->setText("Playing pronunciation...");
        break;
    case QMediaPlayer::StoppedState:
        statusLabel->setText("Audio finished playing");
        break;
    case QMediaPlayer::PausedState:
        statusLabel->setText("Audio paused");
        break;
    }
}

void MainWindow::onPlayerError(QMediaPlayer::Error error)
{
    statusLabel->setText("Audio playback error: " + mediaPlayer->errorString());

    // Fallback to system playback if Qt Multimedia fails
    QString filePath = mediaPlayer->currentMedia().canonicalUrl().toLocalFile();
    if (!filePath.isEmpty()) {
        #ifdef Q_OS_WIN
        QString nativePath = QDir::toNativeSeparators(filePath);
        QString command = QString("cmd /c start \"\" \"%1\"").arg(nativePath);
        QProcess::startDetached(command);
        statusLabel->setText("Using system player as fallback...");
        #endif
    }
}
#endif

// Qt 6 signal handlers
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
void MainWindow::onMediaStatusChanged(QMediaPlayer::MediaStatus status)
{
    switch (status) {
    case QMediaPlayer::LoadedMedia:
        statusLabel->setText("Audio loaded, playing...");
        break;
    case QMediaPlayer::EndOfMedia:
        statusLabel->setText("Audio finished playing");
        break;
    case QMediaPlayer::InvalidMedia:
        statusLabel->setText("Invalid audio file");
        break;
    default:
        break;
    }
}

void MainWindow::onPlayerError(QMediaPlayer::Error error, const QString &errorString)
{
    statusLabel->setText("Audio playback error: " + errorString);

    // Fallback to system playback if Qt Multimedia fails
    QString filePath = mediaPlayer->source().toLocalFile();
    if (!filePath.isEmpty()) {
        #ifdef Q_OS_WIN
        QString nativePath = QDir::toNativeSeparators(filePath);
        QString command = QString("cmd /c start \"\" \"%1\"").arg(nativePath);
        QProcess::startDetached(command);
        statusLabel->setText("Using system player as fallback...");
        #endif
    }
}
#endif

bool MainWindow::event(QEvent *event)
{
    if (event->type() == QEvent::WindowActivate) {
        wordInput->setFocus();
        wordInput->selectAll();
        return true;
    }
    else if (event->type() == QEvent::WindowDeactivate) {
        wordInput->clear();
        return true;
    }

    return QMainWindow::event(event);
}

void MainWindow::showEvent(QShowEvent *event)
{
    QMainWindow::showEvent(event);
    wordInput->setFocus();
    wordInput->selectAll();
}

QString MainWindow::convertToRussian(const QString &input)
{
    // English keyboard to Russian Cyrillic mapping
    QHash<QString, QString> keyboardMap = {
        // First row - lowercase
        {"q", "й"}, {"w", "ц"}, {"e", "у"}, {"r", "к"}, {"t", "е"},
        {"y", "н"}, {"u", "г"}, {"i", "ш"}, {"o", "щ"}, {"p", "з"},
        {"[", "х"}, {"]", "ъ"},

        // Second row - lowercase
        {"a", "ф"}, {"s", "ы"}, {"d", "в"}, {"f", "а"}, {"g", "п"},
        {"h", "р"}, {"j", "о"}, {"k", "л"}, {"l", "д"}, {";", "ж"},
        {"'", "э"},

        // Third row - lowercase
        {"z", "я"}, {"x", "ч"}, {"c", "с"}, {"v", "м"}, {"b", "и"},
        {"n", "т"}, {"m", "ь"}, {",", "б"}, {".", "ю"}, {"/", "."},

        // First row - uppercase
        {"Q", "Й"}, {"W", "Ц"}, {"E", "У"}, {"R", "К"}, {"T", "Е"},
        {"Y", "Н"}, {"U", "Г"}, {"I", "Ш"}, {"O", "Щ"}, {"P", "З"},
        {"{", "Х"}, {"}", "Ъ"},

        // Second row - uppercase
        {"A", "Ф"}, {"S", "Ы"}, {"D", "В"}, {"F", "А"}, {"G", "П"},
        {"H", "Р"}, {"J", "О"}, {"K", "Л"}, {"L", "Д"}, {":", "Ж"},
        {"\"", "Э"},

        // Third row - uppercase
        {"Z", "Я"}, {"X", "Ч"}, {"C", "С"}, {"V", "М"}, {"B", "И"},
        {"N", "Т"}, {"M", "Ь"}, {"<", "Б"}, {">", "Ю"}, {"?", ","},

        // Special characters
        {"`", "ё"}, {"~", "Ё"}, {"@", "\""}, {"#", "№"}, {"$", ";"},
        {"^", ":"}, {"&", "?"}
    };

    QString result;

    for (int i = 0; i < input.length(); i++) {
        QChar ch = input[i];
        QString charStr = QString(ch);

        if (keyboardMap.contains(charStr)) {
            result += keyboardMap[charStr];
        } else {
            result += ch; // Keep original character if no mapping
        }
    }

    return result;
}

void MainWindow::onTextChanged(const QString &text)
{
    if (isConverting) return;

    isConverting = true;

    // Get current cursor position
    int cursorPos = wordInput->cursorPosition();

    // Convert the text to Russian
    // QString russianText = convertToRussian(text);
    QString frenchText = text;

    // If conversion happened, update the text
    if (frenchText != text) {
        wordInput->setText(frenchText);

        // Try to maintain cursor position
        int newCursorPos = cursorPos;
        if (frenchText.length() != text.length()) {
            // If length changed, adjust cursor position
            newCursorPos = qMax(0, qMin(frenchText.length(), cursorPos));
        }
        wordInput->setCursorPosition(newCursorPos);
    }

    isConverting = false;
}

void MainWindow::parseFrenchDictionaryResponse(const QByteArray &data, const QString &word)
{
    QString html = QString::fromUtf8(data);

    // 查找JSON数据
    QString jsonData;
    QRegularExpression jsonRegex("window\\.SD_COMPONENT_DATA = (\\{.*?\\});");
    QRegularExpressionMatch jsonMatch = jsonRegex.match(html);

    if (!jsonMatch.hasMatch()) {
        // 如果没有找到，尝试查找字典结果部分
        resultDisplay->setText("Could not extract dictionary data from FrenchDictionary.com");
        statusLabel->setText("Parse error");
        return;
    }

    jsonData = jsonMatch.captured(1);
    QJsonDocument doc = QJsonDocument::fromJson(jsonData.toUtf8());

    if (doc.isNull()) {
        resultDisplay->setText("Invalid JSON format in FrenchDictionary.com response");
        statusLabel->setText("Parse error");
        return;
    }

    QJsonObject root = doc.object();

    // 提取基本信息
    QString queryText = root["queryText"].toString();
    QString langFrom = root["langFrom"].toString();
    QString langTo = root["langTo"].toString();

    // 提取字典结果
    QJsonObject dictResult = root["dictionaryResult"].toObject();

    // 构建结果显示
    QString result;
    result += QString("<h2 style='color: red;'>%1</h2>").arg(word);

    // 添加快速定义
    result += "<h3 style='color: #2E86AB; background-color: #f0f0f0; padding: 5px;'>Quick Definitions</h3>";

    // 第一个快速定义
    if (dictResult.contains("cmAuthoredQuickdef1")) {
        QJsonObject quickdef1 = dictResult["cmAuthoredQuickdef1"].toObject();
        QString display1 = quickdef1["display"].toString();
        result += QString("<p><b>1.</b> %1</p>").arg(display1);
    }

    // 第二个快速定义
    if (dictResult.contains("cmAuthoredQuickdef2")) {
        QJsonObject quickdef2 = dictResult["cmAuthoredQuickdef2"].toObject();
        QString display2 = quickdef2["display"].toString();
        result += QString("<p><b>2.</b> %1</p>").arg(display2);
    }

    // 详细翻译
    if (dictResult.contains("formattedCmAuthored")) {
        QJsonArray formattedCmAuthored = dictResult["formattedCmAuthored"].toArray();

        if (!formattedCmAuthored.isEmpty()) {
            QJsonObject firstEntry = formattedCmAuthored[0].toObject();
            QJsonArray partOfSpeeches = firstEntry["partOfSpeeches"].toArray();

            result += "<h3 style='color: #2E86AB; background-color: #f0f0f0; padding: 5px;'>Detailed Translations</h3>";

            for (const QJsonValue &posValue : partOfSpeeches) {
                QJsonObject posObj = posValue.toObject();
                QString posName = posObj["nameEn"].toString();

                result += QString("<h4 style='color: #A23B72;'>%1</h4>").arg(posName);

                QJsonArray senses = posObj["senses"].toArray();

                if (!senses.isEmpty()) {
                    QJsonObject firstSense = senses[0].toObject();
                    QJsonArray translations = firstSense["translations"].toArray();

                    result += "<ul>";

                    int translationIndex = 1;
                    for (const QJsonValue &transValue : translations) {
                        QJsonObject translation = transValue.toObject();
                        QJsonArray translationForms = translation["translationForms"].toArray();

                        if (!translationForms.isEmpty()) {
                            QJsonObject form = translationForms[0].toObject();
                            QString translationText = form["translation"].toString();

                            result += QString("<li><b>%1.</b> %2").arg(translationIndex).arg(translationText);

                            // 添加例句
                            QJsonArray examples = translation["examples"].toArray();
                            if (!examples.isEmpty()) {
                                QJsonObject example = examples[0].toObject();
                                QString textFr = example["textFr"].toString();
                                QString textEn = example["textEn"].toString();

                                result += QString("<br><i>Example: %1 → %2</i>").arg(textFr, textEn);
                            }

                            result += "</li>";
                            translationIndex++;
                        }
                    }

                    result += "</ul>";
                }
            }
        }
    }

    // 更新显示
    currentDefinition = result;
    resultDisplay->setHtml(result);
    statusLabel->setText(QString("Found French - %1").arg(QDateTime::currentDateTime().toString("hh:mm:ss")));

    // 保存到历史记录
    saveWordToHistory(word, result);
    refreshHistoryList();

    // 自动复制到剪贴板
    copyToClipboard();
}

QString MainWindow::formatMarkdownFromFrenchDictionary(const QString &word, const QJsonObject &dictResult)
{
    QString markdown;
    markdown += QString("# <font color='red'>%1</font>\n\n").arg(word);

    // Quick Definitions section
    markdown += "## Quick Definitions\n\n";

    // First quick definition
    if (dictResult.contains("cmAuthoredQuickdef1")) {
        QJsonObject quickdef1 = dictResult["cmAuthoredQuickdef1"].toObject();
        QString display1 = quickdef1["display"].toString();
        markdown += QString("**1. %1**\n\n").arg(display1);
    }

    // Second quick definition
    if (dictResult.contains("cmAuthoredQuickdef2")) {
        QJsonObject quickdef2 = dictResult["cmAuthoredQuickdef2"].toObject();
        QString display2 = quickdef2["display"].toString();
        markdown += QString("**2. %1**\n\n").arg(display2);
    }

    // Detailed Translations section
    if (dictResult.contains("formattedCmAuthored")) {
        QJsonArray formattedCmAuthored = dictResult["formattedCmAuthored"].toArray();

        if (!formattedCmAuthored.isEmpty()) {
            markdown += "## Detailed Translations\n\n";

            QJsonObject firstEntry = formattedCmAuthored[0].toObject();
            QJsonArray partOfSpeeches = firstEntry["partOfSpeeches"].toArray();

            for (const QJsonValue &posValue : partOfSpeeches) {
                QJsonObject posObj = posValue.toObject();
                QString posName = posObj["nameEn"].toString();

                markdown += QString("### %1\n\n").arg(posName);

                QJsonArray senses = posObj["senses"].toArray();

                if (!senses.isEmpty()) {
                    QJsonObject firstSense = senses[0].toObject();
                    QJsonArray translations = firstSense["translations"].toArray();

                    int translationIndex = 1;
                    for (const QJsonValue &transValue : translations) {
                        QJsonObject translation = transValue.toObject();
                        QJsonArray translationForms = translation["translationForms"].toArray();

                        if (!translationForms.isEmpty()) {
                            QJsonObject form = translationForms[0].toObject();
                            QString translationText = form["translation"].toString();

                            markdown += QString("**%1. %2**").arg(translationIndex).arg(translationText);

                            // Add examples if available
                            QJsonArray examples = translation["examples"].toArray();
                            if (!examples.isEmpty()) {
                                for (const QJsonValue &exampleValue : examples) {
                                    QJsonObject example = exampleValue.toObject();
                                    QString textFr = example["textFr"].toString();
                                    QString textEn = example["textEn"].toString();

                                    // Clean up text if needed
                                    textFr.remove(QRegularExpression("<[^>]*>"));
                                    textEn.remove(QRegularExpression("<[^>]*>"));

                                    markdown += QString("\n   *Example: %1 → %2*").arg(textFr, textEn);
                                }
                            }

                            markdown += "\n\n";
                            translationIndex++;
                        }
                    }
                }
            }
        }
    }

    return markdown;
}

void MainWindow::copyToClipboard()
{
    if (!currentMarkdown.isEmpty()) {
        QApplication::clipboard()->setText(currentMarkdown);
        statusLabel->setText("Markdown copied to clipboard - " + QDateTime::currentDateTime().toString("hh:mm:ss"));
    }
}

void MainWindow::copyHistoryToClipboard()
{
    QString historyText = historyDetailDisplay->toPlainText();
    if (!historyText.isEmpty()) {
        QString markdown = "# History Lookup\n\n";

        QListWidgetItem *currentItem = historyList->currentItem();
        if (currentItem) {
            QString itemText = currentItem->text();
            QStringList parts = itemText.split(" - ");
            if (parts.size() >= 2) {
                QString wordPart = parts[1];
                QString word = wordPart.split(":")[0].trimmed();
                markdown += QString("## <font color='red'>%1</font>\n\n").arg(word);
            }
        }

        QString plainText = historyText;
        plainText.replace(QRegularExpression("Translations"), "**Translations**");
        plainText.replace(QRegularExpression("Examples"), "**Examples**");
        markdown += plainText;

        QApplication::clipboard()->setText(markdown);
        statusLabel->setText("History markdown copied to clipboard - " + QDateTime::currentDateTime().toString("hh:mm:ss"));
    }
}

void MainWindow::saveWordToHistory(const QString &frenchWord, const QString &definition)
{
    QFile file(historyFile);
    if (file.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream stream(&file);
        QString timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");

        QString shortDefinition = definition;
        shortDefinition.remove(QRegularExpression("<[^>]*>"));
        shortDefinition.replace("&nbsp;", " ");
        shortDefinition = shortDefinition.left(100);

        stream << timestamp << "|" << frenchWord << "|" << definition << "|" << shortDefinition << "\n";
        file.close();
    }
}

void MainWindow::loadHistory()
{
    refreshHistoryList();
}

void MainWindow::refreshHistoryList()
{
    historyList->clear();
    historyDetailDisplay->clear();

    QFile file(historyFile);
    if (file.exists() && file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream stream(&file);
        QStringList lines;

        while (!stream.atEnd()) {
            lines.prepend(stream.readLine());
        }

        for (const QString &line : lines) {
            QStringList parts = line.split("|");
            if (parts.size() >= 4) {
                QString timestamp = parts[0];
                QString word = parts[1];
                QString fullDefinition = parts[2];
                QString shortDefinition = parts[3];

                QString displayText = QString("%1 - %2: %3").arg(timestamp, word, shortDefinition);

                QListWidgetItem *item = new QListWidgetItem(displayText);
                item->setData(Qt::UserRole, word);
                item->setData(Qt::UserRole + 1, fullDefinition);
                historyList->addItem(item);
            }
        }
        file.close();
    }
}

void MainWindow::onHistoryItemClicked(QListWidgetItem *item)
{
    if (!item) return;

    QString word = item->data(Qt::UserRole).toString();
    QString fullDefinition = item->data(Qt::UserRole + 1).toString();

    historyDetailDisplay->setHtml(fullDefinition);
    statusLabel->setText("History displayed - " + word);

    // Play audio if checkbox is checked
    if (autoPlayCheckbox->isChecked() && !word.isEmpty()) {
        playAudioForWord(word);
    }
}

void MainWindow::playAudioForWord(const QString &word)
{
    // Check if audio file exists locally in word_audio folder
    QString safeWord = word;
    safeWord.replace(QRegularExpression("[^a-zA-Z0-9а-яА-ЯёЁ]"), "_");
    QString localAudioFile = QString("word_audio/%1_ru.mp3").arg(safeWord);

    QFile file(localAudioFile);
    if (file.exists()) {
        // Play local audio file
        playAudioFile(localAudioFile);
        statusLabel->setText("Playing pronunciation for: " + word);
    } else {
        // Download and play audio
        currentWord = word; // Set current word for the download
        downloadAndPlayAudio(word, "ru");
    }
}
