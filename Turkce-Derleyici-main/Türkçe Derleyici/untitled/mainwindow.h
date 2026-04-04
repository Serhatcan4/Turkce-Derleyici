#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QCompleter>
#include <QDockWidget>
#include <QFileSystemModel>
#include <QFrame>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QPaintEvent>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QStringList>
#include <QSyntaxHighlighter>
#include <QTabWidget>
#include <QTextBlock>
#include <QTextEdit>
#include <QToolBar>
#include <QTreeView>
#include <QVector>
#include <QAction>
#include <QMenu>
#include <QTimer>
#include <QPoint>
#include <QRect>
#include <QWheelEvent>
#include <QTextCharFormat>
#include <QTextDocument>
#include <QSize>
#include <QFont>
#include <QWidget>

#include <string>

// Forward Declaration
class CodeEditor;

// --- TR++ Söz Dizimi Aydınlatıcı ---
class TRHighlighter : public QSyntaxHighlighter {
  Q_OBJECT
public:
  explicit TRHighlighter(QTextDocument *parent = nullptr);

protected:
  void highlightBlock(const QString &text) override;

private:
  struct HighlightingRule {
    QRegularExpression pattern;
    QTextCharFormat format;
  };
  QVector<HighlightingRule> highlightingRules;
  QTextCharFormat multiLineCommentFormat;
};

// --- Satır Numarası Alanı ---
class LineNumberArea : public QWidget {
public:
  explicit LineNumberArea(CodeEditor *editor);
  QSize sizeHint() const override;

protected:
  void paintEvent(QPaintEvent *event) override;

private:
  CodeEditor *codeEditor;
};

// --- Kod Editörü ---
class CodeEditor : public QPlainTextEdit {
  Q_OBJECT
public:
  explicit CodeEditor(QWidget *parent = nullptr);
  void lineNumberAreaPaintEvent(QPaintEvent *event);
  int lineNumberAreaWidth();
  void setCompleter(QCompleter *completer);
  QCompleter *completer() const;
  void highlightCurrentLine();

protected:
  void resizeEvent(QResizeEvent *event) override;
  void keyPressEvent(QKeyEvent *e) override;
  void wheelEvent(QWheelEvent *event) override;

private slots:
  void updateLineNumberAreaWidth(int newBlockCount);
  void updateLineNumberArea(const QRect &rect, int dy);
  void insertCompletion(const QString &completion);
  void highlightCurrentLineInternal();

private:
  QWidget *lineNumberArea;
  QCompleter *c = nullptr;
  QString textUnderCursor() const;
  void handleAutoClose(QKeyEvent *e);
  void matchBraces();
};

// --- Ana Pencere ---
class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  explicit MainWindow(QWidget *parent = nullptr);
  ~MainWindow();

private slots:
  // Dosya İşlemleri
  void newFile();
  void openFile();
  void saveFile();
  void exportToPdf();
  void deleteFile();

  // Derleme ve Çalıştırma
  void runCode();
  void compileOnly(); // Sadece derleme için
  void stopProcess();
  void readProcessOutput();
  void parseErrorAndHighlight(QString errorOutput, int headerLineCount);

  // Görünüm ve Düzen
  void setDarkMode();
  void undoAction();
  void redoAction();
  void clearTerminal();
  void updateStatusBar();
  void onCustomContextMenu(const QPoint &point);
  void sendToProcess();             // Konsol girişini sürece gönder
  void openRecentFile();            // Menüden son dosyayı aç
  void insertSnippet(QString type); // Belirli bir taslağı ekle
  void updateRecentFileActions();   // Menüdeki listeyi tazele
  void updateRecentFileActions(QString fileName); // Listeye yeni dosya ekle
  void goToLine();                                // Belirli bir satıra zıpla
  void replaceWord();      // Arama panelinden kelime değiştirme
  void replaceAll();       // Tümünü değiştirma
  void toggleFullScreen(); // F11 Tam Ekran
  void autoSave();         // Periyodik kayıt
  void updateWindowTitle(); // Pencere başlığını güncelle

  // Yardım
  void showHelp();
  void showAbout();

protected:
  bool eventFilter(QObject *obj, QEvent *event) override;

private:
  // UI Bileşenleri
  CodeEditor *editor;
  QPlainTextEdit *miniMap;
  QTextEdit *output;        // Çıktı sekmesi
  QTextEdit *errorOutput;   // Hatalar sekmesi
  QLineEdit *terminalInput; // Konsol girişi
  QProcess *compileProcess; // Asenkron derleme süreci
  QProcess *activeProcess;  // Çalışan program süreci
  QTreeView *fileExplorer;
  QFileSystemModel *fileModel;
  QToolBar *mainToolBar;
  QCompleter *completer;
  QLabel *statusLabel;
  QDockWidget *terminalDock;
  QFrame *activityBar;
  QFrame *searchPanel;
  QLineEdit *searchEdit;
  QFrame *rightHelperPanel;
  QListWidget *commandListWidget;
  QLineEdit *docSearchEdit;
  QLabel *statusLed;
  QLabel *statusText;
  QLineEdit *replaceEdit; // Değiştirme kutusu
  QPushButton *btnReplace;
  QPushButton *btnReplaceAll;
  QPushButton *btnNext;
  QPushButton *btnPrev;

  QTimer *autoSaveTimer;         // Otomatik kayıt zamanlayıcısı
  QMenu *recentFilesMenu;        // Son açılanlar menüsü
  QAction *recentFileActions[5]; // Son açılanlar listesi (5 adet)
  bool isFullScreen = false;     // Tam ekran durumu
  QString currentFile;           // Mevcut dosya yolu

  // Yardımcı Fonksiyonlar (Mantıksal Kontroller)
  bool yasakliKelimeKontrol(const std::string &satir);
  bool noktalivirgulGerekli(const std::string &satir);
  void setupMenus();
  void setupToolbar();
};

#endif // MAINWINDOW_H