#ifndef SIGNATURE_SIMILARITY_H
#define SIGNATURE_SIMILARITY_H

#include <QList>
#include <QString>
#include <QStringList>

// The comparison of two strings. # is added to both ends of each. All the substrings of one are compared with
// all those of the other, each as often as it occurs, except # by itself.
struct StringSimilarity
{
    int                     shared = 0;         // the number of substrings in common
    int                     larger = 1;         // the number of substrings of the string that has more of them
    double                  value() const       { return double(shared) / larger; }     // from 0 to 1
};
StringSimilarity string_similarity(const QString& s, const QString& t);

// The comparison of two signatures with the same number of affixes, which are aligned one to one.
// The similarity is the sum of "shared" over the aligned pairs, divided by the sum of "larger";
// so a pair of long affixes counts for more than a pair of short ones.
// The alignment is the one for which this fraction is greatest.
struct SignatureSimilarity
{
    int                     shared = 0;
    int                     larger = 1;
    double                  value() const       { return double(shared) / larger; }
    QList<QList<StringSimilarity>> table;       // table[i][j]: affix i of the first, affix j of the second
    QList<int>              partner;            // affix i of the first is aligned with affix partner[i] of the second
    bool                    unique = true;      // false if another alignment gives the same fraction
};
SignatureSimilarity signature_similarity(const QStringList& affixes_1, const QStringList& affixes_2);

#endif // SIGNATURE_SIMILARITY_H
