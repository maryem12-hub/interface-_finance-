#ifndef CONNECTION_H
#define CONNECTION_H
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStringList>

class Connection
{
public:
    Connection();
    bool createconnect();
    static bool initializeHistoriqueTable();  // Initialiser la table d'historique
    
private:
    QStringList getOracleDriversFromRegistry(); // Obtenir les drivers Oracle depuis le registre
};

#endif // CONNECTION_H
