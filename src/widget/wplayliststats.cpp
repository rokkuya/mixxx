#include "widget/wplayliststats.h"
#include <QVBoxLayout>
#include <algorithm>
#include <numeric>

#include "moc_wplayliststats.cpp"

WPlaylistStats::WPlaylistStats(QWidget* parent)
        : QWidget(parent),
          m_pTrackModel(nullptr) {
    auto* pLayout = new QVBoxLayout(this);
    pLayout->setContentsMargins(10, 5, 10, 5);
    pLayout->setSpacing(5);

    m_pTitleLabel = new QLabel(tr("<b>PLAYLIST STATS</b>"), this);
    pLayout->addWidget(m_pTitleLabel);

    m_pMinLabel = new QLabel(this);
    m_pMaxLabel = new QLabel(this);
    m_pAvgLabel = new QLabel(this);
    m_pMedianLabel = new QLabel(this);

    pLayout->addWidget(m_pMinLabel);
    pLayout->addWidget(m_pMaxLabel);
    pLayout->addWidget(m_pAvgLabel);
    pLayout->addWidget(m_pMedianLabel);
    pLayout->addStretch();

    recalculate();
}

void WPlaylistStats::setTrackModel(QAbstractItemModel* model) {
    if (m_pModel) {
        disconnect(m_pModel, nullptr, this, nullptr);
    }
    m_pModel = model;
    m_pTrackModel = dynamic_cast<TrackModel*>(model);
    if (m_pModel) {
        connect(m_pModel, &QAbstractItemModel::dataChanged, this, &WPlaylistStats::onModelChanged);
        connect(m_pModel, &QAbstractItemModel::rowsInserted, this, &WPlaylistStats::onModelChanged);
        connect(m_pModel, &QAbstractItemModel::rowsRemoved, this, &WPlaylistStats::onModelChanged);
        connect(m_pModel, &QAbstractItemModel::modelReset, this, &WPlaylistStats::onModelChanged);
    }
    recalculate();
}

void WPlaylistStats::onModelChanged() {
    recalculate();
}

void WPlaylistStats::recalculate() {
    if (!m_pModel || !m_pTrackModel || m_pModel->rowCount() == 0) {
        m_pMinLabel->setText(tr("Min BPM: --"));
        m_pMaxLabel->setText(tr("Max BPM: --"));
        m_pAvgLabel->setText(tr("Avg BPM: --"));
        m_pMedianLabel->setText(tr("Median BPM: --"));
        return;
    }

    int bpmColumn = m_pTrackModel->columnIndexFromSortColumnId(TrackModel::SortColumnId::Bpm);
    if (bpmColumn == -1) {
        return;
    }

    QList<double> bpms;
    int rowCount = m_pModel->rowCount();
    for (int i = 0; i < rowCount; ++i) {
        QModelIndex index = m_pModel->index(i, bpmColumn);
        if (!index.isValid()) continue;
        double bpm = m_pModel->data(index).toDouble();
        if (bpm > 0) {
            bpms.append(bpm);
        }
    }

    if (bpms.isEmpty()) {
        m_pMinLabel->setText(tr("Min BPM: --"));
        m_pMaxLabel->setText(tr("Max BPM: --"));
        m_pAvgLabel->setText(tr("Avg BPM: --"));
        m_pMedianLabel->setText(tr("Median BPM: --"));
        return;
    }

    std::sort(bpms.begin(), bpms.end());

    double min = bpms.first();
    double max = bpms.last();
    double sum = std::accumulate(bpms.begin(), bpms.end(), 0.0);
    double avg = sum / bpms.size();
    double median = (bpms.size() % 2 == 0)
            ? (bpms[bpms.size() / 2 - 1] + bpms[bpms.size() / 2]) / 2.0
            : bpms[bpms.size() / 2];

    m_pMinLabel->setText(tr("Min BPM: %1").arg(QString::number(min, 'f', 1)));
    m_pMaxLabel->setText(tr("Max BPM: %1").arg(QString::number(max, 'f', 1)));
    m_pAvgLabel->setText(tr("Avg BPM: %1").arg(QString::number(avg, 'f', 1)));
    m_pMedianLabel->setText(tr("Median BPM: %1").arg(QString::number(median, 'f', 1)));
}

void WPlaylistStats::updateStyles(const QString& textColor, const QString& titleColor, const QString& /*secondaryColor*/) {
    m_pTitleLabel->setStyleSheet(QStringLiteral("color: %1;").arg(titleColor));
    m_pMinLabel->setStyleSheet(QStringLiteral("color: %1;").arg(textColor));
    m_pMaxLabel->setStyleSheet(QStringLiteral("color: %1;").arg(textColor));
    m_pAvgLabel->setStyleSheet(QStringLiteral("color: %1;").arg(textColor));
    m_pMedianLabel->setStyleSheet(QStringLiteral("color: %1;").arg(textColor));
}
