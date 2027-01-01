// A chart of the signatures that contain the most robust signature. See signature_chart.h.

#include "signature_chart.h"

#include <QElapsedTimer>
#include <QLocale>
#include <QObject>
#include <QSet>
#include <QTextStream>
#include <algorithm>
#include <numeric>

namespace {

// All in centimeters.
const double CHARACTER_WIDTH  = 0.19;
const double BOX_MARGIN       = 0.30;
const double LINE_HEIGHT      = 0.36;
const double GAP_BETWEEN_BOXES = 0.25;
const double WIDTH_OF_LINE    = 0.10;       // the room left for a line that passes through a row
const double GAP_BETWEEN_ROWS = 2.5;
const double LARGEST_WIDTH    = 550;        // TeX cannot handle a length over 575 cm

const int    AFFIXES_PER_LINE = 3;

QString escape_for_latex(const QString& text)
{
    QString result;
    for (const QChar c : text) {
        if (c == '\\')                                  { result += "\\textbackslash{}"; }
        else if (c == '~')                              { result += "\\textasciitilde{}"; }
        else if (c == '^')                              { result += "\\textasciicircum{}"; }
        else if (QString("&%$#_{}").contains(c))        { result += '\\'; result += c; }
        else                                            { result += c; }
    }
    return result;
}

QString number(double value) { return QString::number(value, 'f', 3); }

} // namespace

SignatureChart::SignatureChart(QList<ChartSignature> signatures)
{
    std::sort(signatures.begin(), signatures.end(), [](const ChartSignature& a, const ChartSignature& b) {
        if (a.robustness != b.robustness) { return a.robustness > b.robustness; }
        return a.affixes < b.affixes;
    });
    if (signatures.isEmpty()) { return; }
    const QStringList seed = signatures.first().affixes;
    for (const ChartSignature& signature : std::as_const(signatures)) {
        const bool contains_seed = std::all_of(seed.begin(), seed.end(), [&](const QString& affix) {
            return signature.affixes.contains(affix);
        });
        if (contains_seed) { m_signatures.append(signature); }
    }
}

int SignatureChart::count_with_cutoff(int minimum_stems) const
{
    int count = 0;
    for (int i = 0; i < m_signatures.size(); i++) {
        if (i == 0 || m_signatures[i].stems >= minimum_stems) { count++; }
    }
    return count;
}

QStringList SignatureChart::text_of_box(int signature) const
{
    const ChartSignature& sig = m_signatures[signature];
    QStringList lines;
    for (int i = 0; i < sig.affixes.size(); i += AFFIXES_PER_LINE) {
        lines << sig.affixes.mid(i, AFFIXES_PER_LINE).join(' ');
    }
    lines << QLocale(QLocale::English).toString(sig.stems);
    return lines;
}

int SignatureChart::add_node(int signature, int row, double width)
{
    Node node;
    node.signature = signature;
    node.row = row;
    node.width = width;
    m_nodes.push_back(node);
    m_rows[row].push_back(int(m_nodes.size()) - 1);
    return int(m_nodes.size()) - 1;
}

void SignatureChart::build(int minimum_stems)
{
    m_minimum_stems = minimum_stems;
    m_nodes.clear();
    m_rows.clear();
    m_number_of_lines = 0;
    m_arrangements_tried = 0;

    QList<int> kept;
    QList<int> sizes;               // the numbers of affixes that occur; each has a row
    for (int i = 0; i < m_signatures.size(); i++) {
        if (i > 0 && m_signatures[i].stems < minimum_stems) { continue; }
        kept << i;
        if (!sizes.contains(m_signatures[i].affixes.size())) { sizes << m_signatures[i].affixes.size(); }
    }
    std::sort(sizes.begin(), sizes.end());
    m_number_of_boxes = kept.size();
    m_rows.resize(sizes.size());
    m_lines_of_text.assign(sizes.size(), 0);

    QList<QSet<QString>> affix_sets;
    for (int i : std::as_const(kept)) {
        const QStringList text = text_of_box(i);
        int longest = 0;
        for (const QString& line : text) { longest = qMax(longest, int(line.length())); }
        const int row = sizes.indexOf(m_signatures[i].affixes.size());
        add_node(i, row, longest * CHARACTER_WIDTH + BOX_MARGIN);
        m_lines_of_text[row] = qMax(m_lines_of_text[row], int(text.size()));
        affix_sets << QSet<QString>(m_signatures[i].affixes.begin(), m_signatures[i].affixes.end());
    }

    // A line joins two signatures if one contains the other, and no signature in the chart comes between them.
    for (int upper = 0; upper < kept.size(); upper++) {
        QList<int> contained;
        for (int lower = 0; lower < kept.size(); lower++) {
            if (affix_sets[lower].size() < affix_sets[upper].size()
                    && affix_sets[upper].contains(affix_sets[lower])) { contained << lower; }
        }
        for (int lower : std::as_const(contained)) {
            const bool immediate = std::none_of(contained.begin(), contained.end(), [&](int between) {
                return affix_sets[between].size() > affix_sets[lower].size()
                    && affix_sets[between].contains(affix_sets[lower]);
            });
            if (!immediate) { continue; }
            m_number_of_lines++;
            int previous = lower;
            for (int row = m_nodes[lower].row + 1; row <= m_nodes[upper].row; row++) {
                const int next = row == m_nodes[upper].row ? upper : add_node(-1, row, WIDTH_OF_LINE);
                m_nodes[previous].above.push_back(next);
                m_nodes[next].below.push_back(previous);
                previous = next;
            }
        }
    }
    set_places();
    m_first_crossings = m_best_crossings = count_crossings();
    m_arrangements_tried = 1;
    assign_x();
}

void SignatureChart::set_places()
{
    m_place.resize(m_nodes.size());
    for (const std::vector<int>& row : m_rows) {
        for (int i = 0; i < int(row.size()); i++) { m_place[row[i]] = i; }
    }
}

// Two lines between the same two rows cross if their lower ends and their upper ends are in opposite orders.
qint64 SignatureChart::count_crossings(const Rows& rows) const
{
    std::vector<int> place(m_nodes.size());
    for (const std::vector<int>& row : rows) {
        for (int i = 0; i < int(row.size()); i++) { place[row[i]] = i; }
    }
    qint64 crossings = 0;
    for (int r = 0; r + 1 < int(rows.size()); r++) {
        // Fenwick tree: how many of the lines seen so far end at or to the left of each place in the row above
        const int size = int(rows[r + 1].size());
        std::vector<int> tree(size + 1, 0);
        int seen = 0;
        for (int node : rows[r]) {
            for (int upper : m_nodes[node].above) {
                int not_to_the_right = 0;
                for (int i = place[upper] + 1; i > 0; i -= i & -i) { not_to_the_right += tree[i]; }
                crossings += seen - not_to_the_right;
            }
            for (int upper : m_nodes[node].above) {
                for (int i = place[upper] + 1; i <= size; i += i & -i) { tree[i]++; }
                seen++;
            }
        }
    }
    return crossings;
}

// How many crossings disappear if two neighbours in a row change places (negative if there would be more).
int SignatureChart::gain_from_swap(int left, int right) const
{
    int gain = 0;
    auto compare = [&](const std::vector<int>& of_left, const std::vector<int>& of_right) {
        for (int a : of_left) {
            for (int b : of_right) {
                if (m_place[a] > m_place[b])      { gain++; }
                else if (m_place[a] < m_place[b]) { gain--; }
            }
        }
    };
    compare(m_nodes[left].below, m_nodes[right].below);
    compare(m_nodes[left].above, m_nodes[right].above);
    return gain;
}

// Moves each node of a row toward the average place of the nodes it is joined to.
void SignatureChart::order_row_by_neighbours(int row, bool use_row_below)
{
    std::vector<std::pair<double, int>> keyed;
    for (int node : m_rows[row]) {
        const std::vector<int>& neighbours = use_row_below ? m_nodes[node].below : m_nodes[node].above;
        double key = 0;
        if (neighbours.empty()) {       // nothing pulls it: it keeps its relative place
            const int other = use_row_below ? row - 1 : row + 1;
            key = double(m_place[node]) * m_rows[other].size() / m_rows[row].size();
        } else {
            for (int neighbour : neighbours) { key += m_place[neighbour]; }
            key /= neighbours.size();
        }
        keyed.push_back({key, node});
    }
    std::stable_sort(keyed.begin(), keyed.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (int i = 0; i < int(keyed.size()); i++) {
        m_rows[row][i] = keyed[i].second;
        m_place[keyed[i].second] = i;
    }
}

void SignatureChart::keep_if_best(qint64 crossings, Rows& best)
{
    if (crossings < m_best_crossings) {
        m_best_crossings = crossings;
        best = m_rows;
    }
}

// Sweeps up and down the chart until that stops helping. Leaves the best arrangement of these sweeps.
qint64 SignatureChart::improve_by_sweeps(qint64 crossings)
{
    Rows best = m_rows;
    int without_improvement = 0;
    for (int sweep = 0; without_improvement < 4; sweep++) {
        if (sweep % 2 == 0) { for (int r = 1; r < int(m_rows.size()); r++)      { order_row_by_neighbours(r, true); } }
        else                { for (int r = int(m_rows.size()) - 2; r >= 0; r--) { order_row_by_neighbours(r, false); } }
        const qint64 now = count_crossings();
        m_arrangements_tried++;
        if (now < crossings) { crossings = now; best = m_rows; without_improvement = 0; }
        else                 { without_improvement++; }
    }
    m_rows = best;
    set_places();
    return crossings;
}

// Exchanges neighbours wherever that removes crossings, until no exchange does.
qint64 SignatureChart::improve_by_swaps(qint64 crossings)
{
    bool improved = true;
    while (improved) {
        improved = false;
        for (std::vector<int>& row : m_rows) {
            for (int i = 0; i + 1 < int(row.size()); i++) {
                const int gain = gain_from_swap(row[i], row[i + 1]);
                m_arrangements_tried++;
                if (gain <= 0) { continue; }
                std::swap(row[i], row[i + 1]);
                std::swap(m_place[row[i]], m_place[row[i + 1]]);
                crossings -= gain;
                improved = true;
            }
        }
    }
    return crossings;
}

void SignatureChart::search(int rounds, int time_limit)
{
    if (m_nodes.empty()) { return; }
    QElapsedTimer timer;
    timer.start();
    Rows best = m_rows;
    qint64 crossings = improve_by_swaps(improve_by_sweeps(count_crossings()));
    keep_if_best(crossings, best);

    // Then disturb the best arrangement so far, improve the result, and keep it only if it has fewer crossings.
    std::mt19937 random(27);            // a fixed seed, so that the same signatures give the same chart if time does not run out
    for (int round = 0; round < rounds && m_best_crossings > 0 && timer.elapsed() < time_limit; round++) {
        m_rows = best;
        const int moves = 1 + int(random() % (1 + m_nodes.size() / 10));
        for (int move = 0; move < moves; move++) {
            std::vector<int>& row = m_rows[random() % m_rows.size()];
            const int from = int(random() % row.size()), to = int(random() % row.size());
            const int node = row[from];
            row.erase(row.begin() + from);
            row.insert(row.begin() + to, node);
        }
        set_places();
        crossings = count_crossings();
        m_arrangements_tried++;
        if (round % 2 == 0) { crossings = improve_by_sweeps(crossings); }
        crossings = improve_by_swaps(crossings);
        keep_if_best(crossings, best);
    }
    m_rows = best;
    set_places();
    assign_x();
}

// Places the nodes of each row in the order already chosen, near the nodes they are joined to.
void SignatureChart::assign_x()
{
    auto distance = [&](int a, int b) { return (m_nodes[a].width + m_nodes[b].width) / 2 + GAP_BETWEEN_BOXES; };
    for (const std::vector<int>& row : m_rows) {
        double x = 0;
        for (int i = 0; i < int(row.size()); i++) {
            if (i > 0) { x += distance(row[i - 1], row[i]); }
            m_nodes[row[i]].x = x;
        }
        for (int node : row) { m_nodes[node].x -= x / 2; }
    }
    double half_width = 0;              // of the widest row; the others stay within it
    for (const std::vector<int>& row : m_rows) { half_width = qMax(half_width, m_nodes[row.back()].x); }

    for (int pass = 0; pass < 20; pass++) {
        for (int k = 0; k < int(m_rows.size()); k++) {
            const std::vector<int>& row = m_rows[pass % 2 == 0 ? k : m_rows.size() - 1 - k];
            const int n = int(row.size());
            std::vector<double> wanted(n), from_left(n), from_right(n);
            for (int i = 0; i < n; i++) {
                const Node& node = m_nodes[row[i]];
                double sum = 0;
                for (int other : node.below) { sum += m_nodes[other].x; }
                for (int other : node.above) { sum += m_nodes[other].x; }
                const size_t count = node.below.size() + node.above.size();
                wanted[i] = qBound(-half_width, count ? sum / count : node.x, half_width);
            }
            // Pushing overlapping boxes to the right, then to the left; the average of the two respects the order.
            for (int i = 0; i < n; i++) {
                from_left[i] = i == 0 ? wanted[i] : qMax(wanted[i], from_left[i - 1] + distance(row[i - 1], row[i]));
            }
            for (int i = n - 1; i >= 0; i--) {
                from_right[i] = i == n - 1 ? wanted[i] : qMin(wanted[i], from_right[i + 1] - distance(row[i], row[i + 1]));
            }
            for (int i = 0; i < n; i++) { m_nodes[row[i]].x = (from_left[i] + from_right[i]) / 2; }
        }
    }
    double left_edge = 0;
    for (const Node& node : m_nodes) { left_edge = qMin(left_edge, node.x - node.width / 2); }
    for (Node& node : m_nodes) { node.x -= left_edge; }
}

bool SignatureChart::fits_in_latex() const
{
    return std::all_of(m_nodes.begin(), m_nodes.end(), [](const Node& node) {
        return node.x + node.width / 2 < LARGEST_WIDTH;
    });
}

QString SignatureChart::report() const
{
    return QObject::tr("%1 signatures and %2 lines, with at least %3 stems. "
                       "The best of the %4 arrangements tried has %5 crossings; the first had %6.")
            .arg(m_number_of_boxes).arg(m_number_of_lines).arg(m_minimum_stems)
            .arg(m_arrangements_tried).arg(m_best_crossings).arg(m_first_crossings);
}

QString SignatureChart::to_latex() const
{
    std::vector<double> bottom, top;
    double y = 0;
    for (int lines : m_lines_of_text) {
        bottom.push_back(y);
        top.push_back(y + lines * LINE_HEIGHT + 0.15);
        y = top.back() + GAP_BETWEEN_ROWS;
    }
    double width = 0;
    for (const Node& node : m_nodes) { width = qMax(width, node.x + node.width / 2); }

    QString result;
    QTextStream out(&result);
    out << "% Written by QtLing27. Needs \\usepackage{pstricks}.\n"
        << "% " << report() << "\n"
        << "\\begingroup\n\\psset{unit=1cm}\n\\footnotesize\n"
        << "\\begin{pspicture}(0,0)(" << number(width) << ',' << number(top.empty() ? 0 : top.back()) << ")\n";

    for (size_t start = 0; start < m_nodes.size(); start++) {
        if (m_nodes[start].signature < 0) { continue; }
        for (int next : m_nodes[start].above) {
            out << "\\psline[linewidth=0.4pt]"
                << '(' << number(m_nodes[start].x) << ',' << number(top[m_nodes[start].row]) << ')';
            while (m_nodes[next].signature < 0) {       // straight up through the rows where it does not stop
                const Node& node = m_nodes[next];
                out << '(' << number(node.x) << ',' << number(bottom[node.row]) << ')'
                    << '(' << number(node.x) << ',' << number(top[node.row]) << ')';
                next = node.above.front();
            }
            out << '(' << number(m_nodes[next].x) << ',' << number(bottom[m_nodes[next].row]) << ")\n";
        }
    }
    for (const Node& node : m_nodes) {
        if (node.signature < 0) { continue; }
        out << "\\psframe(" << number(node.x - node.width / 2) << ',' << number(bottom[node.row]) << ")("
            << number(node.x + node.width / 2) << ',' << number(top[node.row]) << ")\n";
        const QStringList text = text_of_box(node.signature);
        const double middle = (bottom[node.row] + top[node.row]) / 2;
        for (int i = 0; i < text.size(); i++) {
            const double line_y = middle + ((text.size() - 1) / 2.0 - i) * LINE_HEIGHT;
            out << "\\rput(" << number(node.x) << ',' << number(line_y) << "){\\strut "
                << escape_for_latex(text[i]) << "}\n";
        }
    }
    out << "\\end{pspicture}\n\\endgroup\n";
    out.flush();
    return result;
}
