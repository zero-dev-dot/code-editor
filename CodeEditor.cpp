#include "CodeEditor.h"
#include <QPainter>
#include <QTextBlock>
#include <QMouseEvent>
#include <QAbstractItemView>
#include <QScrollBar>
#include <QStringListModel>
#include <QToolTip>
#include <QHelpEvent>
#include <QPropertyAnimation>

CodeEditor::CodeEditor(QWidget *parent) : QPlainTextEdit(parent), c(nullptr), hoverLine(-1), isHoveringLineArea(false), foldButtonOpacity(0.0) {
    lineNumberArea = new LineNumberArea(this);
    lineNumberArea->setMouseTracking(true);
    
    fadeAnimation = new QPropertyAnimation();
    fadeAnimation->setTargetObject(this);
    fadeAnimation->setPropertyName("foldButtonOpacity");
    fadeAnimation->setDuration(500);
    fadeAnimation->setEasingCurve(QEasingCurve::InOutQuad);
    
    currentLineColor = QColor("#264F78");
    errorLineColor = QColor(255, 200, 200);
    
    QFont font("Courier", 10);
    font.setStyleHint(QFont::Courier, QFont::PreferAntialias);
    setFont(font);
    
    // VSCode dark theme
    QPalette palette;
    palette.setColor(QPalette::Base, QColor("#1E1E1E"));
    palette.setColor(QPalette::Text, QColor("#D4D4D4"));
    setPalette(palette);
    
    connect(this, &CodeEditor::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
    connect(this, &CodeEditor::updateRequest, this, &CodeEditor::updateLineNumberArea);
    connect(this, &CodeEditor::cursorPositionChanged, this, &CodeEditor::highlightCurrentLine);
    connect(this, &CodeEditor::textChanged, this, &CodeEditor::checkSyntax);
    
    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
}

int CodeEditor::lineNumberAreaWidth() {
    int digits = 1;
    int max = qMax(1, blockCount());
    while (max >= 10) {
        max /= 10;
        ++digits;
    }
    return 40 + fontMetrics().width(QLatin1Char('9')) * digits;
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
    QRect cr = contentsRect();
    lineNumberArea->setGeometry(QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

void CodeEditor::highlightCurrentLine() {
    QList<QTextEdit::ExtraSelection> extraSelections;
    if (!isReadOnly()) {
        QTextEdit::ExtraSelection selection;
        selection.format.setBackground(currentLineColor);
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);
        selection.cursor = textCursor();
        selection.cursor.clearSelection();
        extraSelections.append(selection);
    }
    
    // Add error highlights with red underline
    for (auto it = errorMessages.constBegin(); it != errorMessages.constEnd(); ++it) {
        QTextEdit::ExtraSelection errorSel;
        errorSel.format.setUnderlineColor(Qt::red);
        errorSel.format.setUnderlineStyle(QTextCharFormat::WaveUnderline);
        errorSel.format.setProperty(QTextFormat::FullWidthSelection, true);
        errorSel.cursor = QTextCursor(document()->findBlockByNumber(it.key() - 1));
        errorSel.cursor.clearSelection();
        extraSelections.append(errorSel);
    }
    
    setExtraSelections(extraSelections);
}

void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent *event) {
    QPainter painter(lineNumberArea);
    painter.fillRect(event->rect(), QColor("#252526"));
    
    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());
    
    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            int lineNum = blockNumber + 1;
            
            // Draw line number
            painter.setPen(QColor("#858585"));
            painter.drawText(10, top, lineNumberArea->width() - 40, fontMetrics().height(),
                           Qt::AlignRight, QString::number(lineNum));
            
            // Draw breakpoint
            if (breakpoints.contains(lineNum)) {
                painter.setBrush(QColor("#E51400"));
                painter.setPen(Qt::NoPen);
                painter.drawEllipse(lineNumberArea->width() - 26, top + 2, 10, 10);
            }
            
            // Draw fold indicator (show all when hovering line area, or always show if folded)
            QString text = block.text().trimmed();
            if (text.contains(QRegExp("^(Sub|Function|If|For|While|Do|Select|Class)", Qt::CaseInsensitive))) {
                if (isHoveringLineArea || isFolded(lineNum)) {
                    painter.setRenderHint(QPainter::Antialiasing);
                    painter.setPen(Qt::NoPen);
                    
                    // Apply opacity for fade effect
                    qreal opacity = isFolded(lineNum) ? 1.0 : foldButtonOpacity;
                    QColor arrowColor = QColor("#C5C5C5");
                    arrowColor.setAlphaF(opacity);
                    painter.setBrush(arrowColor);
                    
                    int centerX = lineNumberArea->width() - 8;
                    int centerY = top + 7;
                    
                    if (isFolded(lineNum)) {
                        // Draw right arrow (collapsed)
                        QPolygon arrow;
                        arrow << QPoint(centerX - 2, centerY - 3)
                              << QPoint(centerX + 3, centerY)
                              << QPoint(centerX - 2, centerY + 3);
                        painter.drawPolygon(arrow);
                    } else {
                        // Draw down arrow (expanded)
                        QPolygon arrow;
                        arrow << QPoint(centerX - 3, centerY - 2)
                              << QPoint(centerX, centerY + 3)
                              << QPoint(centerX + 3, centerY - 2);
                        painter.drawPolygon(arrow);
                    }
                }
            }
        }
        
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

void CodeEditor::toggleBreakpoint(int line) {
    if (breakpoints.contains(line))
        breakpoints.remove(line);
    else
        breakpoints.insert(line);
    lineNumberArea->update();
}

bool CodeEditor::hasBreakpoint(int line) const {
    return breakpoints.contains(line);
}

void CodeEditor::toggleFold(int line) {
    QTextBlock block = document()->findBlockByNumber(line - 1);
    if (!block.isValid()) return;
    
    QString text = block.text().trimmed();
    if (!text.contains(QRegExp("^(Sub|Function|If|For|While|Do|Select|Class)", Qt::CaseInsensitive)))
        return;
    
    if (foldedBlocks.contains(line)) {
        foldedBlocks.remove(line);
        // Unfold: show blocks
        QTextBlock b = block.next();
        int indent = text.length() - text.trimmed().length();
        while (b.isValid()) {
            QString bText = b.text();
            int bIndent = bText.length() - bText.trimmed().length();
            if (bText.trimmed().startsWith("End", Qt::CaseInsensitive) && bIndent <= indent)
                break;
            b.setVisible(true);
            b = b.next();
        }
    } else {
        foldedBlocks.insert(line);
        // Fold: hide blocks
        QTextBlock b = block.next();
        int indent = text.length() - text.trimmed().length();
        while (b.isValid()) {
            QString bText = b.text();
            int bIndent = bText.length() - bText.trimmed().length();
            if (bText.trimmed().startsWith("End", Qt::CaseInsensitive) && bIndent <= indent)
                break;
            b.setVisible(false);
            b = b.next();
        }
    }
    
    document()->markContentsDirty(block.position(), document()->characterCount());
    viewport()->update();
    lineNumberArea->update();
}

bool CodeEditor::isFolded(int line) const {
    return foldedBlocks.contains(line);
}

void LineNumberArea::mousePressEvent(QMouseEvent *event) {
    QTextBlock block = codeEditor->firstVisibleBlock();
    int top = qRound(codeEditor->blockBoundingGeometry(block).translated(codeEditor->contentOffset()).top());
    int blockNumber = block.blockNumber();
    
    while (block.isValid()) {
        int bottom = top + qRound(codeEditor->blockBoundingRect(block).height());
        if (event->pos().y() >= top && event->pos().y() <= bottom) {
            int lineNum = blockNumber + 1;
            if (event->pos().x() > codeEditor->lineNumberAreaWidth() - 14) {
                codeEditor->toggleFold(lineNum);
            } else if (event->pos().x() > codeEditor->lineNumberAreaWidth() - 27) {
                codeEditor->toggleBreakpoint(lineNum);
            }
            break;
        }
        block = block.next();
        top = bottom;
        ++blockNumber;
    }
}

void LineNumberArea::mouseMoveEvent(QMouseEvent *event) {
    Q_UNUSED(event);
    if (!codeEditor->isHoveringLineArea) {
        codeEditor->fadeAnimation->setStartValue(0.0);
        codeEditor->fadeAnimation->setEndValue(1.0);
        codeEditor->fadeAnimation->start();
    }
    codeEditor->isHoveringLineArea = true;
}

void LineNumberArea::leaveEvent(QEvent *event) {
    Q_UNUSED(event);
    codeEditor->fadeAnimation->setStartValue(codeEditor->foldButtonOpacity);
    codeEditor->fadeAnimation->setEndValue(0.0);
    codeEditor->fadeAnimation->start();
    codeEditor->isHoveringLineArea = false;
}

void CodeEditor::setCompleter(QCompleter *completer) {
    if (c)
        c->disconnect(this);
    c = completer;
    if (!c)
        return;
    
    // Store base words
    QAbstractItemModel *model = c->model();
    if (QStringListModel *listModel = qobject_cast<QStringListModel*>(model)) {
        baseWords = listModel->stringList();
    }
    
    c->setWidget(this);
    c->setCompletionMode(QCompleter::PopupCompletion);
    c->setCaseSensitivity(Qt::CaseInsensitive);
    connect(c, QOverload<const QString &>::of(&QCompleter::activated), this, &CodeEditor::insertCompletion);
}

QCompleter *CodeEditor::completer() const {
    return c;
}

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

void CodeEditor::focusInEvent(QFocusEvent *e) {
    if (c)
        c->setWidget(this);
    QPlainTextEdit::focusInEvent(e);
}

void CodeEditor::keyPressEvent(QKeyEvent *e) {
    // Ctrl+' to toggle comment
    if (e->modifiers() == Qt::ControlModifier && e->key() == Qt::Key_Apostrophe) {
        QTextCursor cursor = textCursor();
        cursor.movePosition(QTextCursor::StartOfLine);
        cursor.movePosition(QTextCursor::EndOfLine, QTextCursor::KeepAnchor);
        QString line = cursor.selectedText();
        if (line.trimmed().startsWith("'")) {
            cursor.insertText(line.mid(line.indexOf("'") + 1));
        } else {
            cursor.movePosition(QTextCursor::StartOfLine);
            cursor.insertText("'");
        }
        return;
    }
    
    // Auto-convert keywords to CamelCase on space
    if (e->key() == Qt::Key_Space) {
        QTextCursor cursor = textCursor();
        cursor.select(QTextCursor::WordUnderCursor);
        QString word = cursor.selectedText().toLower();
        
        QMap<QString, QString> keywords = {
            {"dim", "Dim"}, {"as", "As"}, {"if", "If"}, {"then", "Then"}, {"else", "Else"}, {"elseif", "ElseIf"},
            {"end", "End"}, {"sub", "Sub"}, {"function", "Function"}, {"for", "For"}, {"next", "Next"},
            {"while", "While"}, {"wend", "Wend"}, {"do", "Do"}, {"loop", "Loop"}, {"until", "Until"},
            {"select", "Select"}, {"case", "Case"}, {"integer", "Integer"}, {"double", "Double"},
            {"date", "Date"}, {"datetime", "DateTime"}, {"string", "String"}, {"array", "Array"},
            {"dataset", "DataSet"}, {"true", "True"}, {"false", "False"}, {"nothing", "Nothing"}
        };
        
        if (keywords.contains(word)) {
            cursor.insertText(keywords[word]);
        }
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

    bool isShortcut = (e->modifiers().testFlag(Qt::ControlModifier) && e->key() == Qt::Key_Space);
    if (!c || !isShortcut)
        QPlainTextEdit::keyPressEvent(e);
    
    // Update on Enter
    if (e->key() == Qt::Key_Return || e->key() == Qt::Key_Enter) {
        errorMessages.clear();
        highlightCurrentLine();
        viewport()->update();
        // Expand block if cursor is inside collapsed block
        int currentLine = textCursor().blockNumber() + 1;
        for (int foldedLine : foldedBlocks) {
            QTextBlock foldBlock = document()->findBlockByNumber(foldedLine - 1);
            QTextBlock b = foldBlock.next();
            QString text = foldBlock.text().trimmed();
            int indent = foldBlock.text().length() - text.length();
            
            while (b.isValid()) {
                QString bText = b.text();
                int bIndent = bText.length() - bText.trimmed().length();
                if (bText.trimmed().startsWith("End", Qt::CaseInsensitive) && bIndent <= indent)
                    break;
                if (b.blockNumber() + 1 == currentLine) {
                    toggleFold(foldedLine);
                    goto done;
                }
                b = b.next();
            }
        }
        done:
        updateCompleterModel();
        checkDuplicates();
    }

    const bool ctrlOrShift = e->modifiers().testFlag(Qt::ControlModifier) || e->modifiers().testFlag(Qt::ShiftModifier);
    if (!c || (ctrlOrShift && e->text().isEmpty()))
        return;

    bool hasModifier = (e->modifiers() != Qt::NoModifier) && !ctrlOrShift;
    QString completionPrefix = textUnderCursor();

    if (!isShortcut && (hasModifier || e->text().isEmpty() || completionPrefix.length() < 2)) {
        c->popup()->hide();
        return;
    }

    if (completionPrefix != c->completionPrefix()) {
        c->setCompletionPrefix(completionPrefix);
        c->popup()->setCurrentIndex(c->completionModel()->index(0, 0));
    }
    QRect cr = cursorRect();
    cr.setWidth(c->popup()->sizeHintForColumn(0) + c->popup()->verticalScrollBar()->sizeHint().width());
    c->complete(cr);
}

void CodeEditor::checkDuplicates() {
    errorMessages.clear();
    
    QString text = toPlainText();
    QStringList lines = text.split('\n');
    
    QRegularExpression varRx("\\bDim\\s+([a-zA-Z_][a-zA-Z0-9_,\\s]*)", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression funcRx("\\bFunction\\s+([a-zA-Z_][a-zA-Z0-9_]*)\\s*\\(", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression subRx("\\bSub\\s+([a-zA-Z_][a-zA-Z0-9_]*)\\s*\\(", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression endRx("\\bEnd\\s+(Function|Sub)\\b", QRegularExpression::CaseInsensitiveOption);
    
    QMap<QString, int> globalDecl;
    QMap<QString, int> localDecl;
    bool inScope = false;
    
    for (int i = 0; i < lines.size(); ++i) {
        QString line = lines[i];
        int lineNum = i + 1;
        
        // Check scope boundaries
        if (funcRx.match(line).hasMatch() || subRx.match(line).hasMatch()) {
            inScope = true;
            localDecl.clear();
        }
        if (endRx.match(line).hasMatch()) {
            inScope = false;
            localDecl.clear();
        }
        
        QMap<QString, int> &currentScope = inScope ? localDecl : globalDecl;
        
        // Check variables
        QRegularExpressionMatch match = varRx.match(line);
        if (match.hasMatch()) {
            QStringList vars = match.captured(1).split(",");
            for (QString var : vars) {
                var = var.trimmed().toLower();
                if (!var.isEmpty()) {
                    if (currentScope.contains(var)) {
                        errorMessages[lineNum] = "Duplicate: " + var;
                    } else {
                        currentScope[var] = lineNum;
                    }
                }
            }
        }
        
        // Check functions (global only)
        if (!inScope) {
            match = funcRx.match(line);
            if (match.hasMatch()) {
                QString name = match.captured(1).trimmed().toLower();
                if (globalDecl.contains(name)) {
                    errorMessages[lineNum] = "Duplicate: " + name;
                } else {
                    globalDecl[name] = lineNum;
                }
            }
            
            match = subRx.match(line);
            if (match.hasMatch()) {
                QString name = match.captured(1).trimmed().toLower();
                if (globalDecl.contains(name)) {
                    errorMessages[lineNum] = "Duplicate: " + name;
                } else {
                    globalDecl[name] = lineNum;
                }
            }
        }
    }
    
    highlightCurrentLine();
    lineNumberArea->update();
}

void CodeEditor::updateCompleterModel() {
    if (!c) return;
    
    QStringList words = baseWords;
    QRegularExpression varRx("\\bDim\\s+([a-zA-Z_][a-zA-Z0-9_,\\s]*)", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression funcRx("\\bFunction\\s+([a-zA-Z_][a-zA-Z0-9_]*)\\s*\\(", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression subRx("\\bSub\\s+([a-zA-Z_][a-zA-Z0-9_]*)\\s*\\(", QRegularExpression::CaseInsensitiveOption);
    
    QString text = toPlainText();
    
    // Extract variables
    QRegularExpressionMatchIterator i = varRx.globalMatch(text);
    while (i.hasNext()) {
        QRegularExpressionMatch match = i.next();
        QStringList vars = match.captured(1).split(",");
        for (QString var : vars) {
            var = var.trimmed();
            if (!var.isEmpty() && !words.contains(var, Qt::CaseInsensitive))
                words << var;
        }
    }
    
    // Extract functions
    i = funcRx.globalMatch(text);
    while (i.hasNext()) {
        QRegularExpressionMatch match = i.next();
        QString func = match.captured(1).trimmed();
        if (!func.isEmpty() && !words.contains(func, Qt::CaseInsensitive))
            words << func;
    }
    
    // Extract subs
    i = subRx.globalMatch(text);
    while (i.hasNext()) {
        QRegularExpressionMatch match = i.next();
        QString sub = match.captured(1).trimmed();
        if (!sub.isEmpty() && !words.contains(sub, Qt::CaseInsensitive))
            words << sub;
    }
    
    QStringListModel *model = qobject_cast<QStringListModel*>(c->model());
    if (model) {
        model->setStringList(words);
    }
}

bool CodeEditor::event(QEvent *event) {
    if (event->type() == QEvent::ToolTip) {
        QHelpEvent *helpEvent = static_cast<QHelpEvent*>(event);
        QTextCursor cursor = cursorForPosition(helpEvent->pos());
        int lineNum = cursor.blockNumber() + 1;
        
        // Show error message
        if (errorMessages.contains(lineNum)) {
            QToolTip::showText(helpEvent->globalPos(), errorMessages[lineNum]);
            return true;
        }
        
        // Show folded code
        if (foldedBlocks.contains(lineNum)) {
            QTextBlock block = document()->findBlockByNumber(lineNum - 1);
            QString text = block.text();
            QTextBlock b = block.next();
            QString tooltip = text + "\n";
            int indent = text.length() - text.trimmed().length();
            int count = 0;
            
            while (b.isValid() && count < 10) {
                QString bText = b.text();
                int bIndent = bText.length() - bText.trimmed().length();
                if (!b.isVisible()) {
                    tooltip += bText + "\n";
                    count++;
                }
                if (bText.trimmed().startsWith("End", Qt::CaseInsensitive) && bIndent <= indent) {
                    if (b.isVisible())
                        tooltip += bText;
                    break;
                }
                b = b.next();
            }
            
            if (count == 10)
                tooltip += "...";
            
            QToolTip::showText(helpEvent->globalPos(), tooltip);
        } else {
            QToolTip::hideText();
        }
        return true;
    }
    return QPlainTextEdit::event(event);
}

void CodeEditor::paintEvent(QPaintEvent *e) {
    QPlainTextEdit::paintEvent(e);
    
    QPainter painter(viewport());
    
    // Draw block lines
    painter.setPen(QPen(QColor("#404040"), 1));
    QTextBlock block = firstVisibleBlock();
    int blockNumber = block.blockNumber();
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    int bottom = top + qRound(blockBoundingRect(block).height());
    
    while (block.isValid() && top <= e->rect().bottom()) {
        if (block.isVisible() && bottom >= e->rect().top()) {
            QString text = block.text();
            int indent = text.length() - text.trimmed().length();
            int tabWidth = fontMetrics().width(" ") * 4;
            
            // Draw vertical lines for each indent level
            int spaceWidth = fontMetrics().width(" ");
            for (int i = 0; i < indent / 4; ++i) {
                int x = i * tabWidth + spaceWidth / 2;
                painter.drawLine(x, top, x, bottom);
            }
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
    
    // Draw error messages
    painter.setPen(Qt::red);
    block = firstVisibleBlock();
    blockNumber = block.blockNumber();
    top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());
    bottom = top + qRound(blockBoundingRect(block).height());
    
    while (block.isValid() && top <= e->rect().bottom()) {
        if (block.isVisible() && bottom >= e->rect().top()) {
            int lineNum = blockNumber + 1;
            if (errorMessages.contains(lineNum)) {
                QString errorMsg = "  // " + errorMessages[lineNum];
                int x = viewport()->width() - fontMetrics().width(errorMsg) - 10;
                painter.drawText(x, top, viewport()->width(), fontMetrics().height(), 
                               Qt::AlignLeft | Qt::AlignVCenter, errorMsg);
            }
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        ++blockNumber;
    }
}

void CodeEditor::setEditorColors(const QColor &currentLine, const QColor &errorLine) {
    currentLineColor = currentLine;
    errorLineColor = errorLine;
    highlightCurrentLine();
    viewport()->update();
}

void CodeEditor::checkSyntax() {
    errorMessages.clear();
    
    QString text = toPlainText();
    QStringList lines = text.split('\n');
    
    QRegularExpression dimRx("^\\s*Dim\\s+(\\w+)\\s*(?:As\\s+(\\w+)(?:\\s*=.*)?)?\\s*$", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression ifRx("^\\s*If\\b", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression thenRx("\\bThen\\b", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression endIfRx("^\\s*End\\s+If\\b", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression forRx("^\\s*For\\b", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression nextRx("^\\s*Next\\b", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression funcRx("^\\s*Function\\s+\\w+\\s*\\(", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression subRx("^\\s*Sub\\s+\\w+\\s*\\(", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression endFuncRx("^\\s*End\\s+Function\\b", QRegularExpression::CaseInsensitiveOption);
    QRegularExpression endSubRx("^\\s*End\\s+Sub\\b", QRegularExpression::CaseInsensitiveOption);
    
    QStringList validTypes = {"integer", "double", "date", "datetime", "string", "array", "dataset"};
    int ifCount = 0, forCount = 0, funcCount = 0, subCount = 0;
    
    for (int i = 0; i < lines.size(); ++i) {
        QString line = lines[i];
        int lineNum = i + 1;
        
        // Check Dim syntax
        if (line.trimmed().startsWith("Dim", Qt::CaseInsensitive)) {
            QRegularExpressionMatch match = dimRx.match(line);
            if (!match.hasMatch()) {
                errorMessages[lineNum] = "Invalid Dim syntax: use 'Dim name As type'";
            } else if (!match.captured(2).isEmpty()) {
                QString type = match.captured(2).toLower();
                if (!validTypes.contains(type)) {
                    errorMessages[lineNum] = "Invalid type: " + match.captured(2);
                }
            }
        }
        
        // Check If without Then
        if (ifRx.match(line).hasMatch() && !thenRx.match(line).hasMatch()) {
            errorMessages[lineNum] = "Missing 'Then'";
        }
        
        // Track block structure
        if (ifRx.match(line).hasMatch()) ifCount++;
        if (endIfRx.match(line).hasMatch()) ifCount--;
        if (forRx.match(line).hasMatch()) forCount++;
        if (nextRx.match(line).hasMatch()) forCount--;
        if (funcRx.match(line).hasMatch()) funcCount++;
        if (endFuncRx.match(line).hasMatch()) funcCount--;
        if (subRx.match(line).hasMatch()) subCount++;
        if (endSubRx.match(line).hasMatch()) subCount--;
        
        // Check for negative counts (End without start)
        if (ifCount < 0) {
            errorMessages[lineNum] = "End If without If";
            ifCount = 0;
        }
        if (forCount < 0) {
            errorMessages[lineNum] = "Next without For";
            forCount = 0;
        }
        if (funcCount < 0) {
            errorMessages[lineNum] = "End Function without Function";
            funcCount = 0;
        }
        if (subCount < 0) {
            errorMessages[lineNum] = "End Sub without Sub";
            subCount = 0;
        }
    }
    
    highlightCurrentLine();
    lineNumberArea->update();
    viewport()->update();
}
