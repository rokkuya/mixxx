#include "widget/wbpmhistogram.h"

#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>
#include <QMenu>
#include <QContextMenuEvent>

#include "moc_wbpmhistogram.cpp"

WBpmHistogram::WBpmHistogram(QWidget* parent)
        : QWidget(parent),
          m_pTrackModel(nullptr) {
    setMouseTracking(true);
}

void WBpmHistogram::setTrackModel(QAbstractItemModel* pModel) {
    if (m_pModel) {
        disconnect(m_pModel, nullptr, this, nullptr);
    }
    m_pModel = pModel;
    m_pTrackModel = dynamic_cast<TrackModel*>(pModel);
    if (m_pModel) {
        connect(m_pModel, &QAbstractItemModel::dataChanged, this, &WBpmHistogram::onModelChanged);
        connect(m_pModel, &QAbstractItemModel::rowsInserted, this, &WBpmHistogram::onModelChanged);
        connect(m_pModel, &QAbstractItemModel::rowsRemoved, this, &WBpmHistogram::onModelChanged);
        connect(m_pModel, &QAbstractItemModel::modelReset, this, &WBpmHistogram::onModelChanged);
    }
    recalculate();
}

void WBpmHistogram::setMinimized(bool minimized) {
    m_minimized = minimized;
    update();
}

void WBpmHistogram::setHighlightBpm(double bpm) {
    int bucket = (bpm > 0) ? static_cast<int>(bpm) : -1;
    if (m_highlightBucket != bucket) {
        m_highlightBucket = bucket;
        update();
    }
}

void WBpmHistogram::onModelChanged() {
    recalculate();
}

void WBpmHistogram::recalculate() {
    m_buckets.clear();
    if (!m_pModel || !m_pTrackModel) {
        update();
        return;
    }

    int bpmColumn = m_pTrackModel->columnIndexFromSortColumnId(TrackModel::SortColumnId::Bpm);
    if (bpmColumn == -1) {
        update();
        return;
    }

    for (int i = 0; i < m_pModel->rowCount(); ++i) {
        QModelIndex index = m_pModel->index(i, bpmColumn);
        if (!index.isValid()) continue;
        double bpm = m_pModel->data(index).toDouble();
        if (bpm > 0) {
            int bucket = (static_cast<int>(bpm) / m_bucketSize) * m_bucketSize;
            m_buckets[bucket]++;
        }
    }
    update();
}

void WBpmHistogram::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    if (m_buckets.isEmpty()) {
        painter.drawText(rect(), Qt::AlignCenter, tr("No tracks"));
        return;
    }

    int maxCount = 0;
    for (int count : m_buckets) {
        maxCount = qMax(maxCount, count);
    }

    if (maxCount == 0) {
        return;
    }

    int w = width();
    int h = height();
    int margin = m_minimized ? 2 : 10;
    int labelH = m_minimized ? 0 : 15;
    int chartW = w - 2 * margin;
    int chartH = h - 2 * margin - labelH;

    if (chartW <= 0 || chartH <= 0) {
        return;
    }

    int minBpm = m_buckets.firstKey();
    int maxBpm = m_buckets.lastKey();
    int numBuckets = (maxBpm - minBpm) / m_bucketSize + 1;

    double barWidth = static_cast<double>(chartW) / numBuckets;

    painter.setPen(Qt::NoPen);

    for (int i = 0; i < numBuckets; ++i) {
        int bucketBpm = minBpm + i * m_bucketSize;
        int count = m_buckets.value(bucketBpm, 0);

        bool isHighlighted = (m_highlightBucket >= bucketBpm && m_highlightBucket < bucketBpm + m_bucketSize);
        bool isHovered = (m_hoveredBucket >= bucketBpm && m_hoveredBucket < bucketBpm + m_bucketSize);

        if (isHighlighted) {
            painter.setBrush(palette().color(QPalette::Highlight));
        } else if (isHovered) {
            painter.setBrush(palette().color(QPalette::Highlight).lighter(130));
        } else {
            painter.setBrush(palette().color(QPalette::Highlight).darker(150));
        }

        int barH = static_cast<int>(static_cast<double>(count) / maxCount * chartH);
        int barX = margin + static_cast<int>(i * barWidth);
        int barY = h - margin - labelH - barH;

        painter.drawRect(barX, barY, qMax(1, static_cast<int>(barWidth)), barH);
    }

    if (!m_minimized) {
        QColor labelColor = palette().color(QPalette::WindowText);
        if (labelColor.value() < 100) labelColor = QColor(240, 240, 240); // Fallback for dark theme
        painter.setPen(labelColor);
        QFont font = painter.font();
        font.setPointSize(8);
        painter.setFont(font);
        painter.drawText(margin, h - 2, QString::number(minBpm));
        
        int maxLabelBpm = maxBpm + m_bucketSize - 1;
        painter.drawText(w - margin - 25, h - 2, QString::number(maxLabelBpm));

        if (numBuckets > 20) {
            int midIdx = numBuckets / 2;
            int midBpm = minBpm + midIdx * m_bucketSize;
            int midX = margin + static_cast<int>(midIdx * barWidth);
            painter.drawText(midX - 10, h - 2, QString::number(midBpm));
        }
    }
}

void WBpmHistogram::mouseMoveEvent(QMouseEvent* event) {
    if (m_minimized || m_buckets.isEmpty()) {
        return;
    }

    int w = width();
    int margin = 10;
    int chartW = w - 2 * margin;

    int minBpm = m_buckets.firstKey();
    int maxBpm = m_buckets.lastKey();
    int numBuckets = (maxBpm - minBpm) / m_bucketSize + 1;

    double barWidth = static_cast<double>(chartW) / numBuckets;

    int x = event->pos().x();
    if (x < margin || x > w - margin) {
        if (m_hoveredBucket != -1) {
            m_hoveredBucket = -1;
            update();
        }
        return;
    }

    int bucketIdx = static_cast<int>((x - margin) / barWidth);
    if (bucketIdx >= 0 && bucketIdx < numBuckets) {
        int bucketBpm = minBpm + bucketIdx * m_bucketSize;
        if (bucketBpm != m_hoveredBucket) {
            m_hoveredBucket = bucketBpm;
            
            QString bpmText = m_bucketSize == 1
                ? QString::number(bucketBpm)
                : QString("%1-%2").arg(bucketBpm).arg(bucketBpm + m_bucketSize - 1);
                
            QToolTip::showText(event->globalPosition().toPoint(),
                    QString("BPM: %1\nCount: %2").arg(bpmText).arg(m_buckets.value(bucketBpm, 0)),
                    this);
            update();
        }
    } else {
        if (m_hoveredBucket != -1) {
            m_hoveredBucket = -1;
            update();
        }
    }
}

void WBpmHistogram::mousePressEvent(QMouseEvent* event) {
    if (m_minimized || m_buckets.isEmpty()) {
        return;
    }

    if (event->button() != Qt::LeftButton) {
        return;
    }

    int w = width();
    int margin = 10;
    int chartW = w - 2 * margin;

    int minBpm = m_buckets.firstKey();
    int maxBpm = m_buckets.lastKey();
    int numBuckets = (maxBpm - minBpm) / m_bucketSize + 1;

    double barWidth = static_cast<double>(chartW) / numBuckets;

    int x = event->pos().x();
    if (x < margin || x > w - margin) {
        return;
    }

    int bucketIdx = static_cast<int>((x - margin) / barWidth);
    if (bucketIdx >= 0 && bucketIdx < numBuckets) {
        int bucketBpm = minBpm + bucketIdx * m_bucketSize;
        emit bucketClicked(bucketBpm);
    }
}

void WBpmHistogram::contextMenuEvent(QContextMenuEvent* event) {
    if (m_minimized || m_buckets.isEmpty()) {
        return;
    }

    int w = width();
    int margin = 10;
    int chartW = w - 2 * margin;

    int minBpm = m_buckets.firstKey();
    int maxBpm = m_buckets.lastKey();
    int numBuckets = (maxBpm - minBpm) / m_bucketSize + 1;

    double barWidth = static_cast<double>(chartW) / numBuckets;

    int x = mapFromGlobal(event->globalPos()).x();
    int bucketIdx = -1;
    int bucketBpm = -1;
    if (x >= margin && x <= w - margin) {
        bucketIdx = static_cast<int>((x - margin) / barWidth);
        if (bucketIdx >= 0 && bucketIdx < numBuckets) {
            bucketBpm = minBpm + bucketIdx * m_bucketSize;
        }
    }

    QMenu menu(this);
    
    QAction* pSelectAct = nullptr;
    QAction* pFilterAct = nullptr;
    QAction* pFilterRangeAct = nullptr;

    if (bucketBpm != -1) {
        QString bpmText = m_bucketSize == 1
                ? QString::number(bucketBpm)
                : QString("%1-%2").arg(bucketBpm).arg(bucketBpm + m_bucketSize - 1);

        pSelectAct = menu.addAction(tr("Select tracks with BPM: %1").arg(bpmText));
        pFilterAct = menu.addAction(tr("Filter list to BPM: %1").arg(bpmText));
        
        pFilterRangeAct = menu.addAction(tr("Filter list to BPM range: %1 - %2")
                .arg(bucketBpm - 2).arg(bucketBpm + m_bucketSize - 1 + 2));
    }

    QAction* pClearFilterAct = menu.addAction(tr("Clear BPM Filter"));
    menu.addSeparator();

    QMenu* pBucketSizeMenu = menu.addMenu(tr("Bucket Size"));
    QAction* pSize1 = pBucketSizeMenu->addAction(tr("1 BPM"));
    QAction* pSize2 = pBucketSizeMenu->addAction(tr("2 BPM"));
    QAction* pSize5 = pBucketSizeMenu->addAction(tr("5 BPM"));

    pSize1->setCheckable(true);
    pSize2->setCheckable(true);
    pSize5->setCheckable(true);

    if (m_bucketSize == 1) pSize1->setChecked(true);
    else if (m_bucketSize == 2) pSize2->setChecked(true);
    else if (m_bucketSize == 5) pSize5->setChecked(true);

    QAction* pSelected = menu.exec(event->globalPos());
    if (!pSelected) {
        return;
    }

    if (pSelected == pSelectAct) {
        emit selectTracksBpmClicked(bucketBpm, bucketBpm + m_bucketSize - 1);
    } else if (pSelected == pFilterAct) {
        emit filterTracksBpmClicked(bucketBpm, bucketBpm + m_bucketSize - 1);
    } else if (pSelected == pFilterRangeAct) {
        emit filterTracksBpmClicked(bucketBpm - 2, bucketBpm + m_bucketSize - 1 + 2);
    } else if (pSelected == pClearFilterAct) {
        emit clearFilterClicked();
    } else if (pSelected == pSize1) {
        m_bucketSize = 1;
        recalculate();
    } else if (pSelected == pSize2) {
        m_bucketSize = 2;
        recalculate();
    } else if (pSelected == pSize5) {
        m_bucketSize = 5;
        recalculate();
    }
}
