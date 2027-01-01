// The page that compares signatures. See signature_similarity_view.h.

#include "signature_similarity_view.h"

#include <QHeaderView>
#include <QVBoxLayout>
#include <algorithm>

#include "mainwindow.h"
#include "Signature.h"
#include "SignatureCollection.h"
#include "signature_similarity.h"

namespace {

const int    MOST_SIGNATURES = 50;          // in the table of all pairs
const QColor SAME("#CDE8C4");               // the affixes are identical
const QColor PARTLY_SAME("#FBE6A8");
const QColor ALIGNED("#C5DDF3");

QString two_decimals(double x) { return QString::number(x, 'f', 2); }

// A cell that is sorted by its number, if it has one, and not by its text.
class Cell : public QTableWidgetItem
{
public:
    explicit Cell(const QString& text) : QTableWidgetItem(text) {}
    Cell(const QString& text, double number) : QTableWidgetItem(text)
    {
        setData(Qt::UserRole, number);
        setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
    }
    void color(const QColor& background)
    {
        setBackground(background);
        setForeground(Qt::black);
    }
    bool operator<(const QTableWidgetItem& other) const override
    {
        const QVariant mine = data(Qt::UserRole), its = other.data(Qt::UserRole);
        if (mine.isValid() && its.isValid()) { return mine.toDouble() < its.toDouble(); }
        return QTableWidgetItem::operator<(other);
    }
};

QString alignment_text(const QStringList& affixes_1, const QStringList& affixes_2, const SignatureSimilarity& similarity)
{
    QStringList pairs;
    for (int i = 0; i < affixes_1.size(); i++) {
        const int j = similarity.partner[i];
        const StringSimilarity& pair = similarity.table[i][j];
        pairs << QString("%1 – %2  %3/%4").arg(affixes_1[i], affixes_2[j]).arg(pair.shared).arg(pair.larger);
    }
    return pairs.join('\n');
}

} // namespace

signature_similarity_view::signature_similarity_view(MainWindow* window) :
    QWidget(window), m_main_window(window), m_heading(new QLabel), m_table(new QTableWidget)
{
    m_heading->setWordWrap(true);
    m_heading->setTextFormat(Qt::PlainText);
    m_heading->setMargin(6);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_heading);
    layout->addWidget(m_table, 1);
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &signature_similarity_view::update_now);
}

void signature_similarity_view::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    update_soon();
}

void signature_similarity_view::update_now()
{
    if (!isVisible()) { return; }           // it is brought up to date when it is shown
    if (!updatesEnabled()) {                // an analysis is running, and the signatures are being replaced
        m_timer.start(100);
        return;
    }
    const QStringList signatures = m_main_window->get_selected_signatures();
    m_table->setSortingEnabled(false);
    m_table->clear();
    m_table->setRowCount(0);
    m_table->setColumnCount(0);
    m_table->verticalHeader()->show();
    if (signatures.isEmpty()) {
        m_heading->setText(tr("Select the name of a signature above to see the signatures most similar to it, "
                              "or the names of two or more to compare them."));
    } else if (signatures.size() == 1) {
        show_most_similar(signatures.first());
    } else if (signatures.size() == 2) {
        show_pair(signatures[0], signatures[1]);
    } else {
        show_all_pairs(signatures);
    }
    m_table->resizeColumnsToContents();
}

void signature_similarity_view::show_most_similar(const QString& name)
{
    struct Neighbor { CSignature* signature; QStringList affixes; SignatureSimilarity similarity; };
    const QStringList affixes = name.split('=');
    QList<Neighbor> neighbors;
    const auto& all = *m_main_window->get_displayed_signatures()->get_map();
    for (CSignature* signature : all) {
        const QStringList its_affixes = signature->get_key().split('=');
        if (its_affixes.size() != affixes.size() || signature->get_key() == name) { continue; }
        neighbors << Neighbor{signature, its_affixes, signature_similarity(affixes, its_affixes)};
    }
    std::stable_sort(neighbors.begin(), neighbors.end(), [](const Neighbor& a, const Neighbor& b) {
        if (qAbs(a.similarity.value() - b.similarity.value()) > 1e-9) { return a.similarity.value() > b.similarity.value(); }
        return a.signature->get_robustness() > b.signature->get_robustness();
    });

    m_heading->setText(tr("%1: the %L2 other signatures with the same number of affixes (%3), most similar first. "
                          "Beneath each of its affixes is the one aligned with it: green if identical, yellow if similar, "
                          "white if they have no letter in common.")
                       .arg(name).arg(neighbors.size()).arg(affixes.size()));
    const int first_affix = 4;
    const int last = first_affix + affixes.size();
    m_table->setColumnCount(last + 1);
    m_table->setRowCount(neighbors.size());
    m_table->setHorizontalHeaderLabels(QStringList{tr("Signature"), tr("similarity"), tr("stem count"), tr("robustness")}
                                       + affixes + QStringList{tr("other alignments")});
    m_table->verticalHeader()->hide();
    for (int row = 0; row < neighbors.size(); row++) {
        const Neighbor& neighbor = neighbors[row];
        const int stems = neighbor.signature->get_number_of_stems();
        const int robustness = neighbor.signature->get_robustness();
        m_table->setItem(row, 0, new Cell(neighbor.signature->get_key()));
        m_table->setItem(row, 1, new Cell(two_decimals(neighbor.similarity.value()), neighbor.similarity.value()));
        m_table->setItem(row, 2, new Cell(QString::number(stems), stems));
        m_table->setItem(row, 3, new Cell(QString::number(robustness), robustness));
        for (int i = 0; i < affixes.size(); i++) {
            const int j = neighbor.similarity.partner[i];
            const double value = neighbor.similarity.table[i][j].value();
            Cell* cell = new Cell(neighbor.affixes[j]);
            if (value > 0) { cell->color(value == 1 ? SAME : PARTLY_SAME); }
            const StringSimilarity& pair = neighbor.similarity.table[i][j];
            cell->setToolTip(QString("%1 – %2  %3/%4").arg(affixes[i], neighbor.affixes[j]).arg(pair.shared).arg(pair.larger));
            m_table->setItem(row, first_affix + i, cell);
        }
        Cell* cell = new Cell(neighbor.similarity.unique ? QString() : tr("yes"));
        if (!neighbor.similarity.unique) { cell->setToolTip(tr("Another alignment is equally good.")); }
        m_table->setItem(row, last, cell);
    }
    // Clicking a heading sorts the list. Until then it keeps the order above.
    m_table->horizontalHeader()->setSortIndicator(-1, Qt::DescendingOrder);
    m_table->setSortingEnabled(true);
    m_table->scrollToTop();
}

void signature_similarity_view::show_pair(const QString& name_1, const QString& name_2)
{
    const QStringList affixes_1 = name_1.split('=');
    const QStringList affixes_2 = name_2.split('=');
    if (affixes_1.size() != affixes_2.size()) {
        m_heading->setText(tr("%1 has %2 affixes and %3 has %4. Only signatures with the same number of affixes can be compared.")
                           .arg(name_1).arg(affixes_1.size()).arg(name_2).arg(affixes_2.size()));
        return;
    }
    const SignatureSimilarity similarity = signature_similarity(affixes_1, affixes_2);
    QString text = tr("%1 (rows) and %2 (columns): similarity %3/%4 = %5. The best alignment is in blue.")
            .arg(name_1, name_2).arg(similarity.shared).arg(similarity.larger).arg(two_decimals(similarity.value()));
    if (!similarity.unique) { text += tr(" Other alignments are equally good."); }
    m_heading->setText(text);
    m_table->setRowCount(affixes_1.size());
    m_table->setColumnCount(affixes_2.size());
    m_table->setVerticalHeaderLabels(affixes_1);
    m_table->setHorizontalHeaderLabels(affixes_2);
    for (int i = 0; i < affixes_1.size(); i++) {
        for (int j = 0; j < affixes_2.size(); j++) {
            const double value = similarity.table[i][j].value();
            Cell* cell = new Cell(two_decimals(value), value);
            cell->setToolTip(QString("%1/%2").arg(similarity.table[i][j].shared).arg(similarity.table[i][j].larger));
            if (similarity.partner[i] == j) { cell->color(ALIGNED); }
            m_table->setItem(i, j, cell);
        }
    }
}

void signature_similarity_view::show_all_pairs(const QStringList& selected)
{
    const QStringList names = selected.first(qMin<qsizetype>(selected.size(), MOST_SIGNATURES));
    QString text = tr("The similarity of each signature to each of the others. "
                      "A cell is empty if the two do not have the same number of affixes.");
    if (selected.size() > names.size()) {
        text += tr(" Only the first %1 of the %L2 selected are shown.").arg(names.size()).arg(selected.size());
    }
    m_heading->setText(text);
    m_table->setRowCount(names.size());
    m_table->setColumnCount(names.size());
    QStringList rows, columns;
    QList<QStringList> affixes;
    for (int i = 0; i < names.size(); i++) {
        rows << QString("%1  %2").arg(i + 1).arg(names[i]);
        columns << QString::number(i + 1);
        affixes << names[i].split('=');
    }
    m_table->setVerticalHeaderLabels(rows);
    m_table->setHorizontalHeaderLabels(columns);
    for (int i = 0; i < names.size(); i++) {
        m_table->horizontalHeaderItem(i)->setToolTip(names[i]);
        for (int j = 0; j < names.size(); j++) {
            if (affixes[i].size() != affixes[j].size()) { continue; }
            const SignatureSimilarity similarity = signature_similarity(affixes[i], affixes[j]);
            Cell* cell = new Cell(two_decimals(similarity.value()), similarity.value());
            cell->setToolTip(alignment_text(affixes[i], affixes[j], similarity));
            m_table->setItem(i, j, cell);
        }
    }
}
