#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "connection.h"
#include "finances.h"
#include "historiquedialog.h"
#include "alerteretarddialog.h"
#include <QMessageBox>
#include <QList>
#include <QSqlQuery>
#include <QSqlQueryModel>
#include <QSqlDatabase>
#include <QSqlError>
#include <QDebug>
#include <QDate>
#include <QModelIndexList>
#include <QTableView>
#include <QLineEdit>
#include <QComboBox>
#include <QSortFilterProxyModel>
#include <QHeaderView>
#include <cmath>
#include <QDoubleValidator>
#include <QValidator>
#include <QPalette>
#include <QPrinter>
#include <QPainter>
#include <QFileDialog>
#include <QStandardPaths>
#include <QDateTime>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QIcon>
#include <QPixmap>
#include <QPainter>
#include <QColor>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , sortRevenuAscending(false) // Par défaut, tri décroissant
{
    ui->setupUi(this);
    
    // Initialiser le modèle
    model = new QSqlQueryModel(this);
    
    // Rendre le champ bénéfices en lecture seule car il est calculé automatiquement
    if (ui->lineEditBenefices) {
        ui->lineEditBenefices->setReadOnly(true);
        // Optionnel: changer la couleur de fond pour indiquer qu'il est en lecture seule
        ui->lineEditBenefices->setStyleSheet("background-color: #f0f0f0;");
    }
    
    // Rendre le champ délai en lecture seule car il est calculé automatiquement
    if (ui->lineEditDelai) {
        ui->lineEditDelai->setReadOnly(true);
        // Optionnel: changer la couleur de fond pour indiquer qu'il est en lecture seule
        ui->lineEditDelai->setStyleSheet("background-color: #f0f0f0;");
    }
    
    // Rendre le champ TVA en lecture seule car il est calculé automatiquement
    if (ui->lineEditTva) {
        ui->lineEditTva->setReadOnly(true);
        // Optionnel: changer la couleur de fond pour indiquer qu'il est en lecture seule
        ui->lineEditTva->setStyleSheet("background-color: #f0f0f0;");
    }
    
    // Configurer les validateurs pour les champs numériques
    setupValidators();
    
    // Configurer le dateEdit
    // Permettre la sélection de n'importe quelle date, y compris les dates passées
    if (ui->dateEdit) {
        QDate currentDate = QDate::currentDate();
        ui->dateEdit->setDate(currentDate);
        // Permettre toutes les dates (pas de restriction minimum)
        ui->dateEdit->setMinimumDate(QDate(1900, 1, 1));
        ui->dateEdit->setCalendarPopup(true);
        
        // Configurer une date maximum raisonnable
        ui->dateEdit->setMaximumDate(QDate(2100, 12, 31));
    }
    
    // Établir la connexion à la base de données
    Connection c;
    bool test = c.createconnect();
    
    if (test) {
        qDebug() << "Connexion réussie";
        refreshTable();
        // Vérifier les transactions en retard au démarrage
        verifierTransactionsEnRetard();
    } else {
        QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
        QSqlError error = db.lastError();
        QString errorMsg = QObject::tr("Impossible de se connecter à la base de données.\n\n")
                          + QObject::tr("Détails de l'erreur:\n")
                          + error.text() + "\n\n"
                          + QObject::tr("Vérifiez que:\n")
                          + QObject::tr("1. Le DSN ODBC 'PROJET2A' est configuré\n")
                          + QObject::tr("2. Le serveur de base de données Oracle est accessible\n")
                          + QObject::tr("3. Les identifiants sont corrects (maryem/123456)\n")
                          + QObject::tr("4. Le service Oracle (XE) est démarré");
        
        QMessageBox::critical(this, QObject::tr("Erreur de connexion"), errorMsg, QMessageBox::Ok);
    }
}

MainWindow::~MainWindow()
{
    delete ui;
    if (model) {
        delete model;
    }
}

// Helper Methods

void MainWindow::refreshTable()
{
    // Utiliser applyFilters() pour maintenir la cohérence avec les filtres actifs
    applyFilters();
}

void MainWindow::clearForm()
{
    if (ui->lineEditRevenu) {
        ui->lineEditRevenu->clear();
        // Réinitialiser le style à normal
        ui->lineEditRevenu->setStyleSheet("background-color: #bfe5ef; border: 2px solid #e1e8ed; border-radius: 10px; padding: 10px 15px;");
    }
    if (ui->lineEditDepenses) {
        ui->lineEditDepenses->clear();
        // Réinitialiser le style à normal
        ui->lineEditDepenses->setStyleSheet("background-color: #bfe5ef; border: 2px solid #e1e8ed; border-radius: 10px; padding: 10px 15px;");
    }
    if (ui->lineEditBenefices) ui->lineEditBenefices->clear();
    if (ui->lineEditTva) ui->lineEditTva->clear();
    if (ui->lineEditDelai) ui->lineEditDelai->clear();
    if (ui->dateEdit) {
        QDate currentDate = QDate::currentDate();
        ui->dateEdit->setDate(currentDate);
        // Permettre toutes les dates (pas de restriction minimum)
        ui->dateEdit->setMinimumDate(QDate(1900, 1, 1));
        // Réinitialiser le style à normal
        ui->dateEdit->setStyleSheet("background-color: #bfe5ef; border: 2px solid #e1e8ed; border-radius: 10px; padding: 10px 15px;");
    }
    if (ui->comboBoxModePaiement) ui->comboBoxModePaiement->setCurrentIndex(0);
    if (ui->comboBoxStatut) ui->comboBoxStatut->setCurrentIndex(0);
    selectedFinanceId.clear();
}

void MainWindow::updateFormFromSelection(const QModelIndex &index)
{
    if (!index.isValid()) return;
    
    int row = index.row();
    if (row < 0 || row >= model->rowCount()) return;
    
    // Récupérer les données de la ligne sélectionnée
    // Ordre des colonnes: ROWID(0), REVENU(1), DEPENSE(2), BENEFICES(3), TVA(4), DATE(5), DELAI_JOURS(6), MODEPAIMENT(7), STATUT(8)
    QModelIndex idIndex = model->index(row, 0); // Colonne 0 = ROWID
    selectedFinanceId = model->data(idIndex).toString();
    
    // Mettre à jour les champs du formulaire
    if (ui->lineEditRevenu) {
        QModelIndex revenuIndex = model->index(row, 1); // Colonne 1 = REVENU
        ui->lineEditRevenu->setText(model->data(revenuIndex).toString());
    }
    if (ui->lineEditDepenses) {
        QModelIndex depenseIndex = model->index(row, 2); // Colonne 2 = DEPENSE
        ui->lineEditDepenses->setText(model->data(depenseIndex).toString());
    }
    if (ui->lineEditBenefices) {
        QModelIndex beneficeIndex = model->index(row, 3); // Colonne 3 = BENEFICES
        ui->lineEditBenefices->setText(model->data(beneficeIndex).toString());
    }
    if (ui->lineEditTva) {
        QModelIndex tvaIndex = model->index(row, 4); // Colonne 4 = TVA
        ui->lineEditTva->setText(model->data(tvaIndex).toString());
    }
    if (ui->dateEdit) {
        QModelIndex dateIndex = model->index(row, 5); // Colonne 5 = DATE (DATE_ENTREE)
        QDate date = model->data(dateIndex).toDate();
        if (date.isValid()) {
            // Permettre toutes les dates (pas de restriction minimum)
            ui->dateEdit->setMinimumDate(QDate(1900, 1, 1));
            ui->dateEdit->setDate(date);
            // Le délai sera calculé automatiquement via le signal dateChanged
            // Le style sera mis à jour par on_dateEdit_dateChanged pour indiquer si la date est valide
        }
    }
    
    // Mettre à jour le délai depuis la colonne DELAI_JOURS si disponible
    if (ui->lineEditDelai && model->columnCount() > 6) {
        QModelIndex delaiIndex = model->index(row, 6); // Colonne 6 = DELAI_JOURS
        QVariant delaiValue = model->data(delaiIndex);
        if (delaiValue.isValid()) {
            int delaiJours = delaiValue.toInt();
            ui->lineEditDelai->setText(QString::number(delaiJours) + " jour(s)");
        }
    }
    
    // Mettre à jour le mode de paiement
    if (ui->comboBoxModePaiement) {
        QModelIndex modePaimentIndex = model->index(row, 7); // Colonne 7 = MODEPAIMENT
        QString modePaiment = model->data(modePaimentIndex).toString();
        // Trouver l'index correspondant dans le ComboBox
        int index = -1;
        for (int i = 0; i < ui->comboBoxModePaiement->count(); i++) {
            QString itemText = ui->comboBoxModePaiement->itemText(i);
            QString cleanText = itemText.replace("💳 ", "").replace("📝 ", "").replace("💵 ", "").trimmed();
            if (cleanText.compare(modePaiment, Qt::CaseInsensitive) == 0) {
                index = i;
                break;
            }
        }
        if (index >= 0) {
            ui->comboBoxModePaiement->setCurrentIndex(index);
        }
    }
    
    // Mettre à jour le statut
    if (ui->comboBoxStatut) {
        QModelIndex statutIndex = model->index(row, 8); // Colonne 8 = STATUT
        QString statut = model->data(statutIndex).toString();
        // Trouver l'index correspondant dans le ComboBox
        int index = -1;
        for (int i = 0; i < ui->comboBoxStatut->count(); i++) {
            QString itemText = ui->comboBoxStatut->itemText(i);
            QString cleanText = itemText.replace("⏳ ", "").replace("✅ ", "").replace("⚠️ ", "").trimmed();
            if (cleanText.compare(statut, Qt::CaseInsensitive) == 0) {
                index = i;
                break;
            }
        }
        if (index >= 0) {
            ui->comboBoxStatut->setCurrentIndex(index);
        }
    }
}

bool MainWindow::financeExists(const QString &rowId)
{
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        return false;
    }
    
    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM FINANCES WHERE ROWID = CHARTOROWID(:id)");
    query.bindValue(":id", rowId);
    
    if (query.exec() && query.next()) {
        return query.value(0).toInt() > 0;
    }
    return false;
}

void MainWindow::exportToPDF(const QModelIndexList &selectedIndexes)
{
    if (selectedIndexes.isEmpty()) {
        QMessageBox::warning(this, "Erreur", "Aucune ligne sélectionnée.");
        return;
    }
    
    // Récupérer la première ligne sélectionnée
    QModelIndex index = selectedIndexes.first();
    int row = index.row();
    
    // Récupérer les données de la ligne
    // Ordre des colonnes: ROWID(0), REVENU(1), DEPENSE(2), BENEFICES(3), TVA(4), DATE(5), DELAI_JOURS(6), MODEPAIMENT(7), STATUT(8)
    QString rowId = model->data(model->index(row, 0)).toString(); // ROWID
    double revenu = model->data(model->index(row, 1)).toDouble(); // REVENU
    double depense = model->data(model->index(row, 2)).toDouble(); // DEPENSE
    double benefices = model->data(model->index(row, 3)).toDouble(); // BENEFICES
    double tva = model->data(model->index(row, 4)).toDouble(); // TVA
    
    // Récupérer la date (peut être QDate ou QString selon le modèle)
    QDate date;
    QVariant dateVariant = model->data(model->index(row, 5));
    if (dateVariant.type() == QVariant::Date) {
        date = dateVariant.toDate();
    } else {
        // Essayer de parser la date depuis une chaîne
        QString dateStr = dateVariant.toString();
        date = QDate::fromString(dateStr, "dd/MM/yyyy");
        if (!date.isValid()) {
            date = QDate::fromString(dateStr, "yyyy-MM-dd");
        }
        if (!date.isValid()) {
            date = QDate::currentDate(); // Date par défaut si le parsing échoue
        }
    }
    
    QString modePaiement = model->data(model->index(row, 7)).toString(); // MODEPAIMENT
    QString statut = model->data(model->index(row, 8)).toString(); // STATUT
    
    // Demander où sauvegarder le fichier
    QString fileName = QFileDialog::getSaveFileName(this, 
        "Enregistrer la facture PDF", 
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + 
        "/Facture_" + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".pdf",
        "Fichiers PDF (*.pdf)");
    
    if (fileName.isEmpty()) {
        return; // L'utilisateur a annulé
    }
    
    // Créer le PDF
    QPrinter printer(QPrinter::HighResolution);
    printer.setOutputFormat(QPrinter::PdfFormat);
    printer.setOutputFileName(fileName);
    //printer.setPageSize(QPrinter::A4);
    //printer.setPageMargins(20, 20, 20, 20, QPrinter::Millimeter);
    printer.setResolution(96); // Résolution standard
    
    QPainter painter;
    if (!painter.begin(&printer)) {
        QMessageBox::critical(this, "Erreur", "Impossible de créer le fichier PDF.");
        return;
    }
    
    // Configuration du painter - s'assurer qu'aucune transformation n'est appliquée
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setRenderHint(QPainter::TextAntialiasing);
    painter.resetTransform(); // S'assurer qu'aucune transformation n'est active
    
    // Dimensions de la page en points (unité standard pour PDF)
    QRectF pageRect = printer.pageRect(QPrinter::Point);
    qreal pageWidth = pageRect.width();
    qreal pageHeight = pageRect.height();
    qreal margin = 50; // Marges en points
    qreal yPos = margin;
    qreal contentWidth = pageWidth - 2 * margin;
    
    // Couleurs
    QColor headerColor(52, 152, 219); // Bleu
    QColor lineColor(200, 200, 200);
    QColor textColor(44, 62, 80);
    
    // En-tête de la facture avec fond coloré
    QRectF headerRect(margin, yPos, contentWidth, 60);
    painter.setPen(Qt::NoPen);
    painter.setBrush(headerColor);
    painter.drawRoundedRect(headerRect, 5, 5);
    
    QFont headerFont("Arial", 28, QFont::Bold);
    painter.setFont(headerFont);
    painter.setPen(Qt::white);
    painter.drawText(headerRect, Qt::AlignLeft | Qt::AlignVCenter, "  FACTURE");
    
    QFont dateFont("Arial", 11);
    painter.setFont(dateFont);
    QString dateStr = "Date: " + QDate::currentDate().toString("dd/MM/yyyy");
    painter.drawText(headerRect, Qt::AlignRight | Qt::AlignVCenter, dateStr + "  ");
    
    yPos += 80;
    
    // Ligne de séparation
    painter.setPen(QPen(lineColor, 2));
    painter.drawLine(margin, yPos, pageWidth - margin, yPos);
    yPos += 30;
    
    // Informations de la transaction dans un encadré
    QRectF infoRect(margin, yPos, contentWidth, 100);
    painter.setPen(QPen(lineColor, 1));
    painter.setBrush(QColor(245, 245, 245));
    painter.drawRoundedRect(infoRect, 5, 5);
    
    QFont labelFont("Arial", 10, QFont::Bold);
    QFont valueFont("Arial", 10);
    qreal infoY = yPos + 15;
    qreal labelWidth = 150;
    qreal valueX = margin + labelWidth + 20;
    qreal lineHeight = 25;
    
    painter.setFont(labelFont);
    painter.setPen(textColor);
    painter.drawText(QRectF(margin + 15, infoY, labelWidth, lineHeight), Qt::AlignLeft | Qt::AlignVCenter, "Date de transaction:");
    painter.setFont(valueFont);
    painter.drawText(QRectF(valueX, infoY, contentWidth - valueX + margin - 15, lineHeight), Qt::AlignLeft | Qt::AlignVCenter, date.toString("dd/MM/yyyy"));
    infoY += lineHeight;
    
    painter.setFont(labelFont);
    painter.drawText(QRectF(margin + 15, infoY, labelWidth, lineHeight), Qt::AlignLeft | Qt::AlignVCenter, "Mode de paiement:");
    painter.setFont(valueFont);
    painter.drawText(QRectF(valueX, infoY, contentWidth - valueX + margin - 15, lineHeight), Qt::AlignLeft | Qt::AlignVCenter, modePaiement.isEmpty() ? "N/A" : modePaiement);
    infoY += lineHeight;
    
    painter.setFont(labelFont);
    painter.drawText(QRectF(margin + 15, infoY, labelWidth, lineHeight), Qt::AlignLeft | Qt::AlignVCenter, "Statut:");
    painter.setFont(valueFont);
    painter.drawText(QRectF(valueX, infoY, contentWidth - valueX + margin - 15, lineHeight), Qt::AlignLeft | Qt::AlignVCenter, statut.isEmpty() ? "N/A" : statut);
    
    yPos += 120;
    
    // Tableau des détails
    QFont tableFont("Arial", 10);
    QFont tableHeaderFont("Arial", 11, QFont::Bold);
    QFontMetrics tableMetrics(tableFont);
    QFontMetrics tableHeaderMetrics(tableHeaderFont);
    qreal tableRowHeight = qMax(tableMetrics.height(), tableHeaderMetrics.height()) + 10;
    qreal descWidth = contentWidth * 0.65;
    qreal amountWidth = contentWidth * 0.35;
    qreal amountX = pageWidth - margin - amountWidth;
    qreal textPadding = 10;
    qreal rowTextBaseline = yPos + tableRowHeight / 2 + tableMetrics.ascent() / 2;
    
    // En-tête du tableau
    QRectF headerTableRect(margin, yPos, contentWidth, tableRowHeight);
    painter.setPen(Qt::NoPen);
    painter.setBrush(headerColor);
    painter.drawRoundedRect(headerTableRect, 3, 3);
    
    painter.setPen(Qt::white);
    painter.setFont(tableHeaderFont);
    painter.drawText(QRectF(margin + textPadding, yPos, descWidth - textPadding * 2, tableRowHeight), 
                     Qt::AlignLeft | Qt::AlignVCenter, "Description");
    painter.drawText(QRectF(amountX, yPos, amountWidth - textPadding, tableRowHeight), 
                     Qt::AlignRight | Qt::AlignVCenter, "Montant");
    
    yPos += tableRowHeight;
    
    // Fonction lambda pour dessiner une ligne du tableau
    auto drawTableRow = [&](const QString &label, const QString &value, bool isHighlighted = false) {
        QRectF rowRect(margin, yPos, contentWidth, tableRowHeight);
        painter.setPen(QPen(lineColor, 1));
        painter.setBrush(isHighlighted ? QColor(236, 240, 241) : Qt::white);
        painter.drawRect(rowRect);
        
        painter.setPen(textColor);
        if (isHighlighted) {
            painter.setFont(QFont("Arial", 10, QFont::Bold));
        } else {
            painter.setFont(tableFont);
        }
        painter.drawText(QRectF(margin + textPadding, yPos, descWidth - textPadding * 2, tableRowHeight), 
                         Qt::AlignLeft | Qt::AlignVCenter, label);
        painter.drawText(QRectF(amountX, yPos, amountWidth - textPadding, tableRowHeight), 
                         Qt::AlignRight | Qt::AlignVCenter, value);
        yPos += tableRowHeight;
    };
    
    // Lignes du tableau
    drawTableRow("Revenu", QString::number(revenu, 'f', 2) + " TND");
    drawTableRow("Dépenses", QString::number(depense, 'f', 2) + " TND");
    drawTableRow("Bénéfices", QString::number(benefices, 'f', 2) + " TND", true);
    drawTableRow("TVA (20%)", QString::number(tva, 'f', 2) + " TND");
    
    yPos += 20;
    
    // Ligne de séparation
    painter.setPen(QPen(lineColor, 2));
    painter.drawLine(margin, yPos, pageWidth - margin, yPos);
    yPos += 30;
    
    // Total
    double total = benefices;
    QRectF totalRect(margin, yPos, contentWidth, 55);
    painter.setPen(QPen(headerColor, 2));
    painter.setBrush(QColor(52, 152, 219, 20));
    painter.drawRoundedRect(totalRect, 5, 5);
    
    QFont totalFont("Arial", 16, QFont::Bold);
    painter.setFont(totalFont);
    painter.setPen(textColor);
    painter.drawText(QRectF(margin + 15, yPos, descWidth - 30, 55), 
                     Qt::AlignLeft | Qt::AlignVCenter, "TOTAL");
    painter.drawText(QRectF(amountX, yPos, amountWidth - 15, 55), 
                     Qt::AlignRight | Qt::AlignVCenter, QString::number(total, 'f', 2) + " TND");
    
    // Pied de page
    painter.setPen(QPen(lineColor, 1));
    painter.drawLine(margin, yPos, pageWidth - margin, yPos);
    yPos += 20;
    
    painter.setPen(textColor);
    QFont footerFont("Arial", 9);
    painter.setFont(footerFont);
    QString footerText = "Merci pour votre confiance !";
    QFontMetrics footerMetrics(footerFont);
    //qreal footerWidth = footerMetrics.width(footerText);
    //qreal footerX = margin + (contentWidth - footerWidth) / 2;
   // painter.drawText(footerX, yPos + footerMetrics.ascent(), footerText);
    
    painter.end();
    
    QMessageBox::information(this, "Succès", 
                           "La facture a été générée avec succès:\n" + fileName);
}

void MainWindow::updateStats()
{
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Impossible de calculer les statistiques: la base de données n'est pas connectée";
        return;
    }
    
    QSqlQuery query(db);
    query.prepare("SELECT SUM(REVENU), SUM(DEPENSE), SUM(BENEFICES) FROM FINANCES");
    
    if (query.exec() && query.next()) {
        double totalRevenu = query.value(0).toDouble();
        double totalDepense = query.value(1).toDouble();
        double totalBenefices = query.value(2).toDouble();
        
        qDebug() << "Statistiques - Revenu total:" << totalRevenu 
                 << "Dépense totale:" << totalDepense 
                 << "Bénéfices totaux:" << totalBenefices;
    }
}

void MainWindow::sortTable(const QString &order)
{
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Impossible de trier: la base de données n'est pas connectée";
        return;
    }
    
    QSqlQuery query(db);
    // Note: order doit être validé pour éviter les injections SQL
    // Pour l'instant, on accepte seulement certains ordres prédéfinis
    // Sélectionner explicitement les colonnes avec calcul du délai en jours
    // Utiliser ABS() pour s'assurer que le délai est toujours positif
    QString sql = "SELECT ROWID, REVENU, DEPENSE, BENEFICES, TVA, DELAI as DATE_ENTREE, "
                  "ABS(ROUND(SYSDATE - DELAI)) as DELAI_JOURS, MODEPAIMENT, STATUT "
                  "FROM FINANCES ORDER BY " + order;
    query.prepare(sql);
    
    if (query.exec()) {
        model->setQuery(query);
        
        // Attendre que le modèle soit prêt
        while (model->canFetchMore()) {
            model->fetchMore();
        }
        
        if (ui->tableView) {
            // Définir les en-têtes des colonnes - ordre inversé : Date puis Délai
            model->setHeaderData(0, Qt::Horizontal, "ID");
            model->setHeaderData(1, Qt::Horizontal, "Revenu");
            model->setHeaderData(2, Qt::Horizontal, "Dépenses");
            model->setHeaderData(3, Qt::Horizontal, "Bénéfices");
            model->setHeaderData(4, Qt::Horizontal, "Date");
            model->setHeaderData(5, Qt::Horizontal, "Délai (jours)");
            model->setHeaderData(6, Qt::Horizontal, "Mode de Paiement");
            model->setHeaderData(7, Qt::Horizontal, "Statut");
            
            ui->tableView->setModel(model);
            
            // Cacher la colonne ROWID (colonne 0)
            ui->tableView->hideColumn(0);
            
            // S'assurer que toutes les colonnes sont visibles (sauf ROWID)
            for (int i = 1; i < model->columnCount(); i++) {
                ui->tableView->showColumn(i);
            }
            
            // Ajuster la largeur des colonnes
            ui->tableView->horizontalHeader()->setStretchLastSection(true);
            ui->tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        }
    }
}

QModelIndexList MainWindow::getAllIndexes()
{
    QModelIndexList list;
    if (ui->tableView && model) {
        for (int i = 0; i < model->rowCount(); ++i) {
            list.append(model->index(i, 0));
        }
    }
    return list;
}

void MainWindow::calculateBenefices()
{
    if (!ui->lineEditRevenu || !ui->lineEditDepenses || !ui->lineEditBenefices) {
        return;
    }
    
    // Désactiver temporairement les signaux pour éviter les boucles infinies
    bool wasBlocked = ui->lineEditBenefices->blockSignals(true);
    bool wasBlockedTva = false;
    if (ui->lineEditTva) {
        wasBlockedTva = ui->lineEditTva->blockSignals(true);
    }
    
    QString revenuText = ui->lineEditRevenu->text().trimmed();
    QString depenseText = ui->lineEditDepenses->text().trimmed();
    
    // Si les champs sont vides, vider aussi le champ bénéfices et TVA
    if (revenuText.isEmpty() && depenseText.isEmpty()) {
        ui->lineEditBenefices->clear();
        if (ui->lineEditTva) ui->lineEditTva->clear();
        ui->lineEditBenefices->blockSignals(wasBlocked);
        if (ui->lineEditTva) ui->lineEditTva->blockSignals(wasBlockedTva);
        return;
    }
    
    bool ok1 = false, ok2 = false;
    double revenu = revenuText.toDouble(&ok1);
    double depense = depenseText.toDouble(&ok2);
    double benefices = 0.0;
    
    // Calculer les bénéfices en temps réel
        if (ok1 && ok2) {
        // Les deux valeurs sont valides
        benefices = revenu - depense;
        ui->lineEditBenefices->setText(QString::number(benefices, 'f', 2));
    } else if (ok1 && depenseText.isEmpty()) {
        // Seulement le revenu est saisi, les bénéfices = revenu
        benefices = revenu;
        ui->lineEditBenefices->setText(QString::number(benefices, 'f', 2));
    } else if (ok2 && revenuText.isEmpty()) {
        // Seulement la dépense est saisie, les bénéfices = -dépense
        benefices = -depense;
        ui->lineEditBenefices->setText(QString::number(benefices, 'f', 2));
    } else if (!ok1 && !ok2) {
        // Aucune valeur valide, vider le champ
        ui->lineEditBenefices->clear();
        if (ui->lineEditTva) ui->lineEditTva->clear();
        ui->lineEditBenefices->blockSignals(wasBlocked);
        if (ui->lineEditTva) ui->lineEditTva->blockSignals(wasBlockedTva);
        return;
    } else {
        // Une valeur est valide, calculer avec 0 pour l'autre
        benefices = (ok1 ? revenu : 0.0) - (ok2 ? depense : 0.0);
        ui->lineEditBenefices->setText(QString::number(benefices, 'f', 2));
    }
    
    // Calculer la TVA (20% des bénéfices) et l'afficher
    if (ui->lineEditTva) {
        double tva = benefices * 0.20;
        ui->lineEditTva->setText(QString::number(tva, 'f', 2));
    }
    
    // Réactiver les signaux
    ui->lineEditBenefices->blockSignals(wasBlocked);
    if (ui->lineEditTva) ui->lineEditTva->blockSignals(wasBlockedTva);
}

// Slots pour le calcul automatique des bénéfices
void MainWindow::on_lineEditRevenu_textChanged(const QString &text)
{
    calculateBenefices();
    // Valider le champ en temps réel
    validateRevenuField(text);
}

void MainWindow::on_lineEditDepenses_textChanged(const QString &text)
{
    calculateBenefices();
    // Valider le champ en temps réel
    validateDepenseField(text);
}

// Slot pour le calcul automatique du délai
void MainWindow::on_dateEdit_dateChanged(const QDate &date)
{
    calculateDelai();
    
    // Valider la date en temps réel (validation visuelle uniquement)
    if (!ui->dateEdit) return;
    
    QDate dateSysteme = QDate::currentDate();
    
    // Mettre à jour le style visuel selon la validité
    // Accepter toutes les dates valides (passées, présentes ou futures)
    if (!date.isValid()) {
        // Style erreur (rouge) - date invalide
        ui->dateEdit->setStyleSheet("background-color: #ffebee; border: 2px solid #f44336; border-radius: 10px; padding: 10px 15px;");
    } else if (date < dateSysteme) {
        // Date dans le passé : style d'avertissement (orange/jaune) mais acceptée
        ui->dateEdit->setStyleSheet("background-color: #fff3e0; border: 2px solid #ff9800; border-radius: 10px; padding: 10px 15px;");
    } else {
        // Style normal (vert) - date valide (présente ou future)
        ui->dateEdit->setStyleSheet("background-color: #bfe5ef; border: 2px solid #4CAF50; border-radius: 10px; padding: 10px 15px;");
    }
}

// Méthode pour calculer le délai en jours
void MainWindow::calculateDelai()
{
    if (!ui->dateEdit || !ui->lineEditDelai) {
        return;
    }
    
    // Désactiver temporairement les signaux pour éviter les boucles infinies
    bool wasBlocked = ui->lineEditDelai->blockSignals(true);
    
    QDate dateSaisie = ui->dateEdit->date();
    QDate dateAujourdhui = QDate::currentDate();
    
    if (dateSaisie.isValid()) {
        // Calculer le nombre de jours entre la date saisie et aujourd'hui
        // daysTo() retourne un nombre négatif si la date est dans le passé
        // On utilise la valeur absolue pour avoir le nombre de jours écoulés
        int jours = dateAujourdhui.daysTo(dateSaisie);
        int delaiJours = std::abs(jours);
        
        // Afficher le délai en jours avec formatage
        if (delaiJours == 0) {
            ui->lineEditDelai->setText("0 jour (aujourd'hui)");
        } else if (delaiJours == 1) {
            ui->lineEditDelai->setText("1 jour");
        } else {
            ui->lineEditDelai->setText(QString::number(delaiJours) + " jours");
        }
    } else {
        // Si la date n'est pas valide, vider le champ
        ui->lineEditDelai->clear();
    }
    
    // Réactiver les signaux
    ui->lineEditDelai->blockSignals(wasBlocked);
}

// Configurer les validateurs pour les champs
void MainWindow::setupValidators()
{
    // Validateur pour le champ revenu (nombres positifs uniquement, avec décimales)
    // Le validateur permet la saisie progressive sans bloquer l'utilisateur
    if (ui->lineEditRevenu) {
        QDoubleValidator *revenuValidator = new QDoubleValidator(0.0, 999999999.99, 2, this);
        revenuValidator->setNotation(QDoubleValidator::StandardNotation);
        // Utiliser la locale par défaut pour accepter les nombres avec point ou virgule
        ui->lineEditRevenu->setValidator(revenuValidator);
        // Le validator empêche seulement les caractères non numériques, mais permet la saisie progressive
    }
    
    // Validateur pour le champ dépenses (nombres positifs uniquement, avec décimales)
    if (ui->lineEditDepenses) {
        QDoubleValidator *depenseValidator = new QDoubleValidator(0.0, 999999999.99, 2, this);
        depenseValidator->setNotation(QDoubleValidator::StandardNotation);
        // Utiliser la locale par défaut pour accepter les nombres avec point ou virgule
        ui->lineEditDepenses->setValidator(depenseValidator);
    }
}

// Valider le champ revenu en temps réel
void MainWindow::validateRevenuField(const QString &text)
{
    if (!ui->lineEditRevenu) return;
    
    QString trimmedText = text.trimmed();
    
    // Si le champ est vide, style neutre (saisie en cours)
    if (trimmedText.isEmpty()) {
        ui->lineEditRevenu->setStyleSheet("background-color: #bfe5ef; border: 2px solid #e1e8ed; border-radius: 10px; padding: 10px 15px;");
        return;
    }
    
    // Vérifier si la valeur est valide
    bool ok;
    double value = trimmedText.toDouble(&ok);
    
    // Valider : doit être un nombre valide et positif
    bool isValid = ok && value >= 0;
    
    updateFieldValidation(ui->lineEditRevenu, isValid);
}

// Valider le champ dépense en temps réel
void MainWindow::validateDepenseField(const QString &text)
{
    if (!ui->lineEditDepenses) return;
    
    QString trimmedText = text.trimmed();
    
    // Si le champ est vide, style neutre (saisie en cours)
    if (trimmedText.isEmpty()) {
        ui->lineEditDepenses->setStyleSheet("background-color: #bfe5ef; border: 2px solid #e1e8ed; border-radius: 10px; padding: 10px 15px;");
        return;
    }
    
    // Vérifier si la valeur est valide
    bool ok;
    double value = trimmedText.toDouble(&ok);
    
    // Valider : doit être un nombre valide et positif
    bool isValid = ok && value >= 0;
    
    updateFieldValidation(ui->lineEditDepenses, isValid);
}

// Mettre à jour l'apparence visuelle du champ selon sa validité
void MainWindow::updateFieldValidation(QLineEdit *field, bool isValid)
{
    if (!field) return;
    
    if (isValid) {
        // Style normal (vert clair pour indiquer que c'est valide)
        field->setStyleSheet("background-color: #bfe5ef; border: 2px solid #4CAF50; border-radius: 10px; padding: 10px 15px;");
    } else {
        // Style erreur (rouge clair pour indiquer une erreur)
        field->setStyleSheet("background-color: #ffebee; border: 2px solid #f44336; border-radius: 10px; padding: 10px 15px;");
    }
}

// Valider le formulaire avant l'ajout/modification
bool MainWindow::validateForm(QString &errorMessage)
{
    errorMessage.clear();
    bool isValid = true;
    
    // Vérifier que le champ revenu n'est pas vide et est valide
    if (!ui->lineEditRevenu || ui->lineEditRevenu->text().trimmed().isEmpty()) {
        errorMessage += "• Le champ Revenu est obligatoire.\n";
        isValid = false;
        if (ui->lineEditRevenu) {
            updateFieldValidation(ui->lineEditRevenu, false);
        }
    } else {
        bool ok;
        double revenu = ui->lineEditRevenu->text().toDouble(&ok);
        if (!ok || revenu < 0) {
            errorMessage += "• Le champ Revenu doit être un nombre positif.\n";
            isValid = false;
            updateFieldValidation(ui->lineEditRevenu, false);
        } else {
            updateFieldValidation(ui->lineEditRevenu, true);
        }
    }
    
    // Vérifier que le champ dépense n'est pas vide et est valide
    if (!ui->lineEditDepenses || ui->lineEditDepenses->text().trimmed().isEmpty()) {
        errorMessage += "• Le champ Dépenses est obligatoire.\n";
        isValid = false;
        if (ui->lineEditDepenses) {
            updateFieldValidation(ui->lineEditDepenses, false);
        }
    } else {
        bool ok;
        double depense = ui->lineEditDepenses->text().toDouble(&ok);
        if (!ok || depense < 0) {
            errorMessage += "• Le champ Dépenses doit être un nombre positif.\n";
            isValid = false;
            updateFieldValidation(ui->lineEditDepenses, false);
        } else {
            updateFieldValidation(ui->lineEditDepenses, true);
        }
    }
    
    // Vérifier que la date est valide (accepter toutes les dates, y compris les dates passées)
    if (!ui->dateEdit) {
        errorMessage += "• Le champ Date est obligatoire.\n";
        isValid = false;
    } else {
        QDate dateSaisie = ui->dateEdit->date();
        QDate dateSysteme = QDate::currentDate();
        
        if (!dateSaisie.isValid()) {
            errorMessage += "• La date saisie n'est pas valide.\n";
            isValid = false;
            // Changer le style du dateEdit pour indiquer l'erreur
            ui->dateEdit->setStyleSheet("background-color: #ffebee; border: 2px solid #f44336; border-radius: 10px; padding: 10px 15px;");
        } else {
            // Date valide - accepter toutes les dates (passées, présentes ou futures)
            // Style normal (vert pour indiquer que c'est valide)
            ui->dateEdit->setStyleSheet("background-color: #bfe5ef; border: 2px solid #4CAF50; border-radius: 10px; padding: 10px 15px;");
        }
    }
    
    return isValid;
}

// Slots

void MainWindow::on_btnAjouter_clicked()
{
    // Valider le formulaire avant d'ajouter
    QString errorMessage;
    if (!validateForm(errorMessage)) {
        QMessageBox::warning(this, "Erreur de validation", 
                           "Veuillez corriger les erreurs suivantes :\n\n" + errorMessage);
        return;
    }
    
    finances f;
    
    // Récupérer les valeurs des champs (déjà validés)
    bool ok1, ok2;
    double revenu = ui->lineEditRevenu->text().toDouble(&ok1);
    double depense = ui->lineEditDepenses->text().toDouble(&ok2);
    
    // Cette vérification ne devrait jamais échouer car on a déjà validé
    if (!ok1 || !ok2) {
        QMessageBox::critical(this, "Erreur", "Erreur lors de la conversion des valeurs numériques");
        return;
    }
    
    f.setRevenu(revenu);
    f.setDepense(depense);
    
    // Récupérer les bénéfices (déjà calculés automatiquement)
    if (ui->lineEditBenefices && !ui->lineEditBenefices->text().isEmpty()) {
        bool ok;
        double benefices = ui->lineEditBenefices->text().toDouble(&ok);
        if (ok) {
            f.setBenefices(benefices);
        }
    }
    
    // Récupérer la TVA (déjà calculée automatiquement)
    if (ui->lineEditTva && !ui->lineEditTva->text().isEmpty()) {
        bool ok;
        double tva = ui->lineEditTva->text().toDouble(&ok);
        if (ok) {
            f.setTva(tva);
        }
    }
    
    // Récupérer la date (déjà validée)
    QDate delai;
    if (ui->dateEdit) {
        delai = ui->dateEdit->date();
    } else {
        delai = QDate::currentDate();
    }
    f.setDelai(delai);
    
    // Récupérer le mode de paiement et le statut depuis les ComboBox
    QString modePaiment = "";
    if (ui->comboBoxModePaiement) {
        QString modePaimentText = ui->comboBoxModePaiement->currentText();
        // Enlever les emojis pour stocker seulement le texte
        modePaiment = modePaimentText.replace("💳 ", "").replace("📝 ", "").replace("💵 ", "").trimmed();
    }
    f.setModePaiment(modePaiment);
    
    QString statut = "";
    if (ui->comboBoxStatut) {
        QString statutText = ui->comboBoxStatut->currentText();
        // Enlever les emojis pour stocker seulement le texte
        statut = statutText.replace("⏳ ", "").replace("✅ ", "").replace("⚠️ ", "").trimmed();
    }
    f.setStatut(statut);
    
    if (f.ajouter()) {
        QMessageBox::information(this, "Succès", "Enregistrement ajouté avec succès");
        clearForm();
        refreshTable();
    } else {
        QMessageBox::critical(this, "Erreur", "Erreur lors de l'ajout de l'enregistrement");
    }
}

void MainWindow::on_btnModifier_clicked()
{
    if (selectedFinanceId.isEmpty()) {
        QMessageBox::warning(this, "Attention", "Veuillez sélectionner un enregistrement à modifier");
        return;
    }
    
    // Valider le formulaire avant de modifier
    QString errorMessage;
    if (!validateForm(errorMessage)) {
        QMessageBox::warning(this, "Erreur de validation", 
                           "Veuillez corriger les erreurs suivantes :\n\n" + errorMessage);
        return;
    }
    
    finances f;
    
    // Récupérer les valeurs des champs (déjà validés)
    bool ok1, ok2;
    double revenu = ui->lineEditRevenu->text().toDouble(&ok1);
    double depense = ui->lineEditDepenses->text().toDouble(&ok2);
    
    // Cette vérification ne devrait jamais échouer car on a déjà validé
    if (!ok1 || !ok2) {
        QMessageBox::critical(this, "Erreur", "Erreur lors de la conversion des valeurs numériques");
        return;
    }
    
    f.setRevenu(revenu);
    f.setDepense(depense);
    
    // Récupérer les bénéfices (déjà calculés automatiquement)
    if (ui->lineEditBenefices && !ui->lineEditBenefices->text().isEmpty()) {
        bool ok;
        double benefices = ui->lineEditBenefices->text().toDouble(&ok);
        if (ok) {
            f.setBenefices(benefices);
        }
    }
    
    // Récupérer la TVA (déjà calculée automatiquement)
    if (ui->lineEditTva && !ui->lineEditTva->text().isEmpty()) {
        bool ok;
        double tva = ui->lineEditTva->text().toDouble(&ok);
        if (ok) {
            f.setTva(tva);
        }
    }
    
    // Récupérer la date (déjà validée)
    QDate delai;
    if (ui->dateEdit) {
        delai = ui->dateEdit->date();
    } else {
        delai = QDate::currentDate();
    }
    f.setDelai(delai);
    
    // Récupérer le mode de paiement et le statut depuis les ComboBox
    QString modePaiment = "";
    if (ui->comboBoxModePaiement) {
        QString modePaimentText = ui->comboBoxModePaiement->currentText();
        // Enlever les emojis pour stocker seulement le texte
        modePaiment = modePaimentText.replace("💳 ", "").replace("📝 ", "").replace("💵 ", "").trimmed();
    }
    f.setModePaiment(modePaiment);
    
    QString statut = "";
    if (ui->comboBoxStatut) {
        QString statutText = ui->comboBoxStatut->currentText();
        // Enlever les emojis pour stocker seulement le texte
        statut = statutText.replace("⏳ ", "").replace("✅ ", "").replace("⚠️ ", "").trimmed();
    }
    f.setStatut(statut);
    
    if (f.modifier(selectedFinanceId)) {
        QMessageBox::information(this, "Succès", "Enregistrement modifié avec succès");
        clearForm();
        refreshTable();
    } else {
        QMessageBox::critical(this, "Erreur", "Erreur lors de la modification de l'enregistrement");
    }
}

void MainWindow::on_btnSupprimer_clicked()
{
    if (selectedFinanceId.isEmpty()) {
        QMessageBox::warning(this, "Attention", "Veuillez sélectionner un enregistrement à supprimer");
        return;
    }
    
    QMessageBox::StandardButton reply;
    reply = QMessageBox::question(this, "Confirmation", 
                                  "Êtes-vous sûr de vouloir supprimer cet enregistrement ?",
                                  QMessageBox::Yes | QMessageBox::No);
    
    if (reply == QMessageBox::Yes) {
        finances f;
        if (f.supprimer(selectedFinanceId)) {
            QMessageBox::information(this, "Succès", "Enregistrement supprimé avec succès");
            clearForm();
            refreshTable();
        } else {
            QMessageBox::critical(this, "Erreur", "Erreur lors de la suppression de l'enregistrement");
        }
    }
}

void MainWindow::on_btnTri_clicked()
{
    // Basculer entre tri croissant et décroissant pour le revenu
    sortRevenuAscending = !sortRevenuAscending;
    
    // Mettre à jour le texte du bouton pour indiquer l'ordre de tri
    if (ui->btnTri) {
        if (sortRevenuAscending) {
            ui->btnTri->setText("Tri: Revenu ↑");
        } else {
            ui->btnTri->setText("Tri: Revenu ↓");
        }
    }
    
    // Appliquer les filtres avec le nouveau tri
    applyFilters();
}

void MainWindow::on_btnStats_clicked()
{
    // Ouvrir le dialogue de statistiques avec les graphiques
    StatsDialog *statsDialog = new StatsDialog(this);
    statsDialog->exec();
    delete statsDialog;
}

void MainWindow::on_btnPDF_clicked()
{
    // Récupérer la ligne sélectionnée dans le tableau
    QModelIndexList selected = ui->tableView->selectionModel()->selectedRows();
    
    if (selected.isEmpty()) {
        QMessageBox::warning(this, "Aucune sélection", 
                           "Veuillez sélectionner une ligne dans le tableau pour générer le PDF.");
        return;
    }
    
    // Prendre seulement la première ligne sélectionnée
    exportToPDF(selected);
}

void MainWindow::on_btnHistorique_clicked()
{
    // Ouvrir le dialogue d'historique
    HistoriqueDialog *historiqueDialog = new HistoriqueDialog(this);
    historiqueDialog->exec();
    delete historiqueDialog;
    
    // Rafraîchir la table principale après fermeture du dialogue
    refreshTable();
}

void MainWindow::on_lineEditRecherche_textChanged(const QString &text)
{
    Q_UNUSED(text);
    // Appliquer les filtres (recherche + statut)
    applyFilters();
}

void MainWindow::on_comboBoxFiltres_currentIndexChanged(int index)
{
    // Appliquer le filtre par statut
    applyFilters();
}

void MainWindow::applyFilters()
{
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Base de données non connectée";
        return;
    }
    
    // Déterminer l'ordre de tri selon le revenu
    QString orderBy = sortRevenuAscending ? "REVENU ASC" : "REVENU DESC";
    
    // Récupérer le texte de recherche par revenu
    QString searchText = "";
    if (ui->lineEditRecherche) {
        searchText = ui->lineEditRecherche->text().trimmed();
    }
    
    // Récupérer le statut sélectionné dans le filtre
    QString statutFilter = "";
    if (ui->comboBoxFiltres && ui->comboBoxFiltres->currentIndex() > 0) {
        QString selectedText = ui->comboBoxFiltres->currentText();
        // Enlever les emojis pour obtenir le statut réel
        statutFilter = selectedText.replace("📊 ", "").replace("⏳ ", "").replace("✅ ", "").replace("⚠️ ", "").trimmed();
    }
    
    // Construire la requête SQL
    QString sqlQuery = "SELECT ROWID, REVENU, DEPENSE, BENEFICES, TVA, DELAI as DATE_ENTREE, "
                       "ABS(ROUND(SYSDATE - DELAI)) as DELAI_JOURS, MODEPAIMENT, STATUT "
                       "FROM FINANCES WHERE 1=1";
    
    // Ajouter le filtre par revenu si une recherche est active
    if (!searchText.isEmpty()) {
        QString searchPattern = "%" + searchText + "%";
        sqlQuery += " AND TO_CHAR(REVENU) LIKE '" + searchPattern + "'";
    }
    
    // Ajouter le filtre par statut si un statut est sélectionné
    if (!statutFilter.isEmpty()) {
        sqlQuery += " AND UPPER(STATUT) LIKE UPPER('%" + statutFilter + "%')";
    }
    
    // Ajouter l'ordre de tri
    sqlQuery += " ORDER BY " + orderBy;
    
    qDebug() << "Requête SQL:" << sqlQuery;
    
    // Mettre à jour le modèle avec la requête SQL
    model->setQuery(sqlQuery, db);
    
    // Vérifier les erreurs du modèle
    if (model->lastError().isValid()) {
        qDebug() << "Erreur dans le modèle:" << model->lastError().text();
        return;
    }
    
    // Attendre que le modèle soit prêt
    while (model->canFetchMore()) {
        model->fetchMore();
    }
    
    if (ui->tableView) {
        // Définir les en-têtes des colonnes
        model->setHeaderData(0, Qt::Horizontal, "ID");
        model->setHeaderData(1, Qt::Horizontal, "Revenu");
        model->setHeaderData(2, Qt::Horizontal, "Dépenses");
        model->setHeaderData(3, Qt::Horizontal, "Bénéfices");
        model->setHeaderData(4, Qt::Horizontal, "TVA");
        model->setHeaderData(5, Qt::Horizontal, "Date");
        model->setHeaderData(6, Qt::Horizontal, "Délai (jours)");
        model->setHeaderData(7, Qt::Horizontal, "Mode de Paiement");
        model->setHeaderData(8, Qt::Horizontal, "Statut");
        
        // Réassigner le modèle à la table view
        ui->tableView->setModel(model);
        
        // Cacher la colonne ROWID (colonne 0)
        ui->tableView->hideColumn(0);
        
        // S'assurer que toutes les colonnes sont visibles (sauf ROWID)
        for (int i = 1; i < model->columnCount(); i++) {
            ui->tableView->showColumn(i);
        }
        
        // Ajuster la largeur des colonnes
        ui->tableView->horizontalHeader()->setStretchLastSection(true);
        ui->tableView->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
        
        // Forcer la mise à jour de la vue
        ui->tableView->update();
        ui->tableView->repaint();
        
        qDebug() << "Filtres appliqués. Nombre de lignes:" << model->rowCount();
    }
}

void MainWindow::on_tableView_clicked(const QModelIndex &index)
{
    updateFormFromSelection(index);
}

void MainWindow::verifierTransactionsEnRetard()
{
    QSqlDatabase db = QSqlDatabase::database("qt_sql_default_connection");
    if (!db.isOpen()) {
        qDebug() << "Base de données non connectée pour la vérification des retards";
        return;
    }
    
    // Récupérer les transactions dont le délai est dépassé (DELAI < SYSDATE)
    QSqlQuery query(db);
    query.prepare("SELECT ROWID, REVENU, DEPENSE, BENEFICES, TVA, DELAI, "
                  "MODEPAIMENT, STATUT, ROUND(SYSDATE - DELAI) as JOURS_RETARD "
                  "FROM FINANCES "
                  "WHERE DELAI < SYSDATE "
                  "ORDER BY DELAI ASC");
    
    if (!query.exec()) {
        qDebug() << "Erreur lors de la vérification des transactions en retard:" << query.lastError().text();
        return;
    }
    
    QList<TransactionRetard> transactionsRetard;
    
    while (query.next()) {
        TransactionRetard trans;
        trans.rowId = query.value(0).toString();
        trans.revenu = query.value(1).toDouble();
        trans.depense = query.value(2).toDouble();
        trans.benefices = query.value(3).toDouble();
        trans.tva = query.value(4).toDouble();
        trans.delai = query.value(5).toDate();
        trans.modePaiment = query.value(6).toString();
        trans.statut = query.value(7).toString();
        trans.joursRetard = query.value(8).toInt();
        
        transactionsRetard.append(trans);
    }
    
    if (!transactionsRetard.isEmpty()) {
        // Afficher une notification système
        QString message = QString("⚠️ %1 transaction(s) en retard détectée(s)").arg(transactionsRetard.size());
        afficherNotificationSysteme(message);
        
        // Afficher la boîte de dialogue d'alerte
        AlerteRetardDialog *dialog = new AlerteRetardDialog(transactionsRetard, this);
        dialog->exec();
        delete dialog;
        
        // Rafraîchir la table après la mise à jour
        refreshTable();
    }
}

void MainWindow::afficherNotificationSysteme(const QString &message)
{
    // Vérifier si les notifications système sont supportées
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        qDebug() << "Les notifications système ne sont pas disponibles";
        return;
    }
    
    // Créer une icône système temporaire
    QSystemTrayIcon *trayIcon = new QSystemTrayIcon(this);
    
    // Définir une icône - essayer d'abord l'icône de l'application
    QIcon appIcon = this->windowIcon();
    if (appIcon.isNull()) {
        // Si pas d'icône d'application, créer une icône simple avec un style
        QPixmap pixmap(32, 32);
        pixmap.fill(QColor(255, 193, 7)); // Couleur orange/jaune pour l'avertissement
        QPainter painter(&pixmap);
        painter.setPen(QPen(Qt::white, 2));
        painter.setFont(QFont("Arial", 20, QFont::Bold));
        painter.drawText(pixmap.rect(), Qt::AlignCenter, "!");
        appIcon = QIcon(pixmap);
    }
    
    // Définir l'icône avant d'appeler show()
    trayIcon->setIcon(appIcon);
    
    // Vérifier que l'icône est bien définie
    if (trayIcon->icon().isNull()) {
        qDebug() << "Impossible de définir l'icône pour la notification système";
        delete trayIcon;
        return;
    }
    
    // Afficher la notification
    trayIcon->show();
    trayIcon->showMessage(
        "Gestion des Transactions",
        message,
        QSystemTrayIcon::Warning,
        5000 // Durée d'affichage : 5 secondes
    );
    
    // Nettoyer après 6 secondes
    QTimer::singleShot(6000, trayIcon, &QSystemTrayIcon::deleteLater);
}

