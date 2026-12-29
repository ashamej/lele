#include "lyricparser.h"

#include <QRegularExpression>
#include <QStringList>
#include <algorithm>

QVector<LyricLine> parseLrc(const QString &text)
{
    QVector<LyricLine> lines;

    static const QRegularExpression stampRe(
        QStringLiteral("\\[(\\d{1,2}):(\\d{1,2})(?:[.:](\\d{1,3}))?\\]"));
    static const QRegularExpression offsetRe(QStringLiteral("\\[offset:([+-]?\\d+)\\]"),
                                             QRegularExpression::CaseInsensitiveOption);

    int offsetMs = 0;
    const QRegularExpressionMatch offsetMatch = offsetRe.match(text);
    if (offsetMatch.hasMatch())
        offsetMs = offsetMatch.captured(1).toInt();

    const QStringList rawLines = text.split(QRegularExpression(QStringLiteral("\r?\n")));
    for (const QString &raw : rawLines) {
        QRegularExpressionMatchIterator it = stampRe.globalMatch(raw);
        QVector<int> stamps;
        while (it.hasNext()) {
            const QRegularExpressionMatch match = it.next();
            const int minutes = match.captured(1).toInt();
            const int seconds = match.captured(2).toInt();
            QString fraction = match.captured(3);
            int fractionMs = 0;
            if (!fraction.isEmpty()) {
                while (fraction.size() < 3)
                    fraction.append(QLatin1Char('0'));
                fractionMs = fraction.left(3).toInt();
            }
            stamps.append(minutes * 60000 + seconds * 1000 + fractionMs + offsetMs);
        }
        if (stamps.isEmpty())
            continue;

        QString content = raw;
        content.remove(stampRe);
        content = content.trimmed();
        if (content.isEmpty())
            continue;

        for (int timeMs : stamps) {
            LyricLine line;
            line.timeMs = std::max(0, timeMs);
            line.text = content;
            lines.append(line);
        }
    }

    std::sort(lines.begin(), lines.end(), [](const LyricLine &a, const LyricLine &b) {
        return a.timeMs < b.timeMs;
    });
    return lines;
}
