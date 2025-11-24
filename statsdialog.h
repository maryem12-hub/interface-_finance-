#ifndef STATSDIALOG_H
#define STATSDIALOG_H

#include <QDialog>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QPainter>

class StatsDialog : public QDialog
{
    Q_OBJECT

public:
    explicit StatsDialog(QWidget *parent = nullptr);
    ~StatsDialog();

private:
    QPieSeries* createStatutSeries();
    QPieSeries* createModePaiementSeries();
    QChart* createChart(QPieSeries *series, const QString &title);
};

#endif // STATSDIALOG_H

