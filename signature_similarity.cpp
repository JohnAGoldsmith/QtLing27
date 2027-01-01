// The similarity of strings and of signatures. See signature_similarity.h.
// notes/signature-similarity/similarity.py does the same by trying every alignment.

#include "signature_similarity.h"

#include <QHash>
#include <functional>
#include <limits>

namespace {

using Costs = QList<QList<qint64>>;

QString with_boundaries(const QString& affix)
{
    return "#" + (affix == "NULL" ? QString() : affix) + "#";
}

QHash<QStringView, int> substrings(const QString& s, int& total)
{
    QHash<QStringView, int> counts;
    total = 0;
    for (int length = 1; length <= s.size(); length++) {
        for (int i = 0; i + length <= s.size(); i++) {
            if (length == 1 && s[i] == '#') { continue; }
            counts[QStringView(s).mid(i, length)]++;
            total++;
        }
    }
    return counts;
}

// The Hungarian algorithm, which finds the assignment of rows to columns with the smallest total cost.
// Row and column 0 are auxiliary. At the end, cost[i][j] - u[i] - v[j] is never negative,
// and is 0 for the pairs that were chosen.
QList<int> best_assignment(const Costs& cost, QList<qint64>& u, QList<qint64>& v)
{
    const int n = cost.size();
    const qint64 INFINITE = std::numeric_limits<qint64>::max() / 4;
    u = QList<qint64>(n + 1, 0);
    v = QList<qint64>(n + 1, 0);
    QList<int> row_of(n + 1, 0);
    for (int row = 1; row <= n; row++) {
        QList<qint64> least(n + 1, INFINITE);
        QList<int> previous(n + 1, 0);
        QList<bool> used(n + 1, false);
        int column = 0;
        row_of[0] = row;
        do {
            used[column] = true;
            const int i = row_of[column];
            qint64 delta = INFINITE;
            int next = 0;
            for (int j = 1; j <= n; j++) {
                if (used[j]) { continue; }
                const qint64 reduced = cost[i - 1][j - 1] - u[i] - v[j];
                if (reduced < least[j]) { least[j] = reduced; previous[j] = column; }
                if (least[j] < delta) { delta = least[j]; next = j; }
            }
            for (int j = 0; j <= n; j++) {
                if (used[j]) { u[row_of[j]] += delta; v[j] -= delta; }
                else         { least[j] -= delta; }
            }
            column = next;
        } while (row_of[column] != 0);
        while (column != 0) {
            row_of[column] = row_of[previous[column]];
            column = previous[column];
        }
    }
    QList<int> partner(n);
    for (int j = 1; j <= n; j++) { partner[row_of[j] - 1] = j - 1; }
    return partner;
}

// Another assignment is as good if some rows can exchange their columns in a circle at no cost.
bool is_unique(const Costs& cost, const QList<qint64>& u, const QList<qint64>& v, const QList<int>& partner)
{
    const int n = cost.size();
    QList<int> state(n, 0);             // 1: on the present path; 2: finished
    std::function<bool(int)> in_circle = [&](int i) {
        state[i] = 1;
        for (int k = 0; k < n; k++) {
            const int j = partner[k];
            if (k == i || cost[i][j] - u[i + 1] - v[j + 1] > 0) { continue; }
            if (state[k] == 1 || (state[k] == 0 && in_circle(k))) { return true; }
        }
        state[i] = 2;
        return false;
    };
    for (int i = 0; i < n; i++) { if (state[i] == 0 && in_circle(i)) { return false; } }
    return true;
}

} // namespace

StringSimilarity string_similarity(const QString& s, const QString& t)
{
    const QString a = with_boundaries(s);
    const QString b = with_boundaries(t);
    int total_a, total_b;
    const QHash<QStringView, int> in_a = substrings(a, total_a);
    const QHash<QStringView, int> in_b = substrings(b, total_b);
    StringSimilarity result;
    for (auto it = in_a.begin(); it != in_a.end(); ++it) { result.shared += qMin(it.value(), in_b.value(it.key())); }
    result.larger = qMax(total_a, total_b);
    return result;
}

SignatureSimilarity signature_similarity(const QStringList& affixes_1, const QStringList& affixes_2)
{
    SignatureSimilarity result;
    const int n = affixes_1.size();
    if (n == 0 || affixes_2.size() != n) { return result; }
    for (const QString& s : affixes_1) {
        QList<StringSimilarity> row;
        for (const QString& t : affixes_2) { row << string_similarity(s, t); }
        result.table << row;
    }
    // Dinkelbach's method for the greatest fraction. Given the best fraction so far, p/q, an alignment is better
    // if its sum of (q * shared - p * larger) is above 0. We look for the alignment with the greatest sum,
    // and continue from there until none is above 0. With whole numbers the result is exact.
    while (true) {
        const qint64 p = result.shared, q = result.larger;
        Costs cost;
        for (const QList<StringSimilarity>& row : std::as_const(result.table)) {
            QList<qint64> cost_row;
            for (const StringSimilarity& pair : row) { cost_row << p * pair.larger - q * pair.shared; }
            cost << cost_row;
        }
        QList<qint64> u, v;
        result.partner = best_assignment(cost, u, v);
        qint64 shared = 0, larger = 0;
        for (int i = 0; i < n; i++) {
            shared += result.table[i][result.partner[i]].shared;
            larger += result.table[i][result.partner[i]].larger;
        }
        const bool better = q * shared > p * larger;
        result.shared = shared;
        result.larger = larger;
        if (!better) {
            result.unique = is_unique(cost, u, v, result.partner);
            return result;
        }
    }
}
