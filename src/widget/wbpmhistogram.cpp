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
    int bpmRange = qMax(1, maxBpm - minBpm + 1);

    double barWidth = static_cast<double>(chartW) / bpmRange;

    painter.setPen(Qt::NoPen);

    for (auto it = m_buckets.begin(); it != m_buckets.end(); ++it) {
        int bpm = it.key();
        int count = it.value();

        if (bpm == m_highlightBucket) {
            painter.setBrush(palette().color(QPalette::Highlight));
        } else if (bpm == m_hoveredBucket) {
            painter.setBrush(palette().color(QPalette::Highlight).lighter(130));
        } else {
            painter.setBrush(palette().color(QPalette::Highlight).darker(150));
        }

        int barH = static_cast<int>(static_cast<double>(count) / maxCount * chartH);
        int barX = margin + static_cast<int>((bpm - minBpm) * barWidth);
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
        painter.drawText(w - margin - 25, h - 2, QString::number(maxBpm));

        if (bpmRange > 40) {
            int midBpm = minBpm + bpmRange / 2;
            int midX = margin + static_cast<int>((midBpm - minBpm) * barWidth);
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
    int bpmRange = qMax(1, maxBpm - minBpm + 1);

    double barWidth = static_cast<double>(chartW) / bpmRange;

    int x = event->pos().x();
    if (x < margin || x > w - margin) {
        if (m_hoveredBucket != -1) {
            m_hoveredBucket = -1;
            update();
        }
        return;
    }

    int bpm = minBpm + static_cast<int>((x - margin) / barWidth);
    if (m_buckets.contains(bpm)) {
        if (bpm != m_hoveredBucket) {
            m_hoveredBucket = bpm;
            QToolTip::showText(event->globalPosition().toPoint(),
                    QString("BPM: %1\nCount: %2").arg(bpm).arg(m_buckets[bpm]),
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

    int w = width();
    int margin = 10;
    int chartW = w - 2 * margin;

    int minBpm = m_buckets.firstKey();
    int maxBpm = m_buckets.lastKey();
    int bpmRange = qMax(1, maxBpm - minBpm + 1);

    double barWidth = static_cast<double>(chartW) / bpmRange;

    int x = event->pos().x();
    if (x < margin || x > w - margin) {
        return;
    }

    int bpm = minBpm + static_cast<int>((x - margin) / barWidth);
    if (m_buckets.contains(bpm)) {
        emit bucketClicked(bpm);
    }
}
