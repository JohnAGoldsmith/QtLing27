#ifndef LETTER_DISTRIBUTION_H
#define LETTER_DISTRIBUTION_H

#include <QChar>
#include <QMap>
#include <QString>

// How often each letter occurs: in the corpus, or at the edge of the stems of one signature.
struct LetterDistribution
{
    QString             name;
    QString             detail;
    QMap<QChar, int>    counts;
    int                 total = 0;

    void                add(QChar letter)               { counts[letter]++; total++; }
    double              share(QChar letter) const       { return total ? double(counts.value(letter)) / total : 0; }
};

#endif // LETTER_DISTRIBUTION_H
