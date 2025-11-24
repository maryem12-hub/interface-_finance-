#include "finances.h"
#include "connection.h"

finances::finances()
{
    id = 0;
    revenu = 0.0;
    benefices = 0.0;
    depense = 0.0;
    tva = 0.0;
    modePaiment = "";
    statut = "";
    delai = QDate::currentDate();
}

finances::finances(int id, double revenu, double benefices, QDate delai, QString modePaiment, QString statut, double depense)
{
    this->id = id;
    this->revenu = revenu;
    this->benefices = benefices;
    this->delai = delai;
    this->modePaiment = modePaiment;
    this->statut = statut;
    this->depense = depense;
}

// Getters
int finances::getId() const
{
    return id;
}

double finances::getRevenu() const
{
    return revenu;
}

double finances::getBenefices() const
{
    return benefices;
}

QDate finances::getDelai() const
{
    return delai;
}

QString finances::getModePaiment() const
{
    return modePaiment;
}

QString finances::getStatut() const
{
    return statut;
}

double finances::getDepense() const
{
    return depense;
}

double finances::getTva() const
{
    return tva;
}

// Setters
void finances::setId(int id)
{
    this->id = id;
}

void finances::setRevenu(double revenu)
{
    this->revenu = revenu;
}

void finances::setBenefices(double benefices)
{
    this->benefices = benefices;
}

void finances::setDelai(QDate delai)
{
    this->delai = delai;
}

void finances::setModePaiment(QString modePaiment)
{
    this->modePaiment = modePaiment;
}

void finances::setStatut(QString statut)
{
    this->statut = statut;
}

void finances::setDepense(double depense)
{
    this->depense = depense;
}

void finances::setTva(double tva)
{
    this->tva = tva;
}

// CRUD Methods

// Create - Ajouter un enregistrement
bool finances::ajouter()
{
    // Vérifier que la base de données est ouverte
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Erreur: La base de données n'est pas ouverte";
        return false;
    }
    
    // Calculer les bénéfices avant l'insertion
    calculerBenefices();
    
    // Calculer la TVA (20% des bénéfices)
    tva = benefices * 0.20;
    
    QSqlQuery query(db);
    query.prepare("INSERT INTO FINANCES (REVENU, BENEFICES, DELAI, MODEPAIMENT, STATUT, DEPENSE, TVA) "
                  "VALUES (:revenu, :benefices, :delai, :modePaiment, :statut, :depense, :tva)");
    
    query.bindValue(":revenu", revenu);
    query.bindValue(":benefices", benefices);
    query.bindValue(":delai", delai);
    // Utiliser NULL si la chaîne est vide, sinon utiliser la valeur
    query.bindValue(":modePaiment", modePaiment.isEmpty() ? QVariant(QVariant::String) : modePaiment);
    query.bindValue(":statut", statut.isEmpty() ? QVariant(QVariant::String) : statut);
    query.bindValue(":depense", depense);
    query.bindValue(":tva", tva);
    
    if (query.exec()) {
        qDebug() << "Enregistrement ajouté avec succès";
        return true;
    } else {
        qDebug() << "Erreur lors de l'ajout:" << query.lastError().text();
        return false;
    }
}

// Read - Afficher tous les enregistrements
QSqlQuery finances::afficher()
{
    QSqlQuery query;
    
    // Vérifier que la base de données est ouverte
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Erreur: La base de données n'est pas ouverte";
        return query;
    }
    
    query = QSqlQuery(db);
    // Calculer le délai en jours (SYSDATE - DELAI) et inverser l'ordre : Date puis Délai
    // Utiliser ABS() pour s'assurer que le délai est toujours positif (nombre de jours depuis la date)
    // Ordre des colonnes: ROWID, REVENU, DEPENSE, BENEFICES, TVA, DATE (DELAI), DELAI (jours), MODEPAIMENT, STATUT
    query.prepare("SELECT ROWID, REVENU, DEPENSE, BENEFICES, TVA, DELAI as DATE_ENTREE, "
                  "ABS(ROUND(SYSDATE - DELAI)) as DELAI_JOURS, MODEPAIMENT, STATUT "
                  "FROM FINANCES ORDER BY DELAI DESC");
    
    if (!query.exec()) {
        qDebug() << "Erreur lors de la récupération des données:" << query.lastError().text();
    }
    
    return query;
}

// Update - Modifier un enregistrement
bool finances::modifier(const QString &rowId)
{
    // Vérifier que la base de données est ouverte
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Erreur: La base de données n'est pas ouverte";
        return false;
    }
    
    if (rowId.isEmpty()) {
        qDebug() << "Erreur: ROWID est vide";
        return false;
    }
    
    // Calculer les bénéfices avant la mise à jour
    calculerBenefices();
    
    // Calculer la TVA (20% des bénéfices)
    tva = benefices * 0.20;
    
    QSqlQuery query(db);
    // Utiliser ROWID pour Oracle - CHARTOROWID() convertit la chaîne en type ROWID
    query.prepare("UPDATE FINANCES SET REVENU=:revenu, BENEFICES=:benefices, DELAI=:delai, "
                  "MODEPAIMENT=:modePaiment, STATUT=:statut, DEPENSE=:depense, TVA=:tva WHERE ROWID=CHARTOROWID(:id)");
    
    query.bindValue(":id", rowId);
    query.bindValue(":revenu", revenu);
    query.bindValue(":benefices", benefices);
    query.bindValue(":delai", delai);
    // Utiliser NULL si la chaîne est vide, sinon utiliser la valeur
    query.bindValue(":modePaiment", modePaiment.isEmpty() ? QVariant(QVariant::String) : modePaiment);
    query.bindValue(":statut", statut.isEmpty() ? QVariant(QVariant::String) : statut);
    query.bindValue(":depense", depense);
    query.bindValue(":tva", tva);
    
    if (query.exec()) {
        qDebug() << "Enregistrement modifié avec succès";
        return true;
    } else {
        qDebug() << "Erreur lors de la modification:" << query.lastError().text();
        return false;
    }
}

// Sauvegarder dans l'historique avant suppression
bool finances::sauvegarderDansHistorique(const QString &rowId)
{
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Erreur: La base de données n'est pas ouverte";
        return false;
    }
    
    if (rowId.isEmpty()) {
        qDebug() << "Erreur: ROWID est vide";
        return false;
    }
    
    // Vérifier si la table existe déjà
    QSqlQuery checkTableQuery(db);
    checkTableQuery.prepare("SELECT COUNT(*) FROM USER_TABLES WHERE TABLE_NAME = 'FINANCES_HISTORIQUE'");
    bool tableExists = false;
    if (checkTableQuery.exec() && checkTableQuery.next()) {
        tableExists = (checkTableQuery.value(0).toInt() > 0);
    }
    
    // Créer la table si elle n'existe pas
    if (!tableExists) {
        QSqlQuery createQuery(db);
        QString createTableSQL = 
            "CREATE TABLE FINANCES_HISTORIQUE ("
            "ID NUMBER PRIMARY KEY,"
            "REVENU NUMBER(10,2),"
            "DEPENSE NUMBER(10,2),"
            "BENEFICES NUMBER(10,2),"
            "TVA NUMBER(10,2),"
            "DELAI DATE,"
            "MODEPAIMENT VARCHAR2(50),"
            "STATUT VARCHAR2(50),"
            "DATE_SUPPRESSION TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
            "ROWID_ORIGINAL VARCHAR2(50))";
        createQuery.exec(createTableSQL);
    }
    
    // Vérifier si la séquence existe
    QSqlQuery checkSeqQuery(db);
    checkSeqQuery.prepare("SELECT COUNT(*) FROM USER_SEQUENCES WHERE SEQUENCE_NAME = 'SEQ_FINANCES_HISTORIQUE'");
    bool sequenceExists = false;
    if (checkSeqQuery.exec() && checkSeqQuery.next()) {
        sequenceExists = (checkSeqQuery.value(0).toInt() > 0);
    }
    
    // Créer la séquence si elle n'existe pas
    if (!sequenceExists) {
        QSqlQuery createSeqQuery(db);
        QString createSeqSQL = "CREATE SEQUENCE SEQ_FINANCES_HISTORIQUE START WITH 1 INCREMENT BY 1";
        if (!createSeqQuery.exec(createSeqSQL)) {
            qDebug() << "Erreur lors de la création de la séquence:" << createSeqQuery.lastError().text();
            // Vérifier à nouveau si la séquence existe maintenant (peut-être créée entre-temps)
            QSqlQuery recheckQuery(db);
            recheckQuery.prepare("SELECT COUNT(*) FROM USER_SEQUENCES WHERE SEQUENCE_NAME = 'SEQ_FINANCES_HISTORIQUE'");
            if (recheckQuery.exec() && recheckQuery.next()) {
                sequenceExists = (recheckQuery.value(0).toInt() > 0);
            }
            if (!sequenceExists) {
                qDebug() << "Impossible de créer la séquence, utilisation d'une approche alternative";
            }
        } else {
            sequenceExists = true;
            qDebug() << "Séquence SEQ_FINANCES_HISTORIQUE créée avec succès";
        }
    }
    
    // Récupérer les données de la transaction à supprimer
    QSqlQuery selectQuery(db);
    selectQuery.prepare("SELECT REVENU, DEPENSE, BENEFICES, TVA, DELAI, MODEPAIMENT, STATUT "
                       "FROM FINANCES WHERE ROWID=CHARTOROWID(:id)");
    selectQuery.bindValue(":id", rowId);
    
    if (!selectQuery.exec() || !selectQuery.next()) {
        qDebug() << "Erreur lors de la récupération des données pour l'historique:" << selectQuery.lastError().text();
        return false;
    }
    
    double revenu = selectQuery.value(0).toDouble();
    double depense = selectQuery.value(1).toDouble();
    double benefices = selectQuery.value(2).toDouble();
    double tva = selectQuery.value(3).toDouble();
    QDate delai = selectQuery.value(4).toDate();
    QString modePaiment = selectQuery.value(5).toString();
    QString statut = selectQuery.value(6).toString();
    
    // Vérifier une dernière fois si la séquence existe avant l'insertion
    QSqlQuery finalCheckQuery(db);
    finalCheckQuery.prepare("SELECT COUNT(*) FROM USER_SEQUENCES WHERE SEQUENCE_NAME = 'SEQ_FINANCES_HISTORIQUE'");
    bool finalSequenceExists = false;
    if (finalCheckQuery.exec() && finalCheckQuery.next()) {
        finalSequenceExists = (finalCheckQuery.value(0).toInt() > 0);
    }
    
    // Insérer dans l'historique
    QSqlQuery insertQuery(db);
    
    // Si la séquence existe, l'utiliser, sinon calculer le prochain ID manuellement
    if (finalSequenceExists) {
        insertQuery.prepare("INSERT INTO FINANCES_HISTORIQUE (ID, REVENU, DEPENSE, BENEFICES, TVA, DELAI, "
                           "MODEPAIMENT, STATUT, ROWID_ORIGINAL) "
                           "VALUES (SEQ_FINANCES_HISTORIQUE.NEXTVAL, :revenu, :depense, :benefices, :tva, "
                           ":delai, :modePaiment, :statut, :rowId)");
        qDebug() << "Utilisation de la séquence SEQ_FINANCES_HISTORIQUE.NEXTVAL";
    } else {
        // Approche alternative : calculer le prochain ID
        QSqlQuery maxIdQuery(db);
        maxIdQuery.prepare("SELECT NVL(MAX(ID), 0) + 1 FROM FINANCES_HISTORIQUE");
        int nextId = 1;
        if (maxIdQuery.exec() && maxIdQuery.next()) {
            nextId = maxIdQuery.value(0).toInt();
        }
        qDebug() << "Utilisation de l'approche alternative avec ID calculé:" << nextId;
        insertQuery.prepare("INSERT INTO FINANCES_HISTORIQUE (ID, REVENU, DEPENSE, BENEFICES, TVA, DELAI, "
                           "MODEPAIMENT, STATUT, ROWID_ORIGINAL) "
                           "VALUES (:id, :revenu, :depense, :benefices, :tva, "
                           ":delai, :modePaiment, :statut, :rowId)");
        insertQuery.bindValue(":id", nextId);
    }
    
    insertQuery.bindValue(":revenu", revenu);
    insertQuery.bindValue(":depense", depense);
    insertQuery.bindValue(":benefices", benefices);
    insertQuery.bindValue(":tva", tva);
    insertQuery.bindValue(":delai", delai);
    insertQuery.bindValue(":modePaiment", modePaiment.isEmpty() ? QVariant(QVariant::String) : modePaiment);
    insertQuery.bindValue(":statut", statut.isEmpty() ? QVariant(QVariant::String) : statut);
    insertQuery.bindValue(":rowId", rowId);
    
    if (insertQuery.exec()) {
        qDebug() << "Transaction sauvegardée dans l'historique";
        return true;
    } else {
        qDebug() << "Erreur lors de la sauvegarde dans l'historique:" << insertQuery.lastError().text();
        return false;
    }
}

// Delete - Supprimer un enregistrement
bool finances::supprimer(const QString &rowId)
{
    // Vérifier que la base de données est ouverte
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Erreur: La base de données n'est pas ouverte";
        return false;
    }
    
    if (rowId.isEmpty()) {
        qDebug() << "Erreur: ROWID est vide";
        return false;
    }
    
    // Sauvegarder dans l'historique avant de supprimer
    if (!sauvegarderDansHistorique(rowId)) {
        qDebug() << "Attention: Impossible de sauvegarder dans l'historique, suppression annulée";
        return false;
    }
    
    QSqlQuery query(db);
    // Utiliser ROWID pour Oracle - CHARTOROWID() convertit la chaîne en type ROWID
    query.prepare("DELETE FROM FINANCES WHERE ROWID=CHARTOROWID(:id)");
    query.bindValue(":id", rowId);
    
    if (query.exec()) {
        qDebug() << "Enregistrement supprimé avec succès";
        return true;
    } else {
        qDebug() << "Erreur lors de la suppression:" << query.lastError().text();
        return false;
    }
}

// Rechercher - Rechercher des enregistrements selon un critère
QSqlQuery finances::rechercher(QString critere)
{
    QSqlQuery query;
    
    // Vérifier que la base de données est ouverte
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Erreur: La base de données n'est pas ouverte";
        return query;
    }
    
    query = QSqlQuery(db);
    // Sélectionner explicitement les colonnes avec calcul du délai en jours et ordre inversé : Date puis Délai
    // Utiliser ABS() pour s'assurer que le délai est toujours positif
    query.prepare("SELECT ROWID, REVENU, DEPENSE, BENEFICES, TVA, DELAI as DATE_ENTREE, "
                  "ABS(ROUND(SYSDATE - DELAI)) as DELAI_JOURS, MODEPAIMENT, STATUT "
                  "FROM FINANCES WHERE "
                  "REVENU LIKE :critere OR "
                  "BENEFICES LIKE :critere OR "
                  "MODEPAIMENT LIKE :critere OR "
                  "STATUT LIKE :critere OR "
                  "DEPENSE LIKE :critere "
                  "ORDER BY DELAI DESC");
    
    QString searchPattern = "%" + critere + "%";
    query.bindValue(":critere", searchPattern);
    
    if (!query.exec()) {
        qDebug() << "Erreur lors de la recherche:" << query.lastError().text();
    }
    
    return query;
}

// Calculer les bénéfices (Revenu - Dépense)
bool finances::calculerBenefices()
{
    benefices = revenu - depense;
    return true;
}
