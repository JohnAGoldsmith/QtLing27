#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTableView>
#include <QMap>
#include <QList>
#include <QObject>
#include <QTreeView>
#include <QStandardItemModel>
#include <QAbstractItemModel>
#include <QSortFilterProxyModel>
#include <QListView>
#include <QGraphicsView>
#include "table_views.h"
#include <QProgressBar>
#include "Lexicon.h"
#include "wordmodel.h"
#include "signaturemodel.h"
#include "stemmodel.h"
#include "affixmodel.h"
#include "letter_distribution.h"



QT_BEGIN_NAMESPACE
struct WordRules;
class QAction;
class QDialogButtonBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QMenu;
class QMenuBar;
class QPushButton;
class QPlainTextEdit;
class QSessionManager;
class QSplitter;
class QStandardItemModel;
class QTextEdit;
class QTreeView;
class MainWindow;
class lxa_graphics_view;
class signature_graph_view;
class letter_distribution_view;
class signature_similarity_view;
class QStackedWidget;
class lxa_graphics_scene;
class LxaStandardItemModel;
class LxaSortFilterProxyModel;
class UpperTableView;
class LowerTableView;
class LeftSideTreeView;
class MainMenuBar;
class FindDockWidget;
class SigPairModel;
class parsemodel;
class hypothesismodel;
class signature_tree_model;
class signaturemodel_by_subsets;

QT_END_NAMESPACE

class lxaWindow : public QWidget
{   QList<QList<CSignature*>*>  m_signature_lattice;
    MainWindow *    m_main_window;
    double          m_scale;
    double          m_xshift;
    double          m_yshift;

public:
    lxaWindow( MainWindow * );
    virtual void    paintEvent(QPaintEvent * );
    void            drawSignatures(QPainter& painter);
    void            assign_scene_positions_to_signatures(CSignatureCollection* );
    void            expand();
    void            contract();
    void            move_down();
    void            move_up();
    void            reset_scale_and_translation();
};




//-----------------------------------------------------------------//
class MainWindow : public QMainWindow
//-----------------------------------------------------------------//
{
    Q_OBJECT

    friend class                            LeftSideTreeView;
    friend class                            UpperTableView;
    friend class                            LowerTableView;
    friend class                            lxaWindow;
    friend class                            CLexicon;
    friend class                            MainMenu;
    friend class                            MainMenuBar;

    QStringList m_model_names {
        "Words",
        //"Words_new_model", // JG Dec 2023
        "Suffixal stems",
        "Prefixal stems",
        "Suffixes",
        "Prefixes",
        "Suffixal signatures",
        "EPositive signatures",
        "Prefix signatures",
        "EPositive prefix signatures",
        "SigGraphEdges_1",
        "SigGraphEdges_2",
        "Parasuffixes",
        "Passive signatures",
        "Hypotheses",
        "Hypotheses 2",
        "Suffixal protostems",
        "Prefixal protostems",
        "Compound words",
        "Parses"
    };

    // this isn´t  necessary: 2 QTableViews can display the same model with different sortings...JG Dec 2023
    QStringList m_duplicate_model_names {
        "Words 2",
        "Prefixes 2",
        "Suffixes 2",
        "Signatures 2",
        "Prefix signatures 2",
        "EPositive signatures 2",
        "EPositive prefix signatures 2"
    };

    //December 29 2023
    // each model needs two proxy models so that it can be displayed in different sort/filter modes by two different QTableViews
    wordmodel  *                            m_word_model;
    wordSFProxymodel *                      m_word_model_proxy_1;
    wordSFProxymodel *                      m_word_model_proxy_2;

    signaturemodel *                        m_suffix_signature_model;
    signaturemodel *                        m_prefix_signature_model;
    signaturemodel_by_subsets *             m_suffix_signature_model_by_subsets;
    signaturemodel_by_subsets *             m_prefix_signature_model_by_subsets;

    //signatureSFProxymodel *                 m_signature_model_proxy_1;
    //signatureSFProxymodel *                 m_signature_model_proxy_2;
    QSortFilterProxyModel *                 m_signature_model_proxy_1;
    QSortFilterProxyModel *                 m_signature_model_proxy_2;




    stemmodel *                             m_suffixal_stem_model;
    stemmodel*                              m_prefixal_stem_model;
    stemSFProxymodel*                       m_stem_model_proxy_1;
    stemSFProxymodel*                       m_stem_model_proxy_2;
    stemmodel *                             m_suffix_protostem_model;
    stemmodel *                             m_prefix_protostem_model;
    SigPairModel *                          m_suffixal_sigpair_model;
    sigpairproxymodel *                     m_suffixal_sigpair_model_proxy;
    sigpairproxymodel *                     m_prefixal_sigpair_model_proxy;
    parsemodel *                            m_parse_model;
    hypothesismodel*                        m_hypothesis_model;
    affixmodel *                            m_suffix_model;
    affixmodel *                            m_prefix_model;
    affixSFProxymodel *                     m_affix_model_proxy_1;
    affixSFProxymodel *                     m_affix_model_proxy_2;

    stemmodel *                             m_suffixal_protostem_model;

    QList<CLexicon*>                        m_lexicon_list;
    CLexicon*                               m_my_lexicon;
    QStringList                             m_corpus;
    QString                                 m_name_of_data_file;
    QString                                 m_analyses_folder;  // every saved analysis is a folder inside this one
    QString                                 m_saved_folder;     // where the current analysis is saved; empty if it has changed since
    QTableView*                             m_last_table = nullptr;     // the table that the user clicked last
    QStandardItemModel*                     m_compound_model = nullptr;
    QStringList                             m_input_files;      // every file read so far; their words are pooled
    QStringList                             m_input_rules;      // for each of those files, the preprocessing rules it was read with
    QString                                 m_name_of_previous_data_file;
    QString                                 m_name_of_project_file;
    QProgressBar *                          m_ProgressBar;
    QStatusBar *                            m_status_bar;
    QMap<QString, LxaStandardItemModel*>    m_Models;
    QMap<QString, LxaSortFilterProxyModel*> m_proxy_models;
    eDataType                               m_graphic_display_type;
    eDataType                               m_upper_table_left_data_type;
    eDataType                               m_upper_table_right_data_type;
    QSplitter *                             m_mainSplitter;
    QSplitter *                             m_rightSplitter;
    QSplitter *                             m_top_rightSplitter;
    QSplitter *                             m_bottom_rightSplitter;

    TableView  *                            m_tableView_upper_1;
    TableView  *                            m_tableView_upper_2;
    TableView  *                            m_tableView_upper_3;
    UpperTableView *                        m_tableView_upper_left_old;
    UpperTableView *                        m_tableView_upper_right;
    LowerTableView *                        m_tableView_lower;
    LeftSideTreeView *                      m_leftTreeView;

    lxa_graphics_scene *                    m_graphics_scene;
    signature_graph_view *                  m_graphics_view;
    letter_distribution_view *              m_letter_view;      // see letter_distribution_view.cpp
    signature_similarity_view *             m_similarity_view;  // see signature_similarity_view.cpp
    TableView *                             m_signature_table = nullptr;    // the table whose selection the lower pages show
    QStringList                             m_selected_signatures;
    QList<LetterDistribution>               m_corpus_letters;               // computed once for each corpus; empty until then
    int                                     m_corpus_letters_word_count = 0;
    QStackedWidget *                        m_lower_pages;      // the table and the graphics; see lower_pages.cpp
    //QTreeView *                             m_treeView_for_signatures;

    bool                                    m_graphic_display_flag;     // true when the signature graph is showing
    QStandardItemModel *                    m_treeModel;
    signature_tree_model *                  m_tree_model_for_signatures;

    QGroupBox *                             horizontalGroupBox;
    QGroupBox *                             verticalGroupBox;
    QString                                 curFile;
    FindDockWidget *                        m_find_dock_widget;

    // ACTIONS, see mainwindow_actions.cpp
    MainMenuBar *                           m_main_menu_bar;
    QAction *                               openAct;
    QAction *                               saveAsAct;
    QAction *                               chartAct;
    QAction *                               nextPageAct;
    QAction *                               preferencesAct;
    QAction *                               largerTextAct;
    QAction *                               smallerTextAct;
    QAction *                               normalTextAct;
    QAction *                               exitAct;

    QAction *                               copyAct;
    QAction *                               findAct;
    QAction *                               findLeftAct;
    QAction *                               findRightAct;

    QAction *                               aboutAct;
    QAction *                               aboutQtAct;

    QAction *                               importAct;
    QAction *                               evalAct;
    QAction *                               importMorfessorAct;
    QAction *                               evalMorfessorAct;

    QAction *                               crab_suffix_1_Act;
    QAction *                               crab_prefix_1_Act;
    QAction *                               crab_suffix_2_Act;
    QAction *                               crab_prefix_2_Act;
    QAction *                               crab_MDL_Act;


public:

                                            MainWindow();
    void                                    analyze_corpus();

    void                                    display_models(const QModelIndex &);
    void                                    display_words();
    void                                    display_parses(CLexicon*);
    void                                    display_suffixes(CLexicon*);
    void                                    display_prefixes(CLexicon*);
    void                                    display_parasuffixes(CLexicon*);
    void                                    display_paraprefixes(CLexicon*);
    void                                    display_suffix_stems(CLexicon*);
    void                                    display_prefix_stems(CLexicon*);
    void                                    display_suffix_signatures(CLexicon*);
    void                                    display_prefix_signatures(CLexicon*);
    void                                    display_compounds();
    void                                    stop_showing_parses();
    void                                    display_suffixal_protostems(CLexicon*);
    void                                    display_prefixal_protostem(CLexicon*);
    void                                    display_suffixal_sigpairs(CLexicon*);
    void                                    display_suffixal_signatures(CLexicon*);
    void                                    display_epositive_prefix_signatures(CLexicon*);
    void                                    display_signature_graph_edges(CLexicon* );
    void                                    display_hypotheses(CLexicon*);
    void                                    edit_preferences();
    void                                    copy_selected_cells();
    void                                    change_text_size(int change);   // see text_size.cpp
    void                                    apply_text_size();
    QWidget*                                create_shortcuts_panel();   // see shortcuts_panel.cpp
    QWidget*                                create_lower_pages();       // see lower_pages.cpp
    void                                    add_lower_page(QWidget* page, const QString& name);
    void                                    show_lower_page(int page_number);
    void                                    show_next_lower_page();
    lxa_graphics_view*                      current_graphics_view() const;
    void                                    follow_signature_selections();  // see selected_signatures.cpp
    QStringList                             get_selected_signatures();
    bool                                    prefix_signatures_are_displayed() const;
    CSignatureCollection*                   get_displayed_signatures();
    QList<LetterDistribution>               get_letter_distributions();     // see letter_distribution_view.cpp
    void                                    do_crab1();
    CLexicon*                               get_lexicon()                       { return m_my_lexicon;  }
    QList<CLexicon*>*                       get_lexica()                        { return& m_lexicon_list; }
    bool                                    get_graphic_display_flag()          { return m_graphic_display_flag; }
    void                                    load_models(CLexicon* lexicon);
    void                                    read_corpus();
   // void                                    set_up_graphics_scene_and_view();

protected:
    void closeEvent(QCloseEvent *event) override;

signals:
    void                                    xml_parsed();
    void                                    lexicon_ready();
    void                                    morfessor_parsed();

private slots:
    void                                    about();

    void                                    do_crab1_suffixes();
    void                                    do_crab1_prefixes();

    void                                    do_crab2_fast();
    void                                    do_crab2_slow();
    void                                    do_crab3();
    void                                    do_crab4();
    void                                    do_crab5();
    void                                    do_crab6();
    void                                    do_crab_compounds();
    void                                    do_MDL();
    void                                    documentWasModified();
    void                                    newFile();
    void                                    read_file_do_crab();
    bool                                    saveAs();
    void                                    write_signature_chart();    // see write_chart.cpp

    void                                    read_stems_and_words();

    // for find functionality
    void                                    launch_find_dock();

    // test for gold standard
    void                                    gs_read_and_parse_xml();
    void                                    gs_evaluate();
    void                                    read_morfessor_txt_file();
    void                                    gs_evaluate_morfessor();

#ifndef QT_NO_SESSIONMANAGER
    void                    commitData(QSessionManager &);
#endif

public:

    void createHorizontalGroupBox();
    void createSplitter();
    void ask_for_filename();
    void notify_if_adding_to_lexicon(const QString& file_name);
    void ask_for_project_file();
    void input_words(const QMap<QString, int>& word_counts, const WordRules& rules);
    void read_dx1_file(QTextStream&);
    void read_text_file(QTextStream&);
    void read_previous_data_file();
    void                    createFindDockWidget(UpperTableView* p_tableview);

//          Qt-style modesl

    void                    show_model (TableView * , QModelIndex index); // the index carries a string, typically from left-hand QTreeView, which carries the name of a component.


    void                    create_or_update_TreeModel(CLexicon* lexicon);
    void                    create_TreeModel_for_signatures(CLexicon*, CSignatureCollection*);
    //                      update tree model after gs evaluation is completed
    void                    append_eval_results(EvaluationResults& results, QStandardItem* parent_item);
    void                    update_TreeModel_for_gs(CLexicon* lexicon);
    void                    update_TreeModel_for_eval(CLexicon* lexicon);

     //                      windows

    void                    createActions();
    void                    createStatusBar();

    //                      settings

    void                    readSettings();
    void                    writeSettings();

    //                      working with files

    bool                    ask_to_save();
    QString                 get_analyses_folder()                               { return m_analyses_folder;}
    void                    set_analyses_folder(const QString& folder)          { m_analyses_folder = folder;}
    bool                    write_analysis(const QString& folder_name, QString& error); // see save_analysis.cpp
    void                    setCurrentFile(const QString &fileName);
    QString                 strippedName(const QString &fullFileName);
    void                    cycle_through_graphic_displays();

    //lxa_graphics_view*      get_graphics_view()                                 {return  m_graphics_view;}
    lxa_graphics_scene*     get_graphics_scene()                                {return m_graphics_scene;}

    UpperTableView *        get_upper_left_tableview()                          { return m_tableView_upper_left_old;}
    UpperTableView *        get_upper_right_tableview()                         { return m_tableView_upper_right;}
    void                    set_graphics_scene(lxa_graphics_scene* this_scene)  { m_graphics_scene = this_scene;}
    void                    set_lexicon(CLexicon* lexicon)                      { m_my_lexicon = lexicon;}
    void                    write_stems_and_affixes();

protected:
   void keyPressEvent(QKeyEvent *e) override;

};



#endif
