#include "connection.h"
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QDebug>
#include <QStringList>
#include <QProcess>
#include <QSettings>
#include <windows.h>

Connection::Connection()
{
}

// Fonction pour obtenir le nom exact du driver Oracle depuis le registre Windows
QStringList Connection::getOracleDriversFromRegistry()
{
    QStringList drivers;
    
    // Chemin dans le registre pour les drivers ODBC Oracle (64-bit)
    // Pour Qt 64-bit, on lit directement depuis SOFTWARE (pas WOW6432Node)
    QString registryPath = "HKEY_LOCAL_MACHINE\\SOFTWARE\\ODBC\\ODBCINST.INI";
    
    QSettings settings(registryPath, QSettings::NativeFormat);
    QStringList allSections = settings.childGroups();
    
    // Parcourir toutes les sections (chaque section est un driver)
    for (const QString &section : allSections) {
        if (section.contains("Oracle", Qt::CaseInsensitive)) {
            settings.beginGroup(section);
            // Vérifier que c'est bien un driver (contient "Driver" ou "Setup")
            QStringList keys = settings.allKeys();
            bool isDriver = false;
            for (const QString &key : keys) {
                if (key.contains("Driver", Qt::CaseInsensitive) || 
                    key.contains("Setup", Qt::CaseInsensitive)) {
                    isDriver = true;
                    break;
                }
            }
            if (isDriver && !drivers.contains(section)) {
                drivers.append(section);
                qDebug() << "Driver Oracle trouvé:" << section;
            }
            settings.endGroup();
        }
    }
    
    // Si aucun driver trouvé en 64-bit, essayer aussi en 32-bit (pour diagnostic)
    if (drivers.isEmpty()) {
        registryPath = "HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\ODBC\\ODBCINST.INI";
        QSettings settings32(registryPath, QSettings::NativeFormat);
        QStringList allSections32 = settings32.childGroups();
        
        for (const QString &section : allSections32) {
            if (section.contains("Oracle", Qt::CaseInsensitive)) {
                if (!drivers.contains(section)) {
                    drivers.append(section);
                    qDebug() << "Driver Oracle trouvé (32-bit):" << section;
                }
            }
        }
    }
    
    return drivers;
}

bool Connection::createconnect()
{
    // Supprimer toute connexion existante qui pourrait être en état d'erreur
    if (QSqlDatabase::contains("qt_sql_default_connection")) {
        QSqlDatabase::removeDatabase("qt_sql_default_connection");
        qDebug() << "Ancienne connexion supprimée";
    }

    // Créer une nouvelle connexion
    QSqlDatabase db = QSqlDatabase::addDatabase("QODBC", "qt_sql_default_connection");
    
    // Identifiants Oracle (du code)
    QString dsn = "PROJET2A";
    QString username = "maryem";
    QString password = "123456";
    QString serviceName = "XE"; // Nom du service Oracle

    // Lister les drivers ODBC disponibles pour diagnostic
    QStringList availableDrivers = QSqlDatabase::drivers();
    qDebug() << "Drivers Qt disponibles:" << availableDrivers;
    
    // Obtenir les drivers Oracle depuis le registre
    QStringList oracleDrivers = getOracleDriversFromRegistry();
    qDebug() << "Drivers Oracle trouvés dans le registre:" << oracleDrivers;
    
    bool test = false;
    QString lastError;

    // Méthode 1: Essayer avec le DSN simple (format le plus basique)
    db.setDatabaseName(dsn);
    db.setUserName(username);
    db.setPassword(password);
    
    qDebug() << "Tentative 1: DSN simple -" << dsn;
    if (db.open()) {
        test = true;
        qDebug() << "✓ Connexion réussie avec DSN:" << dsn;
    } else {
        lastError = db.lastError().text();
        qDebug() << "✗ Échec DSN simple:" << lastError;
        
        // IMPORTANT: Ne pas fermer ici, créer une nouvelle connexion
        QSqlDatabase::removeDatabase("qt_sql_default_connection");
        db = QSqlDatabase::addDatabase("QODBC", "qt_sql_default_connection");
        
        // Méthode 2: Essayer avec chaîne de connexion DSN complète (format standard)
        QString connStr1 = QString("DSN=%1;Uid=%2;Pwd=%3;").arg(dsn).arg(username).arg(password);
        db.setDatabaseName(connStr1);
        db.setUserName("");
        db.setPassword("");
        
        qDebug() << "Tentative 2: Chaîne DSN complète";
        if (db.open()) {
            test = true;
            qDebug() << "✓ Connexion réussie avec chaîne DSN complète";
        } else {
            lastError = db.lastError().text();
            qDebug() << "✗ Échec chaîne DSN:" << lastError;
            
            // Créer une nouvelle connexion
            QSqlDatabase::removeDatabase("qt_sql_default_connection");
            db = QSqlDatabase::addDatabase("QODBC", "qt_sql_default_connection");
            
            // Méthode 3: Essayer avec les drivers Oracle trouvés dans le registre
            if (!oracleDrivers.isEmpty()) {
                qDebug() << "Tentative 3: Utilisation des drivers Oracle du registre";
                bool connected = false;
                
                for (const QString &driver : oracleDrivers) {
                    // Format 1: Avec DSN
                    QString connStr = QString("Driver={%1};DSN=%2;Uid=%3;Pwd=%4;")
                                      .arg(driver)
                                      .arg(dsn)
                                      .arg(username)
                                      .arg(password);
                    
                    db.setDatabaseName(connStr);
                    db.setUserName("");
                    db.setPassword("");
                    
                    qDebug() << "  Essai avec driver:" << driver << "(avec DSN)";
                    if (db.open()) {
                        test = true;
                        connected = true;
                        qDebug() << "✓ Connexion réussie avec driver:" << driver;
                        break;
                    } else {
                        qDebug() << "  ✗ Échec:" << db.lastError().text();
                        QSqlDatabase::removeDatabase("qt_sql_default_connection");
                        db = QSqlDatabase::addDatabase("QODBC", "qt_sql_default_connection");
                    }
                    
                    // Format 2: Direct avec service name (sans DSN)
                    QString connStr2 = QString("Driver={%1};Dbq=%2;Uid=%3;Pwd=%4;")
                                       .arg(driver)
                                       .arg(serviceName)
                                       .arg(username)
                                       .arg(password);
                    
                    db.setDatabaseName(connStr2);
                    db.setUserName("");
                    db.setPassword("");
                    
                    qDebug() << "  Essai avec driver:" << driver << "(direct, service=" << serviceName << ")";
                    if (db.open()) {
                        test = true;
                        connected = true;
                        qDebug() << "✓ Connexion réussie avec driver direct:" << driver;
                        break;
                    } else {
                        qDebug() << "  ✗ Échec:" << db.lastError().text();
                        QSqlDatabase::removeDatabase("qt_sql_default_connection");
                        db = QSqlDatabase::addDatabase("QODBC", "qt_sql_default_connection");
                    }
                }
                
                if (!connected) {
                    // Méthode 4: Essayer avec liste de drivers standards
                    QStringList standardDrivers = {
                        "Oracle dans OraClient19Home1",
                        "Oracle dans OraDB21Home1",
                        "Oracle dans OraDB18Home1",
                        "Oracle dans Instant Client 21_1",
                        "Oracle dans Instant Client 19_1",
                        "Oracle dans Instant Client 18_1",
                        "Oracle dans OraClient12Home1",
                        "Oracle dans OraClient11g_home1",
                        "Oracle ODBC Driver",
                        "Oracle"
                    };
                    
                    for (const QString &driver : standardDrivers) {
                        // Essayer avec DSN
                        QString connStr = QString("Driver={%1};DSN=%2;Uid=%3;Pwd=%4;")
                                          .arg(driver)
                                          .arg(dsn)
                                          .arg(username)
                                          .arg(password);
                        
                        db.setDatabaseName(connStr);
                        db.setUserName("");
                        db.setPassword("");
                        
                        qDebug() << "Tentative 4: Driver standard" << driver << "(avec DSN)";
                        if (db.open()) {
                            test = true;
                            qDebug() << "✓ Connexion réussie avec driver standard:" << driver;
                            break;
                        } else {
                            qDebug() << "✗ Échec:" << db.lastError().text();
                            QSqlDatabase::removeDatabase("qt_sql_default_connection");
                            db = QSqlDatabase::addDatabase("QODBC", "qt_sql_default_connection");
                        }
                        
                        // Essayer sans DSN
                        QString connStr2 = QString("Driver={%1};Dbq=%2;Uid=%3;Pwd=%4;")
                                           .arg(driver)
                                           .arg(serviceName)
                                           .arg(username)
                                           .arg(password);
                        
                        db.setDatabaseName(connStr2);
                        db.setUserName("");
                        db.setPassword("");
                        
                        qDebug() << "Tentative 4: Driver standard" << driver << "(direct)";
                        if (db.open()) {
                            test = true;
                            qDebug() << "✓ Connexion réussie avec driver standard direct:" << driver;
                            break;
                        } else {
                            qDebug() << "✗ Échec:" << db.lastError().text();
                            QSqlDatabase::removeDatabase("qt_sql_default_connection");
                            db = QSqlDatabase::addDatabase("QODBC", "qt_sql_default_connection");
                        }
                    }
                }
            } else {
                // Si aucun driver Oracle trouvé, essayer les drivers standards
                qDebug() << "Aucun driver Oracle trouvé dans le registre, essai avec drivers standards";
                QStringList standardDrivers = {
                    "Oracle dans OraClient19Home1",
                    "Oracle dans OraDB21Home1",
                    "Oracle dans OraDB18Home1",
                    "Oracle dans Instant Client 21_1",
                    "Oracle dans Instant Client 19_1",
                    "Oracle dans Instant Client 18_1"
                };
                
                for (const QString &driver : standardDrivers) {
                    QString connStr = QString("Driver={%1};DSN=%2;Uid=%3;Pwd=%4;")
                                      .arg(driver)
                                      .arg(dsn)
                                      .arg(username)
                                      .arg(password);
                    
                    db.setDatabaseName(connStr);
                    db.setUserName("");
                    db.setPassword("");
                    
                    qDebug() << "Essai driver standard:" << driver;
                    if (db.open()) {
                        test = true;
                        qDebug() << "✓ Connexion réussie avec:" << driver;
                        break;
                    } else {
                        qDebug() << "✗ Échec:" << db.lastError().text();
                        QSqlDatabase::removeDatabase("qt_sql_default_connection");
                        db = QSqlDatabase::addDatabase("QODBC", "qt_sql_default_connection");
                    }
                }
            }
        }
    }

    // Si toutes les tentatives ont échoué, afficher un diagnostic complet
    if (!test) {
        qDebug() << "\n=== DIAGNOSTIC DE CONNEXION ===";
        qDebug() << "Dernière erreur:" << lastError;
        qDebug() << "DSN utilisé:" << dsn;
        qDebug() << "Username:" << username;
        qDebug() << "Service Name:" << serviceName;
        qDebug() << "Drivers Qt disponibles:" << availableDrivers;
        qDebug() << "Drivers Oracle trouvés:" << oracleDrivers;
        qDebug() << "===============================\n";
    }

    // Initialiser la table historique si la connexion marche
    if (test) {
        initializeHistoriqueTable();
    }

    return test;
}

bool Connection::initializeHistoriqueTable()
{
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Base de données non connectée";
        return false;
    }

    QSqlQuery query(db);

    // Vérifie si la table existe
    query.prepare("SELECT COUNT(*) FROM USER_TABLES WHERE TABLE_NAME = 'FINANCES_HISTORIQUE'");
    bool tableExists = false;
    if (query.exec() && query.next()) {
        tableExists = (query.value(0).toInt() > 0);
    }

    // Crée la table si elle n'existe pas
    if (!tableExists) {
        QString createTableSQL =
            "CREATE TABLE FINANCES_HISTORIQUE ("
            "ID NUMBER PRIMARY KEY, "
            "REVENU NUMBER(10,2), "
            "DEPENSE NUMBER(10,2), "
            "BENEFICES NUMBER(10,2), "
            "TVA NUMBER(10,2), "
            "DELAI DATE, "
            "MODEPAIMENT VARCHAR2(50), "
            "STATUT VARCHAR2(50), "
            "DATE_SUPPRESSION TIMESTAMP DEFAULT CURRENT_TIMESTAMP, "
            "ROWID_ORIGINAL VARCHAR2(50))";

        if (!query.exec(createTableSQL)) {
            qDebug() << "Erreur lors de la création de la table historique:" << query.lastError().text();
        } else {
            qDebug() << "Table FINANCES_HISTORIQUE créée avec succès";
        }
    }

    // Vérifie si la séquence existe
    query.prepare("SELECT COUNT(*) FROM USER_SEQUENCES WHERE SEQUENCE_NAME = 'SEQ_FINANCES_HISTORIQUE'");
    bool sequenceExists = false;
    if (query.exec() && query.next()) {
        sequenceExists = (query.value(0).toInt() > 0);
    }

    // Crée la séquence si nécessaire
    if (!sequenceExists) {
        QString createSeqSQL = "CREATE SEQUENCE SEQ_FINANCES_HISTORIQUE START WITH 1 INCREMENT BY 1";
        if (!query.exec(createSeqSQL)) {
            qDebug() << "Erreur lors de la création de la séquence:" << query.lastError().text();
            qDebug() << "Alternative: utiliser MAX(ID) + 1";
        } else {
            qDebug() << "Séquence SEQ_FINANCES_HISTORIQUE créée avec succès";
        }
    }

    return true;
}
