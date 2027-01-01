// The signatures whose names are selected in an upper table. Two pages of the lower pane display them:
// the letter distributions and the similarity of signatures.

#include <QHeaderView>
#include <QMap>

#include "letter_distribution_view.h"
#include "Lexicon.h"
#include "mainwindow.h"
#include "signature_similarity_view.h"
#include "table_views.h"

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
        // The pages follow the table in which the user last selected or clicked something.
        auto use_this_table = [this, table] {
            if (table->selectionModel() && table->selectionModel()->hasSelection()) { m_signature_table = table; }
            m_letter_view->update_soon();
            m_similarity_view->update_soon();
        };
        connect(table, &TableView::selection_changed, this, use_this_table);
        connect(table, &QTableView::clicked, this, use_this_table);
        connect(table->horizontalHeader(), &QHeaderView::sortIndicatorChanged,
                m_letter_view, &letter_distribution_view::update_soon);
        connect(table->horizontalHeader(), &QHeaderView::sortIndicatorChanged,
                m_similarity_view, &signature_similarity_view::update_soon);
    }
}

// From top to bottom in the table.
QStringList MainWindow::get_selected_signatures()
{
    if (!m_signature_table) { return {}; }
    // If only other cells are selected, such as a stem count, that was probably a slip: nothing changes.
    const QStringList names = selected_signature_names(m_signature_table);
    const bool nothing_selected = !m_signature_table->selectionModel() || !m_signature_table->selectionModel()->hasSelection();
    if (!names.isEmpty() || nothing_selected) { m_selected_signatures = names; }
    return m_selected_signatures;
}

// The second table always shows signatures, of the same kind as the others.
bool MainWindow::prefix_signatures_are_displayed() const
{
    return m_tableView_upper_2->get_data_type() == e_data_prefixal_signatures;
}

CSignatureCollection* MainWindow::get_displayed_signatures()
{
    return prefix_signatures_are_displayed() ? get_lexicon()->get_prefix_signatures() : get_lexicon()->get_suffixal_signatures();
}
