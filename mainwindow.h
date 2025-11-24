#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QSqlQueryModel>
#include <QSortFilterProxyModel>
#include <QModelIndex>
#include <QLineEdit>
#include <QDate>
#include "statsdialog.h"
#include "historiquedialog.h"
#include "alerteretarddialog.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_btnAjouter_clicked();
    void on_btnModifier_clicked();
    void on_btnSupprimer_clicked();
    void on_btnTri_clicked();
    void on_btnStats_clicked();
    void on_btnPDF_clicked();
    void on_btnHistorique_clicked();
    void on_lineEditRecherche_textChanged(const QString &text);
    void on_comboBoxFiltres_currentIndexChanged(int index);
    void on_tableView_clicked(const QModelIndex &index);
    void on_lineEditRevenu_textChanged(const QString &text);
    void on_lineEditDepenses_textChanged(const QString &text);
    void on_dateEdit_dateChanged(const QDate &date);

private:
    Ui::MainWindow *ui;
    QSqlQueryModel *model;
    QString selectedFinanceId;
    bool sortRevenuAscending; // Pour basculer entre tri croissant/décroissant
    
    // Helper methods
    void refreshTable();
    void clearForm();
    void updateFormFromSelection(const QModelIndex &index);
    bool financeExists(const QString &rowId);
    void exportToPDF(const QModelIndexList &selectedIndexes);
    void updateStats();
    void sortTable(const QString &order);
    QModelIndexList getAllIndexes();
    void calculateBenefices();
    void calculateDelai();
    void setupValidators();
    bool validateForm(QString &errorMessage);
    void updateFieldValidation(QLineEdit *field, bool isValid);
    void validateRevenuField(const QString &text);
    void validateDepenseField(const QString &text);
    void applyFilters(); // Appliquer les filtres (recherche + statut)
    void verifierTransactionsEnRetard(); // Vérifier les transactions en retard au démarrage
    void afficherNotificationSysteme(const QString &message); // Afficher une notification système
};

#endif // MAINWINDOW_H
