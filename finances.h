#ifndef FINANCES_H
#define FINANCES_H

#include <QString>
#include <QDate>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

class finances
{
private:
    int id;
    double revenu;
    double benefices;
    QDate delai;
    QString modePaiment;
    QString statut;
    double depense;
    double tva;

public:
    finances();
    finances(int id, double revenu, double benefices, QDate delai, QString modePaiment, QString statut, double depense);
    
    // Getters
    int getId() const;
    double getRevenu() const;
    double getBenefices() const;
    QDate getDelai() const;
    QString getModePaiment() const;
    QString getStatut() const;
    double getDepense() const;
    double getTva() const;
    
    // Setters
    void setId(int id);
    void setRevenu(double revenu);
    void setBenefices(double benefices);
    void setDelai(QDate delai);
    void setModePaiment(QString modePaiment);
    void setStatut(QString statut);
    void setDepense(double depense);
    void setTva(double tva);
    
    // CRUD Methods
    bool ajouter();  // Create
    bool modifier(const QString &rowId);  // Update - utilise ROWID (Oracle)
    bool supprimer(const QString &rowId);  // Delete - utilise ROWID (Oracle)
    bool sauvegarderDansHistorique(const QString &rowId);  // Sauvegarder dans l'historique avant suppression
    QSqlQuery afficher();  // Read all
    QSqlQuery rechercher(QString critere);  // Search
    bool calculerBenefices();  // Calculate benefits (revenu - depense)
};

#endif // FINANCES_H
