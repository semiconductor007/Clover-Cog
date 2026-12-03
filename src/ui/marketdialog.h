#ifndef MARKETDIALOG_H
#define MARKETDIALOG_H

#include "economy/economyservice.h"
#include "farmpanel.h"

class QSpinBox;

class MarketDialog : public FarmPanel {
    Q_OBJECT
public:
    explicit MarketDialog(QWidget *parent = nullptr);
    void setState(const EconomyService &economy);

signals:
    void cropSaleRequested(CropType crop, int quantity);
    void woodSaleRequested(int quantity);
    void saleRequested();

private:
    struct Line {
        QLabel *count;
        QSpinBox *quantity;
        QPushButton *sell;
        void setStock(int stock) const;
    };
    QHash<CropType, Line> m_cropLines;
    Line m_wood{};
    QLabel *m_total = nullptr;
    QPushButton *m_sell = nullptr;
};

#endif
