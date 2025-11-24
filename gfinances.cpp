#include "gfinances.h"
#include <QStandardItemModel>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QDebug>
#include <QSqlQueryModel>
#include <QHeaderView>
#include <QColor>
#include <QDate>

// Constructors
GFinances::GFinances()
{
    rowId = "";
    revenu = 0.0;
    depense = 0.0;
    benefices = 0.0;
    delai = QDate::currentDate();
    modePaiement = "";
    statut = "";
}

GFinances::GFinances(const QString &rowId, double revenu, double depense, double benefices,
                     const QDate &delai, const QString &modePaiement, const QString &statut)
{
    this->rowId = rowId;
    this->revenu = revenu;
    this->depense = depense;
    this->benefices = benefices;
    this->delai = delai;
    this->modePaiement = modePaiement;
    this->statut = statut;
}

void GFinances::showGFinances(QTableView *view)
{
    QSqlQueryModel *model = new QSqlQueryModel();

    QSqlQuery query;
    // Utiliser ROWID comme identifiant si la table n'a pas de colonne ID
    query.prepare("SELECT ROWID, REVENU, DEPENSE, BENEFICES, DELAI, MODEPAIMENT, STATUT FROM FINANCES ORDER BY DELAI DESC");

    if (query.exec()) {
        model->setQuery(query);

        // Définir les en-têtes des colonnes
        model->setHeaderData(0, Qt::Horizontal, "ID");
        model->setHeaderData(1, Qt::Horizontal, "Revenu");
        model->setHeaderData(2, Qt::Horizontal, "Dépenses");
        model->setHeaderData(3, Qt::Horizontal, "Bénéfices");
        model->setHeaderData(4, Qt::Horizontal, "Délai");
        model->setHeaderData(5, Qt::Horizontal, "Mode de Paiement");
        model->setHeaderData(6, Qt::Horizontal, "Statut");

        // Configurer le TableView
        view->setModel(model);
        view->setSortingEnabled(true);
        view->horizontalHeader()->setStretchLastSection(true);
        view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

        // Cacher le header vertical (numéros de lignes)
        view->verticalHeader()->setVisible(false);

        // Ajuster la hauteur des lignes
        view->verticalHeader()->setDefaultSectionSize(40);

        // Appliquer le style aux cellules selon le statut
        for(int row = 0; row < model->rowCount(); ++row) {
            QString statutValue = model->data(model->index(row, 6)).toString().toLower();
            QColor bgColor;
            QColor fgColor;

            if (statutValue == "clôturé" || statutValue == "cloture") {
                bgColor = QColor("#E6F3FF"); // Bleu clair
                fgColor = QColor("#4B9CD3"); // Bleu
            } else if (statutValue == "en retard") {
                bgColor = QColor("#FFE6F3"); // Rose clair
                fgColor = QColor("#FF69B4"); // Rose
            } else if (statutValue == "en attente") {
                bgColor = QColor("#FFF9E6"); // Jaune clair
                fgColor = QColor("#FFA500"); // Orange
            } else {
                bgColor = QColor("#F5F5F5"); // Gris clair
                fgColor = QColor("#333333"); // Gris foncé
            }

            for(int col = 0; col < model->columnCount(); ++col) {
                view->model()->setData(model->index(row, col), bgColor, Qt::BackgroundRole);
                view->model()->setData(model->index(row, col), fgColor, Qt::ForegroundRole);
            }
        }
    } else {
        qDebug() << "Error in showGFinances:" << query.lastError().text();
    }
}

void GFinances::searchByRevenu(QTableView *view, const QString &searchText)
{
    QSqlQueryModel *model = new QSqlQueryModel();

    QSqlQuery query;
    if (searchText.isEmpty()) {
        query.prepare("SELECT ROWID, REVENU, DEPENSE, BENEFICES, DELAI, MODEPAIMENT, STATUT FROM FINANCES ORDER BY DELAI DESC");
    } else {
        query.prepare("SELECT ROWID, REVENU, DEPENSE, BENEFICES, DELAI, MODEPAIMENT, STATUT "
                     "FROM FINANCES WHERE CAST(REVENU AS VARCHAR) LIKE :search ORDER BY DELAI DESC");
        query.bindValue(":search", searchText + "%");
    }

    if (query.exec()) {
        model->setQuery(query);

        // Définir les en-têtes des colonnes
        model->setHeaderData(0, Qt::Horizontal, "ID");
        model->setHeaderData(1, Qt::Horizontal, "Revenu");
        model->setHeaderData(2, Qt::Horizontal, "Dépenses");
        model->setHeaderData(3, Qt::Horizontal, "Bénéfices");
        model->setHeaderData(4, Qt::Horizontal, "Délai");
        model->setHeaderData(5, Qt::Horizontal, "Mode de Paiement");
        model->setHeaderData(6, Qt::Horizontal, "Statut");

        // Configurer le TableView
        view->setModel(model);
        view->setSortingEnabled(true);
        view->horizontalHeader()->setStretchLastSection(true);
        view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        view->verticalHeader()->setVisible(false);
        view->verticalHeader()->setDefaultSectionSize(40);

        // Appliquer le style aux cellules
        for(int row = 0; row < model->rowCount(); ++row) {
            QString statutValue = model->data(model->index(row, 6)).toString().toLower();
            QColor bgColor;
            QColor fgColor;

            if (statutValue == "clôturé" || statutValue == "cloture") {
                bgColor = QColor("#E6F3FF");
                fgColor = QColor("#4B9CD3");
            } else if (statutValue == "en retard") {
                bgColor = QColor("#FFE6F3");
                fgColor = QColor("#FF69B4");
            } else if (statutValue == "en attente") {
                bgColor = QColor("#FFF9E6");
                fgColor = QColor("#FFA500");
            } else {
                bgColor = QColor("#F5F5F5");
                fgColor = QColor("#333333");
            }

            for(int col = 0; col < model->columnCount(); ++col) {
                view->model()->setData(model->index(row, col), bgColor, Qt::BackgroundRole);
                view->model()->setData(model->index(row, col), fgColor, Qt::ForegroundRole);
            }
        }
    }
}

void GFinances::searchByStatut(QTableView *view, const QString &searchText)
{
    QSqlQueryModel *model = new QSqlQueryModel();

    QSqlQuery query;
    QString filterText = searchText;
    // Enlever les emojis pour la recherche
    filterText = filterText.replace("⏳ ", "").replace("✅ ", "").replace("⚠️ ", "").replace("📊 ", "");
    
    if (filterText.isEmpty() || filterText == "Tous" || filterText.toLower() == "tous") {
        query.prepare("SELECT ROWID, REVENU, DEPENSE, BENEFICES, DELAI, MODEPAIMENT, STATUT FROM FINANCES ORDER BY DELAI DESC");
    } else {
        query.prepare("SELECT ROWID, REVENU, DEPENSE, BENEFICES, DELAI, MODEPAIMENT, STATUT "
                     "FROM FINANCES WHERE UPPER(STATUT) LIKE UPPER(:search) ORDER BY DELAI DESC");
        query.bindValue(":search", "%" + filterText + "%");
    }

    if (query.exec()) {
        model->setQuery(query);

        // Définir les en-têtes des colonnes
        model->setHeaderData(0, Qt::Horizontal, "ID");
        model->setHeaderData(1, Qt::Horizontal, "Revenu");
        model->setHeaderData(2, Qt::Horizontal, "Dépenses");
        model->setHeaderData(3, Qt::Horizontal, "Bénéfices");
        model->setHeaderData(4, Qt::Horizontal, "Délai");
        model->setHeaderData(5, Qt::Horizontal, "Mode de Paiement");
        model->setHeaderData(6, Qt::Horizontal, "Statut");

        // Configurer le TableView
        view->setModel(model);
        view->setSortingEnabled(true);
        view->horizontalHeader()->setStretchLastSection(true);
        view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        view->verticalHeader()->setVisible(false);
        view->verticalHeader()->setDefaultSectionSize(40);

        // Appliquer le style aux cellules
        for(int row = 0; row < model->rowCount(); ++row) {
            QString statutValue = model->data(model->index(row, 6)).toString().toLower();
            QColor bgColor;
            QColor fgColor;

            if (statutValue == "clôturé" || statutValue == "cloture") {
                bgColor = QColor("#E6F3FF");
                fgColor = QColor("#4B9CD3");
            } else if (statutValue == "en retard") {
                bgColor = QColor("#FFE6F3");
                fgColor = QColor("#FF69B4");
            } else if (statutValue == "en attente") {
                bgColor = QColor("#FFF9E6");
                fgColor = QColor("#FFA500");
            } else {
                bgColor = QColor("#F5F5F5");
                fgColor = QColor("#333333");
            }

            for(int col = 0; col < model->columnCount(); ++col) {
                view->model()->setData(model->index(row, col), bgColor, Qt::BackgroundRole);
                view->model()->setData(model->index(row, col), fgColor, Qt::ForegroundRole);
            }
        }
    }
}

void GFinances::searchByModePaiement(QTableView *view, const QString &searchText)
{
    QSqlQueryModel *model = new QSqlQueryModel();

    QSqlQuery query;
    if (searchText.isEmpty()) {
        query.prepare("SELECT ROWID, REVENU, DEPENSE, BENEFICES, DELAI, MODEPAIMENT, STATUT FROM FINANCES ORDER BY DELAI DESC");
    } else {
        query.prepare("SELECT ROWID, REVENU, DEPENSE, BENEFICES, DELAI, MODEPAIMENT, STATUT "
                     "FROM FINANCES WHERE MODEPAIMENT LIKE :search ORDER BY DELAI DESC");
        query.bindValue(":search", "%" + searchText + "%");
    }

    if (query.exec()) {
        model->setQuery(query);

        // Définir les en-têtes des colonnes
        model->setHeaderData(0, Qt::Horizontal, "ID");
        model->setHeaderData(1, Qt::Horizontal, "Revenu");
        model->setHeaderData(2, Qt::Horizontal, "Dépenses");
        model->setHeaderData(3, Qt::Horizontal, "Bénéfices");
        model->setHeaderData(4, Qt::Horizontal, "Délai");
        model->setHeaderData(5, Qt::Horizontal, "Mode de Paiement");
        model->setHeaderData(6, Qt::Horizontal, "Statut");

        // Configurer le TableView
        view->setModel(model);
        view->setSortingEnabled(true);
        view->horizontalHeader()->setStretchLastSection(true);
        view->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        view->verticalHeader()->setVisible(false);
        view->verticalHeader()->setDefaultSectionSize(40);

        // Appliquer le style aux cellules
        for(int row = 0; row < model->rowCount(); ++row) {
            QString statutValue = model->data(model->index(row, 6)).toString().toLower();
            QColor bgColor;
            QColor fgColor;

            if (statutValue == "clôturé" || statutValue == "cloture") {
                bgColor = QColor("#E6F3FF");
                fgColor = QColor("#4B9CD3");
            } else if (statutValue == "en retard") {
                bgColor = QColor("#FFE6F3");
                fgColor = QColor("#FF69B4");
            } else if (statutValue == "en attente") {
                bgColor = QColor("#FFF9E6");
                fgColor = QColor("#FFA500");
            } else {
                bgColor = QColor("#F5F5F5");
                fgColor = QColor("#333333");
            }

            for(int col = 0; col < model->columnCount(); ++col) {
                view->model()->setData(model->index(row, col), bgColor, Qt::BackgroundRole);
                view->model()->setData(model->index(row, col), fgColor, Qt::ForegroundRole);
            }
        }
    }
}

bool GFinances::Ajout(double revenu, double depense, double benefices,
                      const QDate &delai, const QString &modePaiement, const QString &statut)
{
    QSqlQuery query;
    query.prepare("INSERT INTO FINANCES (REVENU, DEPENSE, BENEFICES, DELAI, MODEPAIMENT, STATUT) "
                  "VALUES (:revenu, :depense, :benefices, :delai, :modePaiement, :statut)");

    query.bindValue(":revenu", revenu);
    query.bindValue(":depense", depense);
    query.bindValue(":benefices", benefices);
    query.bindValue(":delai", delai);
    query.bindValue(":modePaiement", modePaiement);
    query.bindValue(":statut", statut);

    return query.exec();
}

bool GFinances::supprimer()
{
    if (rowId.isEmpty()) {
        qDebug() << "Error: ROWID is empty";
        return false;
    }
    
    QSqlQuery query;
    // Pour Oracle, utiliser ROWID directement comme chaîne
    query.prepare("DELETE FROM FINANCES WHERE ROWID = :id");
    query.bindValue(":id", rowId);
    
    if (!query.exec()) {
        qDebug() << "Error in supprimer:" << query.lastError().text();
        return false;
    }
    return true;
}

bool GFinances::modifier()
{
    if (rowId.isEmpty()) {
        qDebug() << "Error: ROWID is empty";
        return false;
    }
    
    QSqlQuery query;
    query.prepare("UPDATE FINANCES SET REVENU=:revenu, DEPENSE=:depense, BENEFICES=:benefices, "
                 "DELAI=:delai, MODEPAIMENT=:modePaiement, STATUT=:statut "
                 "WHERE ROWID=:id");

    query.bindValue(":id", rowId);
    query.bindValue(":revenu", revenu);
    query.bindValue(":depense", depense);
    query.bindValue(":benefices", benefices);
    query.bindValue(":delai", delai);
    query.bindValue(":modePaiement", modePaiement);
    query.bindValue(":statut", statut);

    if (!query.exec()) {
        qDebug() << "Error in modifier:" << query.lastError().text();
        return false;
    }
    return true;
}

bool GFinances::RetreiveData(const QString &rowId)
{
    if (rowId.isEmpty()) {
        qDebug() << "Error: ROWID is empty";
        return false;
    }
    
    QSqlQuery query;
    query.prepare("SELECT REVENU, DEPENSE, BENEFICES, DELAI, MODEPAIMENT, STATUT FROM FINANCES WHERE ROWID = :id");
    query.bindValue(":id", rowId);

    if (!query.exec() || !query.next()) {
        qDebug() << "Error in RetreiveData:" << query.lastError().text();
        return false;
    }

    this->rowId = rowId;
    this->revenu = query.value(0).toDouble();  // REVENU
    this->depense = query.value(1).toDouble();  // DEPENSE
    this->benefices = query.value(2).toDouble();  // BENEFICES
    this->delai = query.value(3).toDate();  // DELAI
    this->modePaiement = query.value(4).toString();  // MODEPAIMENT
    this->statut = query.value(5).toString();  // STATUT

    return true;
}

QString GFinances::toString() const
{
    return QString("---------------------------\n"
                   "Finance Details:\n"
                   "---------------------------\n"
                   "ROWID:           %1\n"
                   "Revenu:          %2\n"
                   "Dépenses:        %3\n"
                   "Bénéfices:       %4\n"
                   "Délai:           %5\n"
                   "Mode de Paiement: %6\n"
                   "Statut:          %7\n")
        .arg(rowId)
        .arg(revenu)
        .arg(depense)
        .arg(benefices)
        .arg(delai.toString("dd/MM/yyyy"))
        .arg(modePaiement)
        .arg(statut);
}

