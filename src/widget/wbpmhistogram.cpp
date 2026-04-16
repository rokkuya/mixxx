#include "widget/wbpmhistogram.h"

#include <QMouseEvent>
#include <QPainter>
#include <QToolTip>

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
        double bpm = m_pModel->data(m_pModel->index(i, bpmColumn)).toDouble();
        if (bpm > 0) {
            int bucket = static_cast<int>(bpm); // 1 BPM buckets
            m_buckets[bucket]++;
        }
    }
    update();
}

void WBpmHistogram::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter painter(this);
    if (m_buckets.isEmpty()) {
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
    int chartW = w - 2 * margin;
    int chartH = h - 2 * margin;

    if (chartW <= 0 || chartH <= 0) {
        return;
    }

    int minBpm = m_buckets.firstKey();
    int maxBpm = m_buckets.lastKey();
    int bpmRange = qMax(1, maxBpm - minBpm + 1);

    double barWidth = static_cast<double>(chartW) / bpmRange;

    painter.setPen(Qt::NoPen);
    painter.setBrush(palette().color(QPalette::Highlight));

    for (auto it = m_buckets.begin(); it != m_buckets.end(); ++it) {
        int bpm = it.key();
        int count = it.value();

        int barH = static_cast<int>(static_cast<double>(count) / maxCount * chartH);
        int barX = margin + static_cast<int>((bpm - minBpm) * barWidth);
        int barY = h - margin - barH;

        painter.drawRect(barX, barY, qMax(1, static_cast<int>(barWidth)), barH);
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
    int bpmRange = qMax(1, maxBpm - minBpm + 1);

    double barWidth = static_cast<double>(chartW) / bpmRange;

    int x = event->pos().x();
    if (x < margin || x > w - margin) {
        m_hoveredBucket = -1;
        return;
    }

    int bpm = minBpm + static_cast<int>((x - margin) / barWidth);
    if (m_buckets.contains(bpm)) {
        if (bpm != m_hoveredBucket) {
            m_hoveredBucket = bpm;
            QToolTip::showText(event->globalPosition().toPoint(),
                    QString("BPM: %1\nCount: %2").arg(bpm).arg(m_buckets[bpm]),
                    this);
        }
    } else {
        m_hoveredBucket = -1;
    }
}
