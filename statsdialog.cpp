#include "statsdialog.h"
#include <QDebug>
#include <QMessageBox>
#include <QPushButton>
#include <QPainter>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QFont>
#include <QSqlError>

StatsDialog::StatsDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("📊 Statistiques des Transactions");
    setMinimumSize(900, 600);
    setModal(true);
    
    // Créer le layout principal
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    
    // Titre
    QLabel *titleLabel = new QLabel("📊 Statistiques des Transactions", this);
    titleLabel->setStyleSheet("font-size: 20px; font-weight: bold; color: #2c3e50; padding: 10px;");
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);
    
    // Layout horizontal pour les deux graphiques
    QHBoxLayout *chartsLayout = new QHBoxLayout();
    
    // Graphique Statut
    QPieSeries *statutSeries = createStatutSeries();
    QChart *statutChart = createChart(statutSeries, "Répartition par Statut");
    QChartView *statutChartView = new QChartView(statutChart, this);
    statutChartView->setRenderHint(QPainter::Antialiasing);
    statutChartView->setMinimumSize(400, 400);
    
    // Graphique Mode de Paiement
    QPieSeries *modePaiementSeries = createModePaiementSeries();
    QChart *modePaiementChart = createChart(modePaiementSeries, "Répartition par Mode de Paiement");
    QChartView *modePaiementChartView = new QChartView(modePaiementChart, this);
    modePaiementChartView->setRenderHint(QPainter::Antialiasing);
    modePaiementChartView->setMinimumSize(400, 400);
    
    // Ajouter les graphiques au layout
    chartsLayout->addWidget(statutChartView);
    chartsLayout->addWidget(modePaiementChartView);
    
    mainLayout->addLayout(chartsLayout);
    
    // Bouton de fermeture
    QPushButton *closeButton = new QPushButton("Fermer", this);
    closeButton->setStyleSheet("QPushButton { background-color: #3498db; color: white; padding: 10px 30px; border-radius: 5px; font-weight: bold; }"
                               "QPushButton:hover { background-color: #2980b9; }");
    connect(closeButton, &QPushButton::clicked, this, &QDialog::accept);
    mainLayout->addWidget(closeButton, 0, Qt::AlignCenter);
}

StatsDialog::~StatsDialog()
{
}

QPieSeries* StatsDialog::createStatutSeries()
{
    QPieSeries *series = new QPieSeries();
    
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Base de données non connectée";
        return series;
    }
    
    // Requête pour compter les transactions par statut
    QSqlQuery query(db);
    query.prepare("SELECT STATUT, COUNT(*) as COUNT FROM FINANCES WHERE STATUT IS NOT NULL GROUP BY STATUT");
    
    if (!query.exec()) {
        qDebug() << "Erreur lors de la requête statut:" << query.lastError().text();
        return series;
    }
    
    // Couleurs pour les différents statuts
    QList<QColor> colors = {
        QColor("#3498db"),  // Bleu pour "En attente"
        QColor("#2ecc71"),  // Vert pour "Clôturé"
        QColor("#e74c3c"),  // Rouge pour "En retard"
        QColor("#f39c12"),  // Orange pour autres
        QColor("#9b59b6")  // Violet pour autres
    };
    
    int colorIndex = 0;
    while (query.next()) {
        QString statut = query.value(0).toString();
        int count = query.value(1).toInt();
        
        if (!statut.isEmpty()) {
            QPieSlice *slice = series->append(statut, count);
            slice->setLabel(statut + " (" + QString::number(count) + ")");
            slice->setLabelVisible(true);
            slice->setBrush(colors[colorIndex % colors.size()]);
            colorIndex++;
        }
    }
    
    // Si aucune donnée, ajouter un message
    if (series->count() == 0) {
        QPieSlice *slice = series->append("Aucune donnée", 1);
        slice->setLabelVisible(false);
        slice->setBrush(QColor("#95a5a6"));
    }
    
    return series;
}

QPieSeries* StatsDialog::createModePaiementSeries()
{
    QPieSeries *series = new QPieSeries();
    
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Base de données non connectée";
        return series;
    }
    
    // Requête pour compter les transactions par mode de paiement
    QSqlQuery query(db);
    query.prepare("SELECT MODEPAIMENT, COUNT(*) as COUNT FROM FINANCES WHERE MODEPAIMENT IS NOT NULL GROUP BY MODEPAIMENT");
    
    if (!query.exec()) {
        qDebug() << "Erreur lors de la requête mode paiement:" << query.lastError().text();
        return series;
    }
    
    // Couleurs pour les différents modes de paiement
    QList<QColor> colors = {
        QColor("#5dade2"),  // Bleu clair
        QColor("#52be80"),  // Vert clair
        QColor("#f4d03f"),  // Jaune
        QColor("#ec7063"),  // Rouge clair
        QColor("#af7ac5"),  // Violet clair
        QColor("#85c1e9"),  // Bleu très clair
        QColor("#58d68d")   // Vert très clair
    };
    
    int colorIndex = 0;
    while (query.next()) {
        QString modePaiement = query.value(0).toString();
        int count = query.value(1).toInt();
        
        if (!modePaiement.isEmpty()) {
            QPieSlice *slice = series->append(modePaiement, count);
            slice->setLabel(modePaiement + " (" + QString::number(count) + ")");
            slice->setLabelVisible(true);
            slice->setBrush(colors[colorIndex % colors.size()]);
            colorIndex++;
        }
    }
    
    // Si aucune donnée, ajouter un message
    if (series->count() == 0) {
        QPieSlice *slice = series->append("Aucune donnée", 1);
        slice->setLabelVisible(false);
        slice->setBrush(QColor("#95a5a6"));
    }
    
    return series;
}

QChart* StatsDialog::createChart(QPieSeries *series, const QString &title)
{
    QChart *chart = new QChart();
    chart->addSeries(series);
    chart->setTitle(title);
    chart->setTitleFont(QFont("Arial", 14, QFont::Bold));
    chart->legend()->setAlignment(Qt::AlignRight);
    chart->legend()->setFont(QFont("Arial", 10));
    chart->setAnimationOptions(QChart::SeriesAnimations);
    
    return chart;
}

