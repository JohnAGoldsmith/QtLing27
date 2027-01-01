// The page of letter distributions. See letter_distribution_view.h.

#include "letter_distribution_view.h"

#include <QGraphicsSceneHoverEvent>
#include <QHeaderView>
#include <QPainter>
#include <QScrollBar>
#include <QSet>
#include <algorithm>

#include "mainwindow.h"
#include "Signature.h"
#include "SignatureCollection.h"
#include "Stem.h"
#include "table_views.h"
#include "Word.h"
#include "WordCollection.h"

namespace {

const double THRESHOLD = 0.015;         // a letter has its own box if it is this frequent in any row
const int    LEFT = 210;                // the room for the name of the row
const int    RIGHT = 50;
const int    TOP = 12;
const int    BOX_HEIGHT = 48;
const int    GAP = 6;
const QColor PASTELS[] = {QColor("#F9C9C5"), QColor("#C5DDF3"), QColor("#CDE8C4"), QColor("#FBE6A8")};

QFont font_of_size(int pixels, bool bold = false)
{
    QFont font;
    font.setPixelSize(pixels);
    font.setBold(bold);
    return font;
}

struct LetterBox
{
    QRectF  rect;
    QColor  color;
    QString text;
    double  room;       // to the right of the box, before the next letter begins
    QString tip;
};

// One distribution. It paints its own boxes, so that hundreds of rows are no burden.
class RowItem : public QGraphicsItem
{
    QStringList m_lines;
    QString     m_name;
    QList<LetterBox>  m_boxes;
    double      m_width;

public:
    RowItem(const QString& name, const QStringList& lines, const QList<LetterBox>& boxes, double width)
        : m_lines(lines), m_name(name), m_boxes(boxes), m_width(width)
    {
        setAcceptHoverEvents(true);
    }
    QRectF boundingRect() const override { return QRectF(0, -1, m_width, BOX_HEIGHT + 2); }

    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override
    {
        painter->setPen(Qt::black);
        for (int i = 0; i < m_lines.size(); i++) {
            painter->setFont(font_of_size(i == 0 ? 13 : 12, i == 0));
            const QString text = painter->fontMetrics().elidedText(m_lines[i], Qt::ElideRight, LEFT - 20);
            painter->drawText(QRectF(8, i * 16, LEFT - 16, 16), Qt::AlignLeft | Qt::AlignVCenter, text);
        }
        for (const LetterBox& box : m_boxes) {
            painter->setPen(QPen(QColor("#777777"), 0.6));
            painter->setBrush(box.color);
            painter->drawRect(box.rect);
        }
        painter->setPen(Qt::black);
        for (const LetterBox& box : m_boxes) {
            const double width = box.rect.width();
            double needed = 0;
            const QList<int> sizes = box.text.size() == 1 ? QList<int>{22, 16, 13, 11} : QList<int>{13, 11};
            for (int size : sizes) {                    // the largest size that fits
                painter->setFont(font_of_size(size));
                needed = painter->fontMetrics().horizontalAdvance(box.text);
                if (width >= needed + (size > 13 ? 3 : 0)) { break; }
            }
            if (width >= needed) {
                painter->drawText(box.rect, Qt::AlignCenter, box.text);
            } else if (box.room >= needed + 4) {        // too narrow: the letter goes beside the box
                painter->drawText(QRectF(box.rect.right() + 3, 0, needed + 2, BOX_HEIGHT), Qt::AlignCenter, box.text);
            }
        }
    }
    void hoverMoveEvent(QGraphicsSceneHoverEvent* event) override
    {
        QString tip = event->pos().x() < LEFT ? m_name : QString();
        for (const LetterBox& box : std::as_const(m_boxes)) {
            if (box.rect.adjusted(-2, 0, 2, 0).contains(event->pos())) { tip = box.tip; }
        }
        setToolTip(tip);
    }
};

QString joined(const QList<QChar>& letters)
{
    QStringList result;
    for (QChar letter : letters) { result << QString(letter); }
    return result.join(' ');
}

} // namespace

letter_distribution_view::letter_distribution_view(MainWindow* window):
    lxa_graphics_view(new QGraphicsScene(window), window)
{
    setAlignment(Qt::AlignLeft | Qt::AlignTop);
    setBackgroundBrush(Qt::white);
    m_timer.setSingleShot(true);
    connect(&m_timer, &QTimer::timeout, this, &letter_distribution_view::update_now);
}

void letter_distribution_view::showEvent(QShowEvent* event)
{
    lxa_graphics_view::showEvent(event);
    update_soon();
}

void letter_distribution_view::resizeEvent(QResizeEvent* event)
{
    lxa_graphics_view::resizeEvent(event);
    if (event->oldSize().width() != event->size().width()) { draw(); }
}

void letter_distribution_view::update_now()
{
    if (!isVisible()) { return; }           // it is brought up to date when it is shown
    if (!updatesEnabled()) {                // an analysis is running, and the signatures are being replaced
        m_timer.start(100);
        return;
    }
    m_distributions = m_main_window->get_letter_distributions();
    draw();
}

// The first distribution is that of the corpus.
void letter_distribution_view::draw()
{
    scene()->clear();
    m_letters.clear();
    m_other.clear();
    if (m_distributions.isEmpty()) { scene()->setSceneRect(0, 0, 1, 1); return; }

    const LetterDistribution& corpus = m_distributions.first();
    QList<QChar> by_frequency = corpus.counts.keys();
    std::stable_sort(by_frequency.begin(), by_frequency.end(), [&](QChar a, QChar b) {
        return corpus.counts.value(a) > corpus.counts.value(b);
    });
    for (QChar letter : std::as_const(by_frequency)) {
        const bool frequent = std::any_of(m_distributions.begin(), m_distributions.end(),
            [&](const LetterDistribution& d) { return d.share(letter) >= THRESHOLD; });
        (frequent ? m_letters : m_other) << letter;
    }

    // A column is as wide as its widest box, so the next letter begins at the same place in every row.
    const int columns = m_letters.size() + (m_other.isEmpty() ? 0 : 1);
    auto share = [&](const LetterDistribution& d, int column) {
        if (column < m_letters.size()) { return d.share(m_letters[column]); }
        double sum = 0;
        for (QChar letter : std::as_const(m_other)) { sum += d.share(letter); }
        return sum;
    };
    QList<double> widest(columns, 0);
    double sum_of_widest = 0;
    for (int c = 0; c < columns; c++) {
        for (const LetterDistribution& d : std::as_const(m_distributions)) { widest[c] = qMax(widest[c], share(d, c)); }
        sum_of_widest += widest[c];
    }
    // Room is always left for the vertical scroll bar, so that its appearance does not change the widths.
    const double page_width = qMax(500, width() - verticalScrollBar()->sizeHint().width() - 6);
    const double scale = (page_width - LEFT - RIGHT) / sum_of_widest;

    double y = TOP;
    for (const LetterDistribution& d : std::as_const(m_distributions)) {
        QList<LetterBox> boxes;
        double x = LEFT;
        for (int c = 0; c < columns; c++) {
            const double frequency = share(d, c);
            const bool is_other = c == m_letters.size();
            if (frequency > 0) {
                const QString text = is_other ? tr("other") : QString(m_letters[c]);
                QStringList tip(tr("%1: %2%").arg(text).arg(100 * frequency, 0, 'f', 2));
                if (is_other) {
                    for (QChar letter : std::as_const(m_other)) {
                        tip << tr("%1: %2%").arg(letter).arg(100 * d.share(letter), 0, 'f', 2);
                    }
                }
                const double room = (widest[c] - frequency) * scale + (c == columns - 1 ? RIGHT : 0);
                boxes << LetterBox{QRectF(x, 0, frequency * scale, BOX_HEIGHT), PASTELS[c % 4], text, room, tip.join('\n')};
            }
            x += widest[c] * scale;
        }
        QStringList lines = {d.name, d.detail};
        QList<QChar> absent;
        for (QChar letter : std::as_const(m_other)) { if (!d.counts.contains(letter)) { absent << letter; } }
        if (!absent.isEmpty()) { lines << tr("never, in “other”: %1").arg(joined(absent)); }
        RowItem* row = new RowItem(d.name, lines, boxes, page_width);
        scene()->addItem(row);
        row->setPos(0, y);
        y += BOX_HEIGHT + GAP;
    }
    if (!m_other.isEmpty()) {
        QGraphicsSimpleTextItem* note = scene()->addSimpleText(
            tr("other = %1   (each under %2% in every row)").arg(joined(m_other)).arg(100 * THRESHOLD), font_of_size(12));
        note->setBrush(QColor("#555555"));
        note->setPos(LEFT, y + 4);
        y += 24;
    }
    scene()->setSceneRect(0, 0, page_width, y);
}

// ---------------------------------------------------------------------------------------------
//      What the page shows
// ---------------------------------------------------------------------------------------------

// The names of signatures that are selected in the table, from top to bottom.
// Cells in other columns do not count.
static QStringList selected_signature_names(const QTableView* table)
{
    QMap<int, QString> names;
    const QModelIndexList cells = table->selectionModel() ? table->selectionModel()->selectedIndexes() : QModelIndexList();
    for (const QModelIndex& cell : cells) {
        const QString name = cell.data().toString();
        if (!name.isEmpty()
                && table->model()->headerData(cell.column(), Qt::Horizontal).toString() == "Signature") {
            names[cell.row()] = name;
        }
    }
    return names.values();
}

void MainWindow::follow_signature_selections()
{
    for (TableView* table : {m_tableView_upper_1, m_tableView_upper_2, m_tableView_upper_3}) {
        // The page follows the table in which the user last selected or clicked something.
        auto use_this_table = [this, table] {
            if (table->selectionModel() && table->selectionModel()->hasSelection()) { m_signature_table = table; }
            m_letter_view->update_soon();
        };
        connect(table, &TableView::selection_changed, this, use_this_table);
        connect(table, &QTableView::clicked, this, use_this_table);
        connect(table->horizontalHeader(), &QHeaderView::sortIndicatorChanged,
                m_letter_view, &letter_distribution_view::update_soon);
    }
}

QList<LetterDistribution> MainWindow::get_letter_distributions()
{
    CLexicon* lexicon = get_lexicon();
    CWordCollection* words = lexicon->get_word_collection();
    if (words->get_count() == 0) { return {}; }

    // Every word counts once, in lower case.
    if (m_corpus_letters.isEmpty() || m_corpus_letters_word_count != words->get_count()) {
        QSet<QString> lower_case_words;
        const QStringList keys = words->get_map().keys();
        for (const QString& word : keys) { lower_case_words.insert(word.toLower()); }
        LetterDistribution corpus;
        corpus.name = tr("All letters");
        corpus.detail = tr("%L1 words").arg(lower_case_words.size());
        for (const QString& word : std::as_const(lower_case_words)) {
            for (QChar letter : word) { corpus.add(letter); }
        }
        m_corpus_letters = {corpus};
        m_corpus_letters_word_count = words->get_count();
    }
    QList<LetterDistribution> result = m_corpus_letters;
    if (!m_signature_table) { return result; }

    // If only other cells are selected, such as a stem count, that was probably a slip: nothing changes.
    const QStringList names = selected_signature_names(m_signature_table);
    const bool nothing_selected = !m_signature_table->selectionModel() || !m_signature_table->selectionModel()->hasSelection();
    if (!names.isEmpty() || nothing_selected) { m_signatures_in_letter_page = names; }

    // The second table always shows signatures, of the same kind as the others.
    const bool prefixes = m_tableView_upper_2->get_data_type() == e_data_prefixal_signatures;
    CSignatureCollection* signatures = prefixes ? lexicon->get_prefix_signatures() : lexicon->get_suffixal_signatures();
    for (const QString& name : std::as_const(m_signatures_in_letter_page)) {
        CSignature* signature = signatures->find_or_fail(name);
        if (!signature) { continue; }
        LetterDistribution distribution;
        distribution.name = name;
        distribution.detail = prefixes ? tr("%L1 stems: first letter").arg(signature->get_number_of_stems())
                                       : tr("%L1 stems: final letter").arg(signature->get_number_of_stems());
        for (CStem* stem : std::as_const(*signature->get_stems())) {
            const QString text = stem->get_key().toLower();
            if (!text.isEmpty()) { distribution.add(prefixes ? text.front() : text.back()); }
        }
        result << distribution;
    }
    return result;
}
