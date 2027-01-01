// The size of the text in the tables: larger (Ctrl++), smaller (Ctrl+-), normal (Ctrl+0).
// The choice is kept from one session to the next.

#include <QApplication>
#include <QHeaderView>
#include <QSettings>
#include <QStatusBar>

#include "mainwindow.h"
#include "signature_similarity_view.h"

namespace {

const int SMALLEST_CHANGE = -4;     // in points, from the normal size
const int LARGEST_CHANGE = 24;

int stored_text_size_change()
{
    const QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    return qBound(SMALLEST_CHANGE, settings.value("text_size_change", 0).toInt(), LARGEST_CHANGE);
}

// The tables do not all have the same normal size, so each one remembers its own.
QFont changed_font(QAbstractItemView* view, int change)
{
    if (!view->property("normal_text_size").isValid()) {
        const double size = view->font().pointSizeF();      // negative if the font is measured in pixels
        view->setProperty("normal_text_size", size > 0 ? size : QFontInfo(view->font()).pointSizeF());
    }
    QFont font = view->font();
    font.setPointSizeF(qMax(5.0, view->property("normal_text_size").toDouble() + change));
    return font;
}

void change_table(QTableView* table, int change)
{
    QHeaderView* rows = table->verticalHeader();
    QHeaderView* columns = table->horizontalHeader();
    if (!table->property("normal_row_height").isValid()) {
        table->setProperty("normal_row_height", rows->defaultSectionSize());
        table->setProperty("normal_column_width", columns->defaultSectionSize());
        table->setProperty("normal_line_height", QFontMetrics(table->font()).height());
    }
    const QFont font = changed_font(table, change);
    const double normal_size = table->property("normal_text_size").toDouble();
    const QVariant last_size = table->property("text_size");
    const double old_size = last_size.isValid() ? last_size.toDouble() : normal_size;
    if (font.pointSizeF() == old_size) { return; }
    table->setProperty("text_size", font.pointSizeF());
    // The headings may have a size of their own, which must be read before the table's font changes theirs.
    const QFont rows_font = changed_font(rows, change);
    const QFont columns_font = changed_font(columns, change);
    table->setFont(font);
    rows->setFont(rows_font);
    columns->setFont(columns_font);

    const int growth = QFontMetrics(font).height() - table->property("normal_line_height").toInt();
    rows->setDefaultSectionSize(qMax(rows->minimumSectionSize(), table->property("normal_row_height").toInt() + growth));

    // The columns widen or narrow with the text.
    QList<int> widths;
    for (int n = 0; n < columns->count(); n++) { widths << columns->sectionSize(n); }
    columns->setDefaultSectionSize(qRound(table->property("normal_column_width").toInt() * font.pointSizeF() / normal_size));
    for (int n = 0; n < widths.size(); n++) {
        if (widths[n] > 0) { columns->resizeSection(n, qRound(widths[n] * font.pointSizeF() / old_size)); }
    }
}

} // namespace

void MainWindow::apply_text_size()
{
    const int change = stored_text_size_change();
    // The lower table is listed by name because it leaves the window while the graph is shown.
    const QList<QTableView*> tables = {m_tableView_upper_1, m_tableView_upper_2, m_tableView_upper_3,
                                       m_tableView_upper_left_old, m_tableView_upper_right, m_tableView_lower,
                                       m_similarity_view->get_table()};
    for (QTableView* table : tables) { change_table(table, change); }
    m_leftTreeView->setFont(changed_font(m_leftTreeView, change));
    m_leftTreeView->resizeColumnToContents(0);
}

// The change is in points; 0 returns to the normal size.
void MainWindow::change_text_size(int change)
{
    const int new_change = change == 0 ? 0 : qBound(SMALLEST_CHANGE, stored_text_size_change() + change, LARGEST_CHANGE);
    QSettings settings(QCoreApplication::organizationName(), QCoreApplication::applicationName());
    settings.setValue("text_size_change", new_change);

    // a sublexicon has a window of its own
    const QWidgetList windows = QApplication::topLevelWidgets();
    for (QWidget* window : windows) {
        if (MainWindow* main_window = qobject_cast<MainWindow*>(window)) { main_window->apply_text_size(); }
    }
}
