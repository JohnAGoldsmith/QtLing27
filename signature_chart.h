#ifndef SIGNATURE_CHART_H
#define SIGNATURE_CHART_H

#include <QList>
#include <QString>
#include <QStringList>
#include <random>
#include <vector>

// A chart of signatures, written as LaTeX (pstricks).
// At the bottom is the most robust signature (the seed). Above it are the signatures that contain it,
// in rows by number of affixes. A line joins each signature to the ones immediately above it.

struct ChartSignature
{
    QStringList affixes;
    int         stems;
    int         robustness;
};

class SignatureChart
{
public:
    explicit SignatureChart(QList<ChartSignature> signatures);

    // How many signatures the chart has if each needs this many stems. The seed is always kept.
    int         count_with_cutoff(int minimum_stems) const;
    void        build(int minimum_stems);

    // Tries left-to-right arrangements, and keeps the one with the fewest crossings among those it has tried.
    // It makes no claim about the arrangements it has not tried.
    // It stops after this many rounds, or after this many milliseconds if that comes first.
    void        search(int rounds = 20000, int time_limit = 5000);

    bool        fits_in_latex() const;
    QString     to_latex() const;
    QString     report() const;

    qint64      count_crossings() const         { return count_crossings(m_rows); }
    qint64      best_crossings() const          { return m_best_crossings; }

private:
    // Where a line passes through a row without stopping, it has a node there with no signature,
    // so that its crossings are counted in every row it passes.
    struct Node
    {
        int                 signature = -1;     // index in m_signatures; -1 where a line only passes through
        int                 row = 0;
        double              width = 0;
        double              x = 0;
        std::vector<int>    below, above;       // the nodes it is joined to in the two neighbouring rows
    };
    typedef std::vector<std::vector<int>> Rows;

    QList<ChartSignature>   m_signatures;       // the seed, then those that contain it, most robust first
    std::vector<Node>       m_nodes;
    Rows                    m_rows;             // the arrangement: in each row, the nodes from left to right
    std::vector<int>        m_place;            // the place of each node in its row
    std::vector<int>        m_lines_of_text;    // for each row, the height of its boxes
    int                     m_minimum_stems = 0;
    int                     m_number_of_boxes = 0;
    int                     m_number_of_lines = 0;
    qint64                  m_first_crossings = 0;
    qint64                  m_best_crossings = 0;
    qint64                  m_arrangements_tried = 0;

    int         add_node(int signature, int row, double width);
    void        set_places();
    qint64      count_crossings(const Rows& rows) const;
    int         gain_from_swap(int left, int right) const;
    void        order_row_by_neighbours(int row, bool use_row_below);
    qint64      improve_by_sweeps(qint64 crossings);
    qint64      improve_by_swaps(qint64 crossings);
    void        keep_if_best(qint64 crossings, Rows& best);
    void        assign_x();
    QStringList text_of_box(int signature) const;
};

#endif // SIGNATURE_CHART_H
