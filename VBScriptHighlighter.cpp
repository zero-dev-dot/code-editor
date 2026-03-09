#include "VBScriptHighlighter.h"

VBScriptHighlighter::VBScriptHighlighter(QTextDocument *parent) : QSyntaxHighlighter(parent) {
    HighlightingRule rule;
    
    // Keywords (VSCode blue)
    keywordFormat.setForeground(QColor("#569CD6"));
    keywordFormat.setFontWeight(QFont::Bold);
    QStringList keywordPatterns = {
        "\\bDim\\b", "\\bIf\\b", "\\bThen\\b", "\\bElse\\b", "\\bElseIf\\b", "\\bEnd\\b",
        "\\bSub\\b", "\\bFunction\\b", "\\bFor\\b", "\\bNext\\b", "\\bWhile\\b", "\\bWend\\b",
        "\\bDo\\b", "\\bLoop\\b", "\\bUntil\\b", "\\bSelect\\b", "\\bCase\\b", "\\bCall\\b",
        "\\bSet\\b", "\\bLet\\b", "\\bConst\\b", "\\bPrivate\\b", "\\bPublic\\b", "\\bExit\\b",
        "\\bAnd\\b", "\\bOr\\b", "\\bNot\\b", "\\bTrue\\b", "\\bFalse\\b", "\\bNothing\\b",
        "\\bEmpty\\b", "\\bNull\\b", "\\bIs\\b", "\\bMod\\b", "\\bNew\\b", "\\bClass\\b",
        "\\bWith\\b", "\\bRedim\\b", "\\bPreserve\\b", "\\bErase\\b", "\\bOn\\b", "\\bError\\b",
        "\\bResume\\b", "\\bGoTo\\b", "\\bOption\\b", "\\bExplicit\\b", "\\bTo\\b", "\\bStep\\b",
        "\\bAs\\b", "\\bInteger\\b", "\\bDouble\\b", "\\bDate\\b", "\\bDateTime\\b", "\\bString\\b",
        "\\bArray\\b", "\\bDataSet\\b"
    };
    
    for (const QString &pattern : keywordPatterns) {
        rule.pattern = QRegularExpression(pattern, QRegularExpression::CaseInsensitiveOption);
        rule.format = keywordFormat;
        highlightingRules.append(rule);
    }
    
    // Functions (VSCode yellow)
    functionFormat.setForeground(QColor("#DCDCAA"));
    rule.pattern = QRegularExpression("\\b[A-Za-z0-9_]+(?=\\()");
    rule.format = functionFormat;
    highlightingRules.append(rule);
    
    // Strings (VSCode orange)
    stringFormat.setForeground(QColor("#CE9178"));
    rule.pattern = QRegularExpression("\".*\"");
    rule.format = stringFormat;
    highlightingRules.append(rule);
    
    // Comments (VSCode green)
    commentFormat.setForeground(QColor("#6A9955"));
    commentFormat.setFontItalic(true);
    rule.pattern = QRegularExpression("'[^\n]*");
    rule.format = commentFormat;
    highlightingRules.append(rule);
}

void VBScriptHighlighter::highlightBlock(const QString &text) {
    for (const HighlightingRule &rule : highlightingRules) {
        QRegularExpressionMatchIterator matchIterator = rule.pattern.globalMatch(text);
        while (matchIterator.hasNext()) {
            QRegularExpressionMatch match = matchIterator.next();
            setFormat(match.capturedStart(), match.capturedLength(), rule.format);
        }
    }
}
