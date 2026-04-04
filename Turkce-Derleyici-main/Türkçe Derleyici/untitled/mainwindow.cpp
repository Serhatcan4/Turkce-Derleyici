#include "mainwindow.h"
#include <QAbstractItemView>
#include <QApplication>
#include <QColor>
#include <QDockWidget>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFont>
#include <QFontComboBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPageSize>
#include <QPainter>
#include <QPdfWriter>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSettings>
#include <QSpinBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QStatusBar>
#include <QString>
#include <QStringList>
#include <QStringListModel>
#include <QSyntaxHighlighter>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextFormat>
#include <QTextStream>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <sstream>
#include <string>


using namespace std;

// --- TRHighlighter ---
TRHighlighter::TRHighlighter(QTextDocument *parent)
    : QSyntaxHighlighter(parent) {
  HighlightingRule rule;

  // Anahtar Kelimeler (Neon Pembe/Mor)
  QTextCharFormat keywordFormat;
  keywordFormat.setForeground(QColor("#c678dd"));
  keywordFormat.setFontWeight(QFont::Bold);
  QStringList keywordPatterns = {
      "\\bint\\b",  "\\bfloat\\b", "\\bstring\\b",  "\\bbool\\b",
      "\\beger\\b", "\\byoksa\\b", "\\bdevamEt\\b", "\\bdevamet\\b",
      "\\bher\\b",  "\\bgorev\\b", "\\bdon\\b",     "\\byazdir\\b",
      "\\bal\\b",   "\\bdogru\\b", "\\byanlis\\b"};
  for (const QString &pattern : keywordPatterns) {
    rule.pattern = QRegularExpression(pattern);
    rule.format = keywordFormat;
    highlightingRules.append(rule);
  }

  // Sayılar (Neon Turuncu)
  QTextCharFormat numberFormat;
  numberFormat.setForeground(QColor("#d19a66"));
  rule.pattern = QRegularExpression("\\b[0-9]+\\b");
  rule.format = numberFormat;
  highlightingRules.append(rule);

  // Metinler (Yeşil)
  QTextCharFormat stringFormat;
  stringFormat.setForeground(QColor("#98c379"));
  rule.pattern = QRegularExpression("\".*\"");
  rule.format = stringFormat;
  highlightingRules.append(rule);

  // Operatörler (Mavi)
  QTextCharFormat operatorFormat;
  operatorFormat.setForeground(QColor("#61afef"));
  rule.pattern = QRegularExpression("[\\+\\-\\*\\/\\=\\<\\>\\!]");
  rule.format = operatorFormat;
  highlightingRules.append(rule);

  // Yorumlar (Gri/İtalik)
  QTextCharFormat commentFormat;
  commentFormat.setForeground(QColor("#5c6370"));
  commentFormat.setFontItalic(true);
  rule.pattern = QRegularExpression("//[^\n]*");
  rule.format = commentFormat;
  highlightingRules.append(rule);
}

void TRHighlighter::highlightBlock(const QString &text) {
  for (const HighlightingRule &rule : highlightingRules) {
    QRegularExpressionMatchIterator it = rule.pattern.globalMatch(text);
    while (it.hasNext()) {
      QRegularExpressionMatch match = it.next();
      setFormat(match.capturedStart(), match.capturedLength(), rule.format);
    }
  }
}

// --- CodeEditor ---
CodeEditor::CodeEditor(QWidget *parent) : QPlainTextEdit(parent) {
  lineNumberArea = new LineNumberArea(this);
  c = nullptr;
  connect(this, &CodeEditor::blockCountChanged, this,
          &CodeEditor::updateLineNumberAreaWidth);
  connect(this, &CodeEditor::updateRequest, this,
          &CodeEditor::updateLineNumberArea);
  connect(this, &CodeEditor::cursorPositionChanged, this,
          &CodeEditor::highlightCurrentLine);

  updateLineNumberAreaWidth(0);
  highlightCurrentLine();
  new TRHighlighter(this->document());

  setPlaceholderText("--------------------------------------------------\n"
                     "    SERHAT COMPILER PRO - TR++ IDE v2.0\n"
                     "--------------------------------------------------\n\n"
                     "// Kodlarını noktalı virgül (;) ile bitir ...\n\n"
                     "int x = 5;\n"
                     "yazdir \"Deger: \" + x;\n\n"
                     "eger (x > 0) {\n"
                     "    yazdir \"Pozitif\";\n"
                     "}\n");
}

void CodeEditor::wheelEvent(QWheelEvent *event) {
  if (event->modifiers() & Qt::ControlModifier) {
    if (event->angleDelta().y() > 0)
      zoomIn(1);
    else
      zoomOut(1);
    event->accept();
  } else {
    QPlainTextEdit::wheelEvent(event);
  }
}

void CodeEditor::highlightCurrentLine() {
  highlightCurrentLineInternal();
  matchBraces();
}

void CodeEditor::matchBraces() {
  QList<QTextEdit::ExtraSelection> extraSelections = this->extraSelections();

  QTextBlock block = textCursor().block();
  QString text = block.text();
  int pos = textCursor().positionInBlock();

  auto addBraceHighlight = [&](int startPos, bool isCurrentBlock) {
    QTextEdit::ExtraSelection selection;
    QColor braceColor = QColor(Qt::cyan).lighter(150);
    selection.format.setBackground(braceColor);
    selection.format.setFontUnderline(true);

    QTextCursor c = textCursor();
    if (!isCurrentBlock) {
      // Farklı blok desteği için burası geliştirilebilir
    }
    c.setPosition(block.position() + startPos);
    c.movePosition(QTextCursor::NextCharacter, QTextCursor::KeepAnchor);
    selection.cursor = c;
    extraSelections.append(selection);
  };

  if (pos > 0 && pos <= text.length()) {
    char c = text.at(pos - 1).toLatin1();
    if (c == '{' || c == '}' || c == '(' || c == ')' || c == '[' || c == ']') {
      addBraceHighlight(pos - 1, true);
    }
  }
  setExtraSelections(extraSelections);
}

void CodeEditor::highlightCurrentLineInternal() {
  QList<QTextEdit::ExtraSelection> extraSelections;
  if (!isReadOnly()) {
    QTextEdit::ExtraSelection selection;
    QColor lineColor = QColor(Qt::gray).lighter(160);
    lineColor.setAlpha(20);
    selection.format.setBackground(lineColor);
    selection.format.setProperty(QTextFormat::FullWidthSelection, true);
    selection.cursor = textCursor();
    selection.cursor.clearSelection();
    extraSelections.append(selection);
  }
  setExtraSelections(extraSelections);
}

void CodeEditor::handleAutoClose(QKeyEvent *e) {
  QTextCursor cursor = textCursor();
  if (e->text() == "(")
    insertPlainText(")");
  else if (e->text() == "{")
    insertPlainText("}");
  else if (e->text() == "[")
    insertPlainText("]");
  else if (e->text() == "\"")
    insertPlainText("\"");
  else if (e->text() == "'")
    insertPlainText("'");
  else
    return;
  cursor.movePosition(QTextCursor::Left);
  setTextCursor(cursor);
}

void CodeEditor::setCompleter(QCompleter *completer) {
  if (c)
    c->disconnect(this);
  c = completer;
  if (!c)
    return;
  c->setWidget(this);
  c->setCompletionMode(QCompleter::PopupCompletion);
  connect(c, QOverload<const QString &>::of(&QCompleter::activated), this,
          &CodeEditor::insertCompletion);
}

QCompleter *CodeEditor::completer() const { return c; }

void CodeEditor::insertCompletion(const QString &completion) {
  if (c->widget() != this)
    return;
  QTextCursor tc = textCursor();
  int extra = completion.length() - c->completionPrefix().length();
  tc.movePosition(QTextCursor::Left);
  tc.movePosition(QTextCursor::EndOfWord);
  tc.insertText(completion.right(extra));
  setTextCursor(tc);
}

QString CodeEditor::textUnderCursor() const {
  QTextCursor tc = textCursor();
  tc.select(QTextCursor::WordUnderCursor);
  return tc.selectedText();
}

void CodeEditor::keyPressEvent(QKeyEvent *e) {
  if (QString("({[\"'").contains(e->text()) && !e->text().isEmpty()) {
    QPlainTextEdit::keyPressEvent(e);
    handleAutoClose(e);
    return;
  }
  if (c && c->popup()->isVisible()) {
    switch (e->key()) {
    case Qt::Key_Enter:
    case Qt::Key_Return:
    case Qt::Key_Escape:
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
      e->ignore();
      return;
    default:
      break;
    }
  }
  if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) {
    QString currentLine = textCursor().block().text();
    QPlainTextEdit::keyPressEvent(e);
    int spaces = 0;
    while (spaces < currentLine.length() && currentLine[spaces].isSpace())
      spaces++;
    if (currentLine.trimmed().endsWith("basla") ||
        currentLine.trimmed().endsWith("{")) {
      insertPlainText(QString(spaces + 4, ' '));
    } else {
      insertPlainText(QString(spaces, ' '));
    }
    return;
  }
  const bool isShortcut = (e->modifiers().testFlag(Qt::ControlModifier) &&
                           e->key() == Qt::Key_Space);
  if (!c || !isShortcut)
    QPlainTextEdit::keyPressEvent(e);
  const bool ctrlOrShift =
      e->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier);
  if (!c || (ctrlOrShift && e->text().isEmpty()))
    return;
  static QString eow("~!@#$%^&*()_+{}|:\"<>?,./;'[]\\-=");
  bool hasModifier = (e->modifiers() != Qt::NoModifier) && !ctrlOrShift;
  QString completionPrefix = textUnderCursor();
  if (!isShortcut &&
      (hasModifier || e->text().isEmpty() || completionPrefix.length() < 2 ||
       eow.contains(e->text().right(1)))) {
    c->popup()->hide();
    return;
  }
  if (completionPrefix != c->completionPrefix()) {
    c->setCompletionPrefix(completionPrefix);
    c->popup()->setCurrentIndex(c->completionModel()->index(0, 0));
  }
  QRect cr = cursorRect();
  cr.setWidth(c->popup()->sizeHintForColumn(0) +
              c->popup()->verticalScrollBar()->sizeHint().width());
  c->complete(cr);
}

int CodeEditor::lineNumberAreaWidth() {
  int digits = 1;
  int max = qMax(1, blockCount());
  while (max >= 10) {
    max /= 10;
    digits++;
  }
  return 15 + fontMetrics().horizontalAdvance(QLatin1Char('9')) * digits + 10;
}

void CodeEditor::updateLineNumberAreaWidth(int) {
  setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

void CodeEditor::updateLineNumberArea(const QRect &rect, int dy) {
  if (dy)
    lineNumberArea->scroll(0, dy);
  else
    lineNumberArea->update(0, rect.y(), lineNumberArea->width(), rect.height());
  if (rect.contains(viewport()->rect()))
    updateLineNumberAreaWidth(0);
}

void CodeEditor::resizeEvent(QResizeEvent *e) {
  QPlainTextEdit::resizeEvent(e);
  lineNumberArea->setGeometry(QRect(contentsRect().left(), contentsRect().top(),
                                    lineNumberAreaWidth(),
                                    contentsRect().height()));
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event) {
  QPainter painter(lineNumberArea);
  painter.fillRect(event->rect(), QColor(30, 30, 30));
  painter.setPen(QColor(133, 133, 133));
  QTextBlock block = firstVisibleBlock();
  int blockNumber = block.blockNumber();
  int top =
      qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
  while (block.isValid() && top <= event->rect().bottom()) {
    if (block.isVisible()) {
      painter.drawText(0, top, lineNumberArea->width() - 5,
                       fontMetrics().height(), Qt::AlignRight,
                       QString::number(blockNumber + 1));
    }
    block = block.next();
    top =
        qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    ++blockNumber;
  }
}

LineNumberArea::LineNumberArea(CodeEditor *editor)
    : QWidget(editor), codeEditor(editor) {}
QSize LineNumberArea::sizeHint() const {
  return QSize(codeEditor->lineNumberAreaWidth(), 0);
}
void LineNumberArea::paintEvent(QPaintEvent *event) {
  codeEditor->lineNumberAreaPaintEvent(event);
}

// --- MainWindow ---
MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {
  setWindowTitle("TD - Türkçe Derleyici (Serhat Compiler Pro)");
  resize(1300, 900);

  setWindowTitle("TD - Türkçe Derleyici (Serhat Compiler Pro)");
  resize(1300, 900);

  QWidget *centralWidget = new QWidget();
  QVBoxLayout *vMainLayout = new QVBoxLayout(centralWidget);
  vMainLayout->setContentsMargins(0, 0, 0, 0);
  vMainLayout->setSpacing(0);

  editor = new CodeEditor();

  miniMap = new QPlainTextEdit();
  miniMap->setReadOnly(true);
  miniMap->setFixedWidth(110);
  miniMap->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  miniMap->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  miniMap->setFont(QFont("Consolas", 3));

  connect(editor->document(), &QTextDocument::contentsChanged,
          [this]() { miniMap->setPlainText(editor->toPlainText()); });
  connect(editor->verticalScrollBar(), &QScrollBar::valueChanged,
          [this](int val) {
            double ratio =
                (double)val / (editor->verticalScrollBar()->maximum()
                                   ? editor->verticalScrollBar()->maximum()
                                   : 1);
            miniMap->verticalScrollBar()->setValue(
                ratio * miniMap->verticalScrollBar()->maximum());
          });

  searchPanel = new QFrame();
  searchPanel->setVisible(false);
  QHBoxLayout *searchLayout = new QHBoxLayout(searchPanel);
  searchLayout->setContentsMargins(15, 8, 15, 8);
  searchLayout->setSpacing(10);

  QVBoxLayout *searchVLayout = new QVBoxLayout(); // Çok satırlı arama paneli
  QHBoxLayout *findRow = new QHBoxLayout();
  QHBoxLayout *replaceRow = new QHBoxLayout();

  searchEdit = new QLineEdit();
  searchEdit->setPlaceholderText("Kod içinde ara...");

  replaceEdit = new QLineEdit();
  replaceEdit->setPlaceholderText("Bununla değiştir...");

  QString lineEditStyle =
      "QLineEdit { padding: 4px 10px; border-radius: 4px; border: 1px solid "
      "#45475a; background: #1e1e2e; color: #cdd6f4; }";
  searchEdit->setStyleSheet(lineEditStyle);
  replaceEdit->setStyleSheet(lineEditStyle);

  btnNext = new QPushButton("▼");
  btnPrev = new QPushButton("▲");
  btnReplace = new QPushButton("Değiştir");
  btnReplaceAll = new QPushButton("Tümünü Değiştir");
  QPushButton *btnClose = new QPushButton("✕");

  QString btnStyle =
      "QPushButton { background: #313244; color: #cdd6f4; border: 1px solid "
      "#45475a; border-radius: 4px; padding: 3px 10px; font-size: 9pt; } "
      "QPushButton:hover { background: #45475a; border-color: #89b4fa; }";
  btnNext->setStyleSheet(btnStyle);
  btnPrev->setStyleSheet(btnStyle);
  btnReplace->setStyleSheet(btnStyle);
  btnReplaceAll->setStyleSheet(btnStyle);
  btnClose->setStyleSheet("QPushButton { color: #f38ba8; border: none; "
                          "background: transparent; font-size: 12pt; }");

  findRow->addWidget(new QLabel("🔍"));
  findRow->addWidget(searchEdit, 1);
  findRow->addWidget(btnPrev);
  findRow->addWidget(btnNext);

  replaceRow->addWidget(new QLabel("🔁"));
  replaceRow->addWidget(replaceEdit, 1);
  replaceRow->addWidget(btnReplace);
  replaceRow->addWidget(btnReplaceAll);
  replaceRow->addWidget(btnClose);

  searchVLayout->addLayout(findRow);
  searchVLayout->addLayout(replaceRow);
  searchLayout->addLayout(searchVLayout);

  searchPanel->setFixedHeight(75); // Genişlediği için boyutu arttı

  connect(btnNext, &QPushButton::clicked,
          [this]() { editor->find(searchEdit->text()); });
  connect(btnPrev, &QPushButton::clicked, [this]() {
    editor->find(searchEdit->text(), QTextDocument::FindBackward);
  });
  connect(btnReplace, &QPushButton::clicked, this, &MainWindow::replaceWord);
  connect(btnReplaceAll, &QPushButton::clicked, this, &MainWindow::replaceAll);
  connect(btnClose, &QPushButton::clicked, [this]() {
    searchPanel->hide();
    editor->setFocus();
  });
  connect(searchEdit, &QLineEdit::returnPressed,
          [this]() { editor->find(searchEdit->text()); });

  vMainLayout->addWidget(searchPanel);

  QStringList words = {"int",    "float",   "string", "bool",  "eger",
                       "yoksa",  "devamEt", "her",    "gorev", "don",
                       "yazdir", "al",      "dogru",  "yanlis"};
  completer = new QCompleter(words, this);
  completer->setCaseSensitivity(Qt::CaseInsensitive);
  editor->setCompleter(completer);

  output = new QTextEdit();
  output->setReadOnly(true);

  fileModel = new QFileSystemModel();
  fileModel->setRootPath(QDir::currentPath());
  fileExplorer = new QTreeView();
  fileExplorer->setModel(fileModel);
  fileExplorer->setRootIndex(fileModel->index(QDir::currentPath()));
  fileExplorer->setContextMenuPolicy(Qt::CustomContextMenu);
  fileExplorer->setColumnHidden(1, true);
  fileExplorer->setColumnHidden(2, true);
  fileExplorer->setColumnHidden(3, true);
  fileExplorer->header()->setStretchLastSection(true);

  connect(fileExplorer, &QTreeView::customContextMenuRequested, this,
          &MainWindow::onCustomContextMenu);

  activityBar = new QFrame();
  activityBar->setFixedWidth(52);
  activityBar->setObjectName("activityBar");
  QVBoxLayout *activityLayout = new QVBoxLayout(activityBar);
  activityLayout->setContentsMargins(4, 12, 4, 12);
  activityLayout->setSpacing(6);
  activityLayout->setAlignment(Qt::AlignTop);

  QPushButton *btnExplorer = new QPushButton("📁");
  QPushButton *btnSearch = new QPushButton("🔍");
  QPushButton *btnSettings = new QPushButton("⚙️");

  QString actBtnStyle =
      "QPushButton { background: transparent; border: none; border-radius: "
      "8px; "
      "font-size: 18pt; padding: 6px; color: #aaaaaa; }"
      "QPushButton:hover { background: rgba(255,255,255,0.12); color: #ffffff; "
      "}"
      "QPushButton:checked { background: rgba(0,122,204,0.3); color: #ffffff; "
      "border-left: 3px solid #007acc; border-radius: 0px; }";
  btnExplorer->setStyleSheet(actBtnStyle);
  btnSearch->setStyleSheet(actBtnStyle);
  btnSettings->setStyleSheet(actBtnStyle);
  btnExplorer->setFixedSize(44, 44);
  btnSearch->setFixedSize(44, 44);
  btnSettings->setFixedSize(44, 44);

  btnExplorer->setCheckable(true);
  btnSearch->setCheckable(true);
  btnSettings->setCheckable(true);
  btnExplorer->setChecked(true);
  activityLayout->addWidget(btnExplorer);
  activityLayout->addWidget(btnSearch);
  activityLayout->addWidget(btnSettings);

  QStackedWidget *sideStackedWidget = new QStackedWidget();
  sideStackedWidget->setFixedWidth(250);
  sideStackedWidget->addWidget(fileExplorer);

  QWidget *searchSidePanel = new QWidget();
  QVBoxLayout *ssl = new QVBoxLayout(searchSidePanel);
  ssl->addWidget(new QLabel("<b>Tüm Dosyalarda Ara</b>"));
  ssl->addWidget(new QLineEdit());
  ssl->addStretch();
  sideStackedWidget->addWidget(searchSidePanel);

  QWidget *settingsPanel = new QWidget();
  QVBoxLayout *sttl = new QVBoxLayout(settingsPanel);
  sttl->setContentsMargins(15, 20, 15, 20);
  sttl->addWidget(new QLabel("<b>Editör Görünümü</b>"));
  sttl->addWidget(new QLabel("Yazı Boyutu:"));
  QSpinBox *sb = new QSpinBox();
  sb->setRange(8, 72);
  sb->setValue(12);
  sttl->addWidget(sb);
  sttl->addWidget(new QLabel("Yazı Tipi:"));
  QFontComboBox *fontCombo = new QFontComboBox();
  fontCombo->setCurrentFont(QFont("Consolas"));
  sttl->addWidget(fontCombo);
  sttl->addStretch();
  sideStackedWidget->addWidget(settingsPanel);

  connect(sb, QOverload<int>::of(&QSpinBox::valueChanged), [this](int size) {
    QFont f = editor->font();
    f.setPointSize(size);
    editor->setFont(f);
    miniMap->setFont(QFont(f.family(), 3));
  });
  connect(fontCombo, &QFontComboBox::currentFontChanged,
          [this](const QFont &f) {
            int currentSize = editor->font().pointSize();
            QFont newFont = f;
            newFont.setPointSize(currentSize);
            editor->setFont(newFont);
            miniMap->setFont(QFont(f.family(), 3));
          });

  auto updateActivityBtns = [=](QPushButton *active) {
    btnExplorer->setChecked(active == btnExplorer);
    btnSearch->setChecked(active == btnSearch);
    btnSettings->setChecked(active == btnSettings);
  };
  connect(btnExplorer, &QPushButton::clicked, [=]() {
    sideStackedWidget->setCurrentIndex(0);
    updateActivityBtns(btnExplorer);
  });
  connect(btnSearch, &QPushButton::clicked, [=]() {
    sideStackedWidget->setCurrentIndex(1);
    updateActivityBtns(btnSearch);
  });
  connect(btnSettings, &QPushButton::clicked, [=]() {
    sideStackedWidget->setCurrentIndex(2);
    updateActivityBtns(btnSettings);
  });

  rightHelperPanel = new QFrame();
  rightHelperPanel->setFixedWidth(220);
  rightHelperPanel->setObjectName("rightPanel");
  QVBoxLayout *rightLayout = new QVBoxLayout(rightHelperPanel);
  rightLayout->setContentsMargins(10, 10, 10, 10);

  QLabel *helpTitle = new QLabel("📖  TR++ Döküman");
  helpTitle->setAlignment(Qt::AlignCenter);
  helpTitle->setStyleSheet(
      "font-size: 11pt; font-weight: bold; color: #007acc; "
      "padding: 8px 0px; border-bottom: 2px solid #007acc; margin-bottom: "
      "4px;");
  rightLayout->addWidget(helpTitle);

  commandListWidget = new QListWidget();
  commandListWidget->setFocusPolicy(Qt::NoFocus);
  commandListWidget->setStyleSheet(
      "QListWidget { border: none; background: transparent; font-size: 10pt; "
      "font-family: 'Consolas'; }"
      "QListWidget::item { padding: 6px 8px; border-radius: 5px; margin: 1px "
      "0; color: #333; }"
      "QListWidget::item:hover { background: rgba(0,122,204,0.12); color: "
      "#007acc; }"
      "QListWidget::item:selected { background: #007acc; color: white; "
      "border-radius: 5px; }");

  QStringList commandItems = {
      "yazdir -> cout",     "oku -> cin",    "tamsayi -> int",
      "metin -> string",    "eger -> if",    "degilse -> else",
      "dongu -> for",       "iken -> while", "basla -> {",
      "bitir -> }",         "don -> return", "ana_fonksiyon -> main",
      "satir_sonu -> endl", "ve -> <<"};
  commandListWidget->addItems(commandItems);
  rightLayout->addWidget(commandListWidget);

  docSearchEdit = new QLineEdit();
  docSearchEdit->setPlaceholderText("🔍  Komut ara...");
  docSearchEdit->setStyleSheet(
      "QLineEdit { padding: 6px 12px; border-radius: 14px; border: 1.5px solid "
      "#007acc; "
      "background: #f0f6ff; color: #1a1a2e; font-size: 10pt; }"
      "QLineEdit:focus { background: white; border-color: #0099ff; }");
  rightLayout->addWidget(docSearchEdit);

  connect(docSearchEdit, &QLineEdit::textChanged, [this](const QString &text) {
    for (int i = 0; i < commandListWidget->count(); ++i) {
      QListWidgetItem *item = commandListWidget->item(i);
      item->setHidden(!item->text().contains(text, Qt::CaseInsensitive));
    }
  });

  QSplitter *mainSplitter = new QSplitter(Qt::Horizontal);
  mainSplitter->addWidget(activityBar);
  mainSplitter->addWidget(sideStackedWidget);

  QWidget *editorArea = new QWidget();
  QHBoxLayout *hEditorLayout = new QHBoxLayout(editorArea);
  hEditorLayout->setContentsMargins(0, 0, 0, 0);
  hEditorLayout->setSpacing(0);
  hEditorLayout->addWidget(editor);
  hEditorLayout->addWidget(miniMap);

  mainSplitter->addWidget(editorArea);
  mainSplitter->addWidget(rightHelperPanel);
  mainSplitter->setStretchFactor(2, 1);
  mainSplitter->setCollapsible(0, false);
  mainSplitter->setCollapsible(3, true);

  vMainLayout->addWidget(mainSplitter);
  setCentralWidget(centralWidget);

  compileProcess = new QProcess(this);
  activeProcess = nullptr; // Initialize to null to avoid usage of old process

  terminalDock = new QDockWidget("⌨  Sistem Paneli");
  terminalDock->setObjectName("terminalDock");
  terminalDock->setStyleSheet(
      "QDockWidget { font-weight: bold; font-size: 9pt; }"
      "QDockWidget::title { background: #1a1a2e; padding: 6px 12px; "
      "text-align: left; border-bottom: 2px solid #007acc; color: #89b4fa; }");
  QWidget *terminalContainer = new QWidget();
  QVBoxLayout *terminalLayout = new QVBoxLayout(terminalContainer);
  terminalLayout->setContentsMargins(0, 0, 0, 0);
  terminalLayout->setSpacing(0);

  // --- Panele Özel Toolbar ---
  QFrame *terminalToolBar = new QFrame();
  terminalToolBar->setFixedHeight(36);
  terminalToolBar->setStyleSheet(
      "background: #1a1a2e; border-bottom: 1px solid #313244;");
  QHBoxLayout *ttLayout = new QHBoxLayout(terminalToolBar);
  ttLayout->setContentsMargins(12, 0, 12, 0);

  statusLed = new QLabel("●");
  statusLed->setStyleSheet("color: #2ea44f; font-size: 14pt;");
  statusText = new QLabel("Hazır");
  statusText->setStyleSheet(
      "font-size: 9pt; font-weight: bold; color: #4ec9b0;");

  QPushButton *btnClear = new QPushButton("🧹 Temizle");
  btnClear->setFixedWidth(85);
  btnClear->setStyleSheet(
      "QPushButton { background: #313244; color: #a6adc8; border: 1px solid "
      "#45475a; "
      "border-radius: 4px; padding: 4px; font-size: 9pt; }"
      "QPushButton:hover { background: #45475a; color: white; }");
  ttLayout->addWidget(statusLed);
  ttLayout->addWidget(statusText);
  ttLayout->addStretch();
  ttLayout->addWidget(btnClear);

  // --- Splitter (Çıktı ve Hatalar) ---
  QSplitter *terminalSplitter = new QSplitter(Qt::Vertical); // DİKEY SPLIT
  terminalSplitter->setStyleSheet(
      "QSplitter::handle { background: #313244; height: 2px; }");

  // Çıktı Paneli (Header + Text)
  QWidget *outputPanel = new QWidget();
  QVBoxLayout *outputPaneLayout = new QVBoxLayout(outputPanel);
  outputPaneLayout->setContentsMargins(0, 0, 0, 0);
  outputPaneLayout->setSpacing(0);

  QFrame *outputHeaderFrame = new QFrame();
  outputHeaderFrame->setFixedHeight(28);
  outputHeaderFrame->setStyleSheet(
      "background: #1e1e2e; border-bottom: 1px solid #313244;");
  QHBoxLayout *outHLayout = new QHBoxLayout(outputHeaderFrame);
  outHLayout->setContentsMargins(10, 0, 10, 0);
  QLabel *outputHeader = new QLabel("📤 ÇIKTI");
  outputHeader->setStyleSheet(
      "color: #a6e3a1; font-weight: bold; font-size: 8pt; border: none;");
  QPushButton *btnOutClear = new QPushButton("🧹");
  btnOutClear->setFixedSize(22, 22);
  btnOutClear->setToolTip("Çıktıyı Temizle");
  btnOutClear->setStyleSheet(
      "QPushButton { background: transparent; color: #585b70; border-radius: "
      "3px; } QPushButton:hover { background: #313244; color: white; }");
  outHLayout->addWidget(outputHeader);
  outHLayout->addStretch();
  outHLayout->addWidget(btnOutClear);

  outputPaneLayout->addWidget(outputHeaderFrame);
  output->setStyleSheet("background-color: #11111b; color: #cdd6f4; "
                        "font-family: 'Consolas', monospace; font-size: 11pt; "
                        "border: none; padding: 10px;");
  outputPaneLayout->addWidget(output);

  // Hatalar Paneli (Header + Text)
  QWidget *errorPanel = new QWidget();
  QVBoxLayout *errorPaneLayout = new QVBoxLayout(errorPanel);
  errorPaneLayout->setContentsMargins(0, 0, 0, 0);
  errorPaneLayout->setSpacing(0);

  QFrame *errorHeaderFrame = new QFrame();
  errorHeaderFrame->setFixedHeight(28);
  errorHeaderFrame->setStyleSheet(
      "background: #1e1e2e; border-bottom: 1px solid #313244;");
  QHBoxLayout *errHLayout = new QHBoxLayout(errorHeaderFrame);
  errHLayout->setContentsMargins(10, 0, 10, 0);
  QLabel *errorHeader = new QLabel("⛔ HATALAR");
  errorHeader->setStyleSheet(
      "color: #f38ba8; font-weight: bold; font-size: 8pt; border: none;");
  QPushButton *btnErrClear = new QPushButton("🧹");
  btnErrClear->setFixedSize(22, 22);
  btnErrClear->setToolTip("Hataları Temizle");
  btnErrClear->setStyleSheet(
      "QPushButton { background: transparent; color: #585b70; border-radius: "
      "3px; } QPushButton:hover { background: #313244; color: white; }");
  errHLayout->addWidget(errorHeader);
  errHLayout->addStretch();
  errHLayout->addWidget(btnErrClear);

  errorPaneLayout->addWidget(errorHeaderFrame);
  errorOutput = new QTextEdit();
  errorOutput->setReadOnly(true);
  errorOutput->setPlaceholderText("  Hata yok.");
  errorOutput->setStyleSheet("background-color: #0d0d1a; color: #f38ba8; "
                             "font-family: 'Consolas', monospace; font-size: "
                             "10pt; border: none; padding: 10px;");
  errorPaneLayout->addWidget(errorOutput);

  terminalSplitter->addWidget(outputPanel);
  terminalSplitter->addWidget(errorPanel);
  terminalSplitter->setStretchFactor(0, 2);
  terminalSplitter->setStretchFactor(1, 1);

  connect(btnOutClear, &QPushButton::clicked, output, &QTextEdit::clear);
  connect(btnErrClear, &QPushButton::clicked, errorOutput, &QTextEdit::clear);

  // --- Alt Konsol Girişi (Sabit) ---
  QFrame *inputBar = new QFrame();
  inputBar->setStyleSheet(
      "background: #1a1a2e; border-top: 2px solid #313244;");
  QHBoxLayout *inputLayout = new QHBoxLayout(inputBar);
  inputLayout->setContentsMargins(10, 8, 10, 8);
  QLabel *promptLabel = new QLabel("❯");
  promptLabel->setStyleSheet(
      "color: #a6e3a1; font-size: 14pt; font-weight: bold;");
  terminalInput = new QLineEdit();
  terminalInput->setPlaceholderText("❯  Veri girişini buraya yapın ve ENTER'a basın...");
  terminalInput->setObjectName("terminalInput");
  terminalInput->setStyleSheet("QLineEdit { background: #1e1e2e; color: #a6e3a1; "
                               "border: 2px solid #45475a; border-radius: 8px; "
                               "padding: 8px 12px; font-family: 'Consolas'; font-size: 11pt; }"
                               "QLineEdit:focus { border-color: #fab387; background: #24273a; }");
  terminalInput->setFixedHeight(42);

  // Akıllı Yazma: Çıktı alanındayken yazmaya başlayınca girişe odaklan
  output->setFocusPolicy(Qt::ClickFocus);
  output->installEventFilter(this);

  inputLayout->addWidget(promptLabel);
  inputLayout->addWidget(terminalInput, 1);

  connect(terminalInput, &QLineEdit::returnPressed, this,
          &MainWindow::sendToProcess);

  terminalLayout->addWidget(terminalToolBar);
  terminalLayout->addWidget(terminalSplitter, 1);
  terminalLayout->addWidget(inputBar);

  terminalDock->setWidget(terminalContainer);
  addDockWidget(Qt::BottomDockWidgetArea, terminalDock);

  connect(btnClear, &QPushButton::clicked, [this]() {
    output->clear();
    errorOutput->clear();
  });

  setupMenus();
  setupToolbar();

  statusBar()->showMessage("Hazır");
  statusLabel = new QLabel("Satır: 1, Sütun: 1");
  statusBar()->addPermanentWidget(statusLabel);

  QPushButton *btnToggleTerminal = new QPushButton(" ⌨ Terminal ");
  btnToggleTerminal->setCheckable(true);
  btnToggleTerminal->setChecked(true);
  statusBar()->addPermanentWidget(btnToggleTerminal);
  connect(btnToggleTerminal, &QPushButton::toggled,
          [this](bool visible) { terminalDock->setVisible(visible); });

  QAction *toggleTermAction = new QAction(this);
  toggleTermAction->setShortcut(QKeySequence("Ctrl+J"));
  connect(toggleTermAction, &QAction::triggered,
          [btnToggleTerminal]() { btnToggleTerminal->toggle(); });
  addAction(toggleTermAction);

  QAction *findAction = new QAction(this);
  findAction->setShortcut(QKeySequence::Find);
  connect(findAction, &QAction::triggered, [this]() {
    searchPanel->show();
    searchEdit->setFocus();
    searchEdit->selectAll();
  });
  addAction(findAction);

  QAction *goToLineAction = new QAction(this);
  goToLineAction->setShortcut(QKeySequence("Ctrl+G"));
  connect(goToLineAction, &QAction::triggered, this, &MainWindow::goToLine);
  addAction(goToLineAction);

  // F11 Tam Ekran
  QAction *fsAction = new QAction(this);
  fsAction->setShortcut(QKeySequence("F11"));
  connect(fsAction, &QAction::triggered, this, &MainWindow::toggleFullScreen);
  addAction(fsAction);

  // Otomatik Kayıt Zamanlayıcısı (60 sn)
    // Otomatik kaydetme artık kapalı (Kullanıcı istediğinde basacak)
    // autoSaveTimer->start(60000); 
  connect(editor, &CodeEditor::cursorPositionChanged, this,
          &MainWindow::updateStatusBar);
  setDarkMode();

  updateRecentFileActions();

  // Terminal Başlangıç Boyutunu Küçült (Ekranın %25'i)
  QList<int> mainSizes;
  mainSizes << 50 << 250 << 800 << 200; // Explorer, Stacked, Editor, Right
  mainSplitter->setSizes(mainSizes);

  QList<int> termDockSizes;
  termDockSizes
      << 700 << 200; // Üst %75 Editor Alanı, Alt %25 Terminal Alanı (Yaklaşık)
  // Not: Bu kısım central widget ile dock arasındaki ilişkiyi splitter
  // üzerinden çözer. Ancak dock widget boyutu için en garanti yol:
  resizeDocks({terminalDock}, {200}, Qt::Vertical);
}

MainWindow::~MainWindow() {
  if (activeProcess) {
    activeProcess->kill();
    activeProcess->deleteLater();
  }
}

void MainWindow::readProcessOutput() {
  if (activeProcess) {
    QByteArray data = activeProcess->readAllStandardOutput();
    output->append(QString::fromUtf8(data));
  }
}


bool MainWindow::yasakliKelimeKontrol(const string &satir) {
  if (satir.find("system") != string::npos ||
      satir.find("exit") != string::npos) {
    output->append("<b style='color:#ff4444;'>⚠️ GÜVENLİK: Tehlikeli komut "
                   "engellendi!</b>");
    return true;
  }
  return false;
}

bool MainWindow::noktalivirgulGerekli(const string &satir) {
  if (satir.find("yazdir") != string::npos ||
      satir.find("oku") != string::npos || satir.find("=") != string::npos ||
      satir.find("don") != string::npos ||
      satir.find("satir_sonu") != string::npos ||
      satir.find("tamsayi") != string::npos ||
      satir.find("metin") != string::npos)
    return true;
  return false;
}
void MainWindow::runCode() {
  output->clear();
  errorOutput->clear();
  terminalDock->show();

  if (activeProcess && activeProcess->state() == QProcess::Running) {
    activeProcess->kill();
    activeProcess->waitForFinished(1000);
  }

  QProcess::execute("taskkill", QStringList() << "/F" << "/IM"
                                              << "serhat_program.exe" << "/T");

  statusLed->setStyleSheet("color: #fab387; font-size: 14pt;");
  statusText->setText("Derleniyor...");
  output->append("<b style='color:#89b4fa;'>[Sistem]</b> <span "
                 "style='color:#cdd6f4;'>TR++ kodu işleniyor...</span>");

  string trCode = editor->toPlainText().toStdString();
  stringstream ss(trCode);
  string satir;
  // Kod Çevirme Yardımcıları
  auto tr_trim = [](string s) -> string {
    size_t b = s.find_first_not_of(" \t\r\n");
    size_t e = s.find_last_not_of(" \t\r\n");
    return (b == string::npos) ? "" : s.substr(b, e - b + 1);
  };

  auto tr_replace = [](string str, const string &from,
                       const string &to) -> string {
    size_t start_pos = 0;
    while ((start_pos = str.find(from, start_pos)) != string::npos) {
      str.replace(start_pos, from.length(), to);
      start_pos += to.length();
    }
    return str;
  };

  string codeBody = "";
  while (getline(ss, satir)) {
    string t = tr_trim(satir);
    if (t.empty() || t.substr(0, 2) == "//")
      continue;

    if (satir.find("system(") != string::npos ||
        satir.find("exit(") != string::npos) {
      output->append("<b style='color:#f38ba8;'>⚠️ GÜVENLİK:</b> Tehlikeli "
                     "komut engellendi!");
      continue;
    }

    string processedLine = satir;

    // 1. Nokta (.) Kontrolü KALDIRILDI (Artık ; kullanıyoruz)
    // C++ zaten ; ile çalıştığı için ekstra işleme gerek yok.

    // 2. Anahtar Kelime Çevrimleri (tr_replace kullanıyoruz)
    processedLine = tr_replace(processedLine, "tamsayi ", "int ");
    processedLine = tr_replace(processedLine, "metin ", "string ");
    processedLine = tr_replace(processedLine, "ondalikli ", "double ");
    processedLine = tr_replace(processedLine, "mantiksal ", "bool ");
    processedLine = tr_replace(processedLine, "ana_fonksiyon", "int main()");
    processedLine = tr_replace(processedLine, "basla", "{");
    processedLine = tr_replace(processedLine, "bitir", "}");
    processedLine = tr_replace(processedLine, "degilse", "else");
    processedLine = tr_replace(processedLine, "yoksa", "else");
    processedLine = tr_replace(processedLine, "eger", "if");
    processedLine = tr_replace(processedLine, "iken", "while");
    processedLine = tr_replace(processedLine, "dongu", "for");
    processedLine = tr_replace(processedLine, "dogru", "true");
    processedLine = tr_replace(processedLine, "yanlis", "false");
    processedLine = tr_replace(processedLine, "don ", "return ");
    processedLine = tr_replace(processedLine, "satir_sonu", "endl");

    // 3. Yazdır Komutu (Artık + işaretini otomatik << yapıyor ki hata vermesin)
    if (processedLine.find("yazdir") != string::npos) {
        bool hadParenthesis = (processedLine.find("yazdir(") != string::npos);
        processedLine = tr_replace(processedLine, "yazdir(", "cout << ");
        processedLine = tr_replace(processedLine, "yazdir", "cout << ");
        
        // Eğer fonksiyona benzer kullanılmışsa sondaki parantezi temizle
        if (hadParenthesis) {
            size_t lastParen = processedLine.find_last_of(")");
            if (lastParen != string::npos) {
                processedLine.erase(lastParen, 1);
            }
        }

        // Tırnak içindekiler hariç + işaretlerini << yap
        bool inQuotes = false;
        for (size_t i = 0; i < (int)processedLine.length(); ++i) {
            if (processedLine[i] == '"') inQuotes = !inQuotes;
            if (!inQuotes && processedLine[i] == '+') {
                processedLine[i] = '<';
                processedLine.insert(i + 1, "<");
                i++;
            }
        }

        if (processedLine.find(";") != string::npos) {
            processedLine.replace(processedLine.find(";"), 1, " << endl;");
        } else {
            processedLine += " << endl;";
        }
    }

    // 4. Okuma Komutu (oku(isim); veya al(isim);)
    if (processedLine.find("oku(") != string::npos || processedLine.find("al(") != string::npos) {
      string cmd = (processedLine.find("oku(") != string::npos) ? "oku(" : "al(";
      size_t start = processedLine.find(cmd);
      size_t end = processedLine.find(")", start);
      if (start != string::npos && end != string::npos) {
        string varName = processedLine.substr(start + cmd.length(), end - start - cmd.length());
        processedLine.replace(start, end - start + 1, "cin >> " + varName);
      }
    }

    // 5. Matematik Fonksiyonları
    processedLine = tr_replace(processedLine, "karekok(", "sqrt(");
    processedLine = tr_replace(processedLine, "mutlak(", "abs(");
    processedLine = tr_replace(processedLine, "us(", "pow(");
    processedLine = tr_replace(processedLine, "yuvarla(", "round(");

    codeBody += processedLine + "\n";
  }

  // Nihai C++ Kodunu Birleştirme
  string finalCpp;
  string headers = "#include <iostream>\n#include <string>\n#include "
                   "<vector>\n#include <cmath>\nusing namespace std;\n\n";
  int headerLineCount =
      6; // iostream, string, vector, cmath, using namespace, newline

  if (codeBody.find("main()") == string::npos) {
    finalCpp = headers + "int main() {\n" + codeBody + "\nreturn 0;\n}";
  } else {
    finalCpp = headers + codeBody;
  }

  QFile file("temp_cikti.cpp");
  if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
    QTextStream out(&file);
    out << QString::fromStdString(finalCpp);
    file.close();
  }

  if (!compileProcess)
    compileProcess = new QProcess(this);
  else
    compileProcess->kill();

  disconnect(compileProcess, nullptr, nullptr, nullptr);

  connect(compileProcess,
          QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
          [=](int exitCode) {
            if (exitCode != 0) {
              statusLed->setStyleSheet("color: #f38ba8; font-size: 14pt;");
              statusText->setText("Hata!");
              QString errors = compileProcess->readAllStandardError();
              errorOutput->clear();
              errorOutput->append(
                  "<b style='color:#f38ba8;'>⛔ [Derleme Hatası]</b>");
              QStringList lines = errors.split("\n");
              // Dosya isimsizse "Çalıştır" butonuna bastığında artık hiçbir şey sormuyoruz.
              // Sadece kod zaten bir dosyaya bağlıysa sessizce güncel halini kaydediyoruz.
              if (!currentFile.isEmpty()) {
                  saveFile();
              }
              for (QString l : lines) {
                if (l.isEmpty())
                  continue;
                l.replace("temp_cikti.cpp:", "Satır ");
                errorOutput->append(
                    "<span "
                    "style='color:#f38ba8;font-family:Consolas;'>&nbsp;&nbsp;" +
                    l.toHtmlEscaped() + "</span>");
              }
              parseErrorAndHighlight(errors, headerLineCount);
              return;
            }

            statusText->setText("Çalışıyor...");
            output->append("<b style='color:#a6e3a1;'>[Sistem]</b> <span "
                           "style='color:#cdd6f4;'>Program başlatıldı.</span>");
            output->append(""); // Temiz bir başlangıç için boş satır

            if (activeProcess) {
              activeProcess->kill();
              activeProcess->deleteLater();
            }
            activeProcess = new QProcess(this);

            connect(activeProcess, &QProcess::readyReadStandardOutput, [=]() {
              QString data = activeProcess->readAllStandardOutput();
              output->moveCursor(QTextCursor::End);
              output->insertHtml(
                  "<span style='color:#cdd6f4;font-family:Consolas;'>" +
                  data.toHtmlEscaped() + "</span>");
              output->ensureCursorVisible();
            });
            connect(activeProcess, &QProcess::readyReadStandardError, [=]() {
              QString err = activeProcess->readAllStandardError();
              errorOutput->append(
                  "<span style='color:#f38ba8;font-family:Consolas;'>" + err +
                  "</span>");
            });
            connect(
                activeProcess,
                QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                [=](int exitCode) {
                  statusLed->setStyleSheet("color: #a6e3a1; font-size: 14pt;");
                  statusText->setText("Hazır");
                  output->append(
                      "<b style='color:#89b4fa;'>[Sistem]</b> " +
                      (exitCode == 0
                           ? "✅ Tamamlandı."
                           : "❌ Hata Kodu: " + QString::number(exitCode)));
                });

            activeProcess->start(QDir::currentPath() + "/serhat_program.exe");
            terminalInput->setFocus(); // Otomatik odaklan
          });

  compileProcess->start("g++", QStringList()
                                   << "temp_cikti.cpp" << "-o"
                                   << "serhat_program.exe" << "-std=c++17");
}

void MainWindow::parseErrorAndHighlight(QString errorOutput,
                                        int headerLineCount) {
  QRegularExpression re("temp_cikti.cpp:(\\d+):");
  QRegularExpressionMatchIterator it = re.globalMatch(errorOutput);
  QList<QTextEdit::ExtraSelection> selections;
  while (it.hasNext()) {
    QRegularExpressionMatch match = it.next();
    int cppLine = match.captured(1).toInt();
    int trLine = cppLine - headerLineCount; // Dinamik header hesabı
    if (trLine < 0)
      trLine = 0;

    QTextEdit::ExtraSelection selection;
    selection.format.setBackground(
        QColor(243, 139, 168, 60)); // Biraz daha belirgin
    selection.format.setProperty(QTextFormat::FullWidthSelection, true);
    selection.cursor =
        QTextCursor(editor->document()->findBlockByNumber(trLine));
    selections.append(selection);
  }
  editor->setExtraSelections(selections);
}

void MainWindow::exportToPdf() {
  QString fileName = QFileDialog::getSaveFileName(this, "PDF Olarak Kaydet", "",
                                                  "PDF Dosyası (*.pdf)");
  if (fileName.isEmpty())
    return;
  QPdfWriter writer(fileName);
  writer.setPageSize(QPageSize(QPageSize::A4));
  QTextDocument doc;
  doc.setHtml("<h1>TD Kod Çıktısı</h1><hr><pre>" + editor->toPlainText() +
              "</pre>");
  doc.print(&writer);
}

void MainWindow::onCustomContextMenu(const QPoint &point) {
  QModelIndex index = fileExplorer->indexAt(point);
  if (index.isValid()) {
    QMenu contextMenu(this);
    contextMenu.addAction("Dosyayı Sil", this, &MainWindow::deleteFile);
    contextMenu.exec(fileExplorer->viewport()->mapToGlobal(point));
  }
}

void MainWindow::deleteFile() {
  QModelIndex index = fileExplorer->currentIndex();
  if (index.isValid() &&
      QMessageBox::question(this, "Sil", "Emin misin?") == QMessageBox::Yes)
    fileModel->remove(index);
}

void MainWindow::newFile() {
  editor->clear();
  currentFile = "";
  setWindowTitle("Yeni Dosya - Serhat Compiler Pro");
}

void MainWindow::openFile() {
  QString fileName = QFileDialog::getOpenFileName(
      this, "Dosya Aç", "", "TR++ Dosyası (*.trpp);;Tüm Dosyalar (*.*)");
  if (!fileName.isEmpty()) {
    QFile file(fileName);
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
      editor->setPlainText(file.readAll());
      file.close();
      currentFile = fileName;
      updateRecentFileActions(fileName);
      setWindowTitle(QFileInfo(fileName).fileName() + " - Serhat Compiler Pro");
    }
  }
}

void MainWindow::saveFile() {
    QString fileName = currentFile;
    if (fileName.isEmpty()) {
        fileName = QFileDialog::getSaveFileName(
            this, "Kaydet", "", "TR++ Dosyası (*.trpp);;Tüm Dosyalar (*.*)");
        if (fileName.isEmpty()) return;
        currentFile = fileName;
    }

    QFile file(fileName);
    if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
        QTextStream out(&file);
        out << editor->toPlainText();
        file.close();
        
        currentFile = fileName;
        updateRecentFileActions(fileName);
        editor->document()->setModified(false);
        statusBar()->showMessage("Dosya kaydedildi: " + fileName, 3000);
        updateWindowTitle();
    }
}

void MainWindow::setupMenus() {
  // Dosya Menüsü
  QMenu *fileMenu = menuBar()->addMenu("Dosya");
  fileMenu->addAction("📄 Yeni", QKeySequence::New, this, SLOT(newFile()));
  fileMenu->addAction("📁 Aç", QKeySequence::Open, this, SLOT(openFile()));
  fileMenu->addAction("💾 Kaydet", QKeySequence::Save, this, SLOT(saveFile()));

  recentFilesMenu = fileMenu->addMenu("📂 Son Açılanlar");
  for (int i = 0; i < 5; ++i) {
    recentFileActions[i] = new QAction(this);
    recentFileActions[i]->setVisible(false);
    connect(recentFileActions[i], SIGNAL(triggered()), this,
            SLOT(openRecentFile()));
    recentFilesMenu->addAction(recentFileActions[i]);
  }

  fileMenu->addSeparator();
  fileMenu->addAction("📋 PDF Olarak Aktar", this, SLOT(exportToPdf()));
  fileMenu->addAction("🗑️ Dosyayı Sil", this, SLOT(deleteFile()));
  fileMenu->addSeparator();
  fileMenu->addAction("🚪 Çıkış", this, SLOT(close()));

  QMenu *editMenu = menuBar()->addMenu("&Düzen");
  editMenu->addAction("Geri Al", QKeySequence::Undo, this, &MainWindow::undoAction);
  editMenu->addAction("İleri Al", QKeySequence::Redo, this, &MainWindow::redoAction);
  editMenu->addAction("Terminali Temizle", QKeySequence("Ctrl+L"), this, &MainWindow::clearTerminal);

  QMenu *buildMenu = menuBar()->addMenu("&Derleme");
  buildMenu->addAction("Derle ve Çalıştır", QKeySequence("F5"), this, &MainWindow::runCode);
  buildMenu->addAction("İşlemi Durdur", QKeySequence("Shift+F5"), this, &MainWindow::stopProcess);

  QMenu *helpMenu = menuBar()->addMenu("&Yardım");
  helpMenu->addAction("Dökümantasyon", this, &MainWindow::showHelp);
  helpMenu->addAction("Hakkında", this, &MainWindow::showAbout);
}

void MainWindow::setupToolbar() {
  mainToolBar = addToolBar("Tools");
  mainToolBar->setMovable(false);
  mainToolBar->setIconSize(QSize(16, 16));
  mainToolBar->setStyleSheet(
      "QToolBar { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, "
      "stop:0 #2b2b3b, stop:1 #1e1e2e); "
      "border-bottom: 1px solid #007acc; spacing: 6px; padding: 3px 8px; }"
      "QToolBar::separator { background: #444; width: 1px; margin: 4px 4px; }"
      "QToolButton { color: #cccccc; background: transparent; border: none; "
      "border-radius: 5px; padding: 4px 8px; font-size: 10pt; }"
      "QToolButton:hover { background: rgba(255,255,255,0.12); color: white; }"
      "QToolButton:pressed { background: rgba(0,122,204,0.3); }");

  QPushButton *runBtn = new QPushButton("  ÇALIŞTIR  ");
  runBtn->setCursor(Qt::PointingHandCursor);
  runBtn->setStyleSheet(
      "QPushButton { background: qlineargradient(x1:0,y1:0,x2:0,y2:1, "
      "stop:0 #238636, stop:1 #2ea44f); color: white; border-radius: 6px; "
      "font-weight: bold; font-size: 10pt; padding: 6px 16px; border: 1px solid #30363d; }"
      "QPushButton:hover { background: #2ea44f; border-color: #8b949e; }"
      "QPushButton:pressed { background: #238636; }"
  );
  mainToolBar->addWidget(runBtn);
  connect(runBtn, &QPushButton::clicked, this, &MainWindow::runCode);

  QWidget *spacer1 = new QWidget();
  spacer1->setFixedWidth(8);
  mainToolBar->addWidget(spacer1);

  QPushButton *stopBtn = new QPushButton("  DURDUR  ");
  stopBtn->setCursor(Qt::PointingHandCursor);
  stopBtn->setStyleSheet(
      "QPushButton { background: transparent; color: #f85149; border: 1px solid #30363d; "
      "border-radius: 6px; font-weight: bold; font-size: 10pt; padding: 6px 16px; }"
      "QPushButton:hover { background: rgba(248, 81, 73, 0.1); border-color: #f85149; }"
      "QPushButton:pressed { background: rgba(248, 81, 73, 0.2); }"
  );
  mainToolBar->addWidget(stopBtn);
  connect(stopBtn, &QPushButton::clicked, this, &MainWindow::stopProcess);

  mainToolBar->addSeparator();
  QWidget *spacer2 = new QWidget();
  spacer2->setFixedWidth(8);
  mainToolBar->addWidget(spacer2);
  mainToolBar->addAction("📄 Yeni", this, &MainWindow::newFile);
  mainToolBar->addAction("📁 Aç", this, &MainWindow::openFile);
  mainToolBar->addAction("💾 Kaydet", this, &MainWindow::saveFile);
  mainToolBar->addSeparator();
  mainToolBar->addAction("🧹 Çıktıyı Temizle", output, &QTextEdit::clear);
  mainToolBar->addAction("❓ Yardım", this, &MainWindow::showHelp);
  mainToolBar->addSeparator();
}

void MainWindow::stopProcess() {
  if (compileProcess && compileProcess->state() == QProcess::Running) {
    compileProcess->kill();
    output->append(
        "<b style='color:#f38ba8;'>[Sistem]</b> Derleme durduruldu.");
  }

  if (activeProcess && activeProcess->state() == QProcess::Running) {
    activeProcess->kill();
    statusLed->setStyleSheet("color: #f38ba8; font-size: 14pt;");
    statusText->setText("Durduruldu");
    output->append(
        "<b style='color:#f38ba8;'>[Sistem]</b> Program sonlandırıldı.");
  } else {
    QProcess::execute("taskkill", QStringList()
                                      << "/F" << "/IM" << "serhat_program.exe"
                                      << "/T");
    output->append("<b style='color:gray;'>[Sistem]</b> Süreçler temizlendi.");
  }
}

void MainWindow::showHelp() {
  QString helpTxt = "<h3>Serhat Compiler Pro Yardım</h3><hr>"
                    "<p><b>TR++ Komutları:</b> Sağdaki döküman panelini "
                    "kullanabilirsin kanka.</p>"
                    "<p><b>Kısayollar:</b><br>• <b>F5:</b> Çalıştır<br>• "
                    "<b>Shift+F5:</b> Durdur<br>• <b>Ctrl+L:</b> Temizle</p>";
  QMessageBox::about(this, "Yardım", helpTxt);
}

void MainWindow::showAbout() {
  QMessageBox::about(
      this, "Hakkında",
      "<b>TR++ Türkçe Derleyici v1.9</b><br>Serhat tarafından geliştirildi.");
}
void MainWindow::compileOnly() {
  // Şimdilik sadece mesaj yazdıralım, ileride detaylandırabilirsin
  output->append("<b style='color:#569cd6;'>[Sistem]</b> Sadece derleme işlemi "
                 "başlatıldı (Henüz aktif değil)...");
}
void MainWindow::setDarkMode() {
    // Ana Stil Sayfası (Karanlık ve Profesyonel)
    qApp->setStyleSheet(R"(
        QMainWindow { background-color: #0d1117; }

        /* TOOLBAR */
        QToolBar { 
            background-color: #161b22; 
            border-bottom: 1px solid #30363d; 
            spacing: 8px; padding: 4px;
        }
        QToolButton { 
            color: #c9d1d9; background: transparent; border-radius: 6px; padding: 6px; 
        }
        QToolButton:hover { background: #21262d; border: 1px solid #8b949e; }

        /* MENU BAR */
        QMenuBar { background-color: #161b22; color: #c9d1d9; border-bottom: 1px solid #30363d; padding: 2px; }
        QMenuBar::item:selected { background: #21262d; border-radius: 4px; }
        QMenu { background-color: #161b22; color: #c9d1d9; border: 1px solid #30363d; border-radius: 8px; padding: 4px; }
        QMenu::item:selected { background: #1f6feb; color: white; border-radius: 4px; }

        /* DOCK WIDGETS */
        QDockWidget { color: #8b949e; font-weight: bold; }
        QDockWidget::title { 
            background: #161b22; padding: 8px; border-bottom: 1px solid #30363d; 
            text-align: left; color: #58a6ff; 
        }

        /* EXPLORER & LISTS */
        QTreeView { 
            background-color: #0d1117; color: #c9d1d9; border: none; outline: none; 
            font-family: 'Segoe UI'; font-size: 10pt;
        }
        QTreeView::item { padding: 4px; border-radius: 4px; }
        QTreeView::item:selected { background: #1f6feb; }
        QTreeView::item:hover { background: #21262d; }

        QListWidget { background-color: #0d1117; color: #c9d1d9; border: none; outline: none; }
        QListWidget::item { padding: 8px; border-radius: 6px; }
        QListWidget::item:selected { background: #1f6feb; color: white; }

        /* SCROLLBARS (Slim & Modern) */
        QScrollBar:vertical { background: #0d1117; width: 10px; margin: 0; }
        QScrollBar::handle:vertical { background: #30363d; border-radius: 5px; min-height: 20px; }
        QScrollBar::handle:vertical:hover { background: #8b949e; }

        /* ACTIVITY BAR */
        QFrame#activityBar { 
            background-color: #161b22; 
            border-right: 1px solid #30363d; 
        }
    )");

  statusText->setStyleSheet(
      "color: #a6e3a1; font-size: 9pt; font-weight: bold;");
}

void MainWindow::updateStatusBar() {
  QTextCursor cursor = editor->textCursor();
  int line = cursor.blockNumber() + 1;
  int col = cursor.columnNumber() + 1;
  statusLabel->setText(QString("Satır: %1, Sütun: %2").arg(line).arg(col));
}

void MainWindow::sendToProcess() {
    if (!activeProcess || activeProcess->state() != QProcess::Running) {
        output->append("<span style='color:#f38ba8;'>⚠ Çalışan bir program yok.</span>");
        return;
    }
    QString input = terminalInput->text();
    terminalInput->clear();
    // Terminalde kullanıcının girdiğini göster ve alt satıra geç (Karışıklığı önle)
    output->append("<span style='color:#a6e3a1;'>❯ " + input + "</span>");
    output->append(""); // Bir alt satıra geç ki program çıktısı temiz görünsün
    
    // Programa gönder (newline ile)
    activeProcess->write((input + "\n").toUtf8());
}

// Yardımcı Slotlar
void MainWindow::undoAction() { editor->undo(); }
void MainWindow::redoAction() { editor->redo(); }
void MainWindow::clearTerminal() {
  output->clear();
  errorOutput->clear();
}

void MainWindow::goToLine() {
  bool ok;
  int line = QInputDialog::getInt(this, "Satıra Git", "Satır Numarası:", 1, 1,
                                  editor->blockCount(), 1, &ok);
  if (ok) {
    QTextBlock block = editor->document()->findBlockByLineNumber(line - 1);
    QTextCursor cursor(block);
    editor->setTextCursor(cursor);
    editor->setFocus();
  }
}

void MainWindow::replaceWord() {
  QString findText = searchEdit->text();
  QString replaceText = replaceEdit->text();
  if (findText.isEmpty())
    return;

  if (editor->textCursor().selectedText() == findText) {
    editor->textCursor().insertText(replaceText);
  }
  editor->find(findText);
}

void MainWindow::replaceAll() {
  QString findText = searchEdit->text();
  QString replaceText = replaceEdit->text();
  if (findText.isEmpty())
    return;

  QString content = editor->toPlainText();
  content.replace(findText, replaceText);
  editor->setPlainText(content);
}

void MainWindow::toggleFullScreen() {
  isFullScreen = !isFullScreen;
  if (isFullScreen) {
    showFullScreen();
    mainToolBar->hide();
    menuBar()->hide();
    fileExplorer->parentWidget()->hide(); // Side dock gizle
    rightHelperPanel->hide();
    output->parentWidget()->parentWidget()->hide(); // Terminal dock gizle
  } else {
    showNormal();
    mainToolBar->show();
    menuBar()->show();
    fileExplorer->parentWidget()->show();
    rightHelperPanel->show();
    output->parentWidget()->parentWidget()->show();
  }
}

void MainWindow::autoSave() {
  if (!editor->document()->isModified())
    return;
  saveFile();
  statusText->setText("Otomatik kaydedildi");
  QTimer::singleShot(3000, [this]() { updateStatusBar(); });
}

void MainWindow::updateRecentFileActions() {
  QSettings settings("Serhat", "CompilerPro");
  QStringList files = settings.value("recentFileList").toStringList();

  // Geçersiz dosyaları temizle
  files.removeAll("");

  int numRecentFiles = qMin(files.size(), (int)5);
  for (int i = 0; i < numRecentFiles; ++i) {
    QString text = tr("&%1 %2").arg(i + 1).arg(QFileInfo(files[i]).fileName());
    recentFileActions[i]->setText(text);
    recentFileActions[i]->setData(files[i]);
    recentFileActions[i]->setVisible(true);
  }
  for (int j = numRecentFiles; j < 5; ++j)
    recentFileActions[j]->setVisible(false);
}

void MainWindow::updateRecentFileActions(QString fileName) {
  QSettings settings("Serhat", "CompilerPro");
  QStringList files = settings.value("recentFileList").toStringList();
  files.removeAll(fileName);
  files.prepend(fileName);
  while (files.size() > 5)
    files.removeLast();

  settings.setValue("recentFileList", files);
  updateRecentFileActions();
}

void MainWindow::openRecentFile() {
  QAction *action = qobject_cast<QAction *>(sender());
  if (action) {
    QString fileName = action->data().toString();
    QFile file(fileName);
    if (file.open(QFile::ReadOnly | QFile::Text)) {
      QString content = file.readAll();
      editor->setPlainText(content);
      currentFile = fileName;
      updateRecentFileActions(fileName);
      setWindowTitle(QFileInfo(fileName).fileName() + " - Serhat Compiler Pro");
      updateStatusBar();
      file.close();
    }
  }
}

void MainWindow::insertSnippet(QString type) {
  QTextCursor cursor = editor->textCursor();
  if (type == "ana_fonksiyon") {
    cursor.insertText("ana_fonksiyon basla\n\t\nbitir");
  } else if (type == "eger") {
    cursor.insertText("eger (kosul) basla\n\t\nbitir degilse basla\n\t\nbitir");
  } else if (type == "dongu") {
    cursor.insertText("dongu (tamsayi i=0; i<10; i++) basla\n\t\nbitir");
  } else if (type == "yazdir") {
    cursor.insertText("yazdir \"\" satir_sonu");
  }
  editor->setTextCursor(cursor);
  editor->setFocus();
}

void MainWindow::updateWindowTitle() {
    if (currentFile.isEmpty()) {
        setWindowTitle("Yeni Belge - Serhat Compiler Pro");
    } else {
        setWindowTitle(QFileInfo(currentFile).fileName() + " - Serhat Compiler Pro");
    }
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event) {
  if (obj == output && event->type() == QEvent::KeyPress) {
    QKeyEvent *keyEvent = static_cast<QKeyEvent *>(event);
    if (!(keyEvent->modifiers() & (Qt::ControlModifier | Qt::AltModifier))) {
      terminalInput->setFocus();
      // Yönlendirme yaparken her tuşu (Enter dahil) gönder
      QApplication::sendEvent(terminalInput, event);
      return true;
    }
  }
  return QMainWindow::eventFilter(obj, event);
}
