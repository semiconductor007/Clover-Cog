#include "marketdialog.h"
#include "farmicons.h"

#include <QSpinBox>

MarketDialog::MarketDialog(QWidget *parent)
    : FarmPanel(QStringLiteral("农场收购点"), parent, false) {
    setObjectName(QStringLiteral("marketDialog"));
    auto *goods = new QGridLayout;
    goods->setColumnStretch(1, 1);
    goods->setHorizontalSpacing(14);
    goods->setVerticalSpacing(10);
    tableHeading(goods, 0, QStringLiteral("收购物品"), 2);
    tableHeading(goods, 2, QStringLiteral("单价"));
    tableHeading(goods, 3, QStringLiteral("持有"));
    tableHeading(goods, 4, QStringLiteral("出售份数"));
    auto *closeLocation = new QHBoxLayout;
    closeLocation->addStretch();
    goods->addLayout(closeLocation, 0, 5);
    const auto addLine = [this, goods](int item, const QString &id, const QString &name, int price) {
        const int row = goods->rowCount();
        productCell(goods, row, name, FarmIcons::stackIcon(item), FarmIcons::itemTooltip(item));
        goods->addWidget(new QLabel(QStringLiteral("%1 金币").arg(price), this), row, 2);
        auto *quantity = new QSpinBox(this);
        quantity->setObjectName(QStringLiteral("sellQuantity_%1").arg(id));
        quantity->setAccessibleName(QStringLiteral("%1出售数量").arg(name));
        auto *sell = makeButton(QString(), QStringLiteral("sell_%1").arg(id));
        sell->setAccessibleName(QStringLiteral("出售%1").arg(name));
        const auto updateQuote = [sell, price](int count) {
            sell->setText(QStringLiteral("卖出 · %1 金币").arg(qint64(count) * price));
        };
        connect(quantity, &QSpinBox::valueChanged, this, updateQuote);
        updateQuote(quantity->value());
        auto *count = new QLabel(this);
        count->setObjectName(QStringLiteral("quantity_%1").arg(id));
        goods->addWidget(count, row, 3);
        goods->addWidget(quantity, row, 4);
        goods->addWidget(sell, row, 5);
        return Line{count, quantity, sell};
    };
    for (CropType crop : CropCatalog::cropTypes()) {
        const auto &def = CropCatalog::definition(crop);
        const auto line = addLine(StackItem::harvest(crop), def.id, def.localizedName, def.sellPrice);
        connect(line.sell, &QPushButton::clicked, this, [this, crop, quantity = line.quantity] {
            emit cropSaleRequested(crop, quantity->value());
        });
        m_cropLines.insert(crop, line);
    }
    m_wood = addLine(StackItem::Wood, QStringLiteral("wood"), QStringLiteral("木材"), EconomyService::WoodSellPrice);
    connect(m_wood.sell, &QPushButton::clicked, this, [this] {
        emit woodSaleRequested(m_wood.quantity->value());
    });
    body->addLayout(goods);
    m_total = new QLabel(this);
    m_total->setObjectName(QStringLiteral("saleTotal"));
    m_total->setAlignment(Qt::AlignRight);
    m_sell = makeButton(QStringLiteral("出售全部农产品"), QStringLiteral("sellAll"));
    connect(m_sell, &QPushButton::clicked, this, &MarketDialog::saleRequested);
    auto *checkout = new QHBoxLayout;
    checkout->addWidget(summary);
    checkout->addStretch();
    checkout->addWidget(m_total);
    checkout->addWidget(m_sell);
    body->addLayout(checkout);
    addFooter(QStringLiteral("选择份数后点「卖出」。木材单独出售。"), closeLocation);
    useTradeStyle();
}

void MarketDialog::Line::setStock(int stock) const {
    count->setText(QString::number(stock));
    quantity->setRange(stock > 0 ? 1 : 0, stock);
    quantity->setEnabled(stock > 0);
    sell->setEnabled(stock > 0);
}

void MarketDialog::setState(const EconomyService &economy) {
    summary->setText(QStringLiteral("金币  %1").arg(economy.coins()));
    qint64 total = 0;
    for (auto it = m_cropLines.cbegin(); it != m_cropLines.cend(); ++it) {
        const int count = economy.inventory().count(it.key());
        const qint64 subtotal = qint64(count) * CropCatalog::definition(it.key()).sellPrice;
        it.value().setStock(count);
        total += subtotal;
    }
    m_wood.setStock(economy.woodCount());
    m_total->setText(QStringLiteral("农产品共 %1 份    合计 %2 金币")
                         .arg(economy.inventory().usedCapacity()).arg(total));
    m_sell->setEnabled(total > 0);
}
