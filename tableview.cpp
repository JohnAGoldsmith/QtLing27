#include "table_views.h"
#include "generaldefinitions.h"

TableView::TableView(MainWindow* main_window){
    m_main_window = main_window;
}
TableView::TableView(MainWindow* main_window, eDataType data_type){
    m_main_window = main_window;
    m_data_type = data_type;
}
void TableView::selectionChanged(const QItemSelection& selected, const QItemSelection& deselected){
    QTableView::selectionChanged(selected, deselected);
    emit selection_changed();
}
void TableView::reset(){
    QTableView::reset();
    emit selection_changed();
}
