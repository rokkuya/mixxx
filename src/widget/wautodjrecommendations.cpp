#include "widget/wautodjrecommendations.h"
#include <QVBoxLayout>
#include "mixer/playerinfo.h"
#include "control/controlobject.h"

#include "moc_wautodjrecommendations.cpp"

WAutoDjRecommendations::WAutoDjRecommendations(QWidget* parent)
        : QWidget(parent),
          m_pTrackModel(nullptr) {
    auto* pLayout = new QVBoxLayout(this);
    pLayout->setContentsMargins(10, 5, 10, 5);
    pLayout->setSpacing(5);

    auto* pTitle = new QLabel(tr("<b>RECOMMENDATIONS</b>"), this);
    pLayout->addWidget(pTitle);

    m_pMessageLabel = new QLabel(this);
    m_pMessageLabel->setAlignment(Qt::AlignCenter);
    m_pMessageLabel->setWordWrap(true);
    pLayout->addWidget(m_pMessageLabel);

    m_pNextAboveLabel = new QLabel(this);
    m_pNextBelowLabel = new QLabel(this);
    m_pMaxBpmLabel = new QLabel(this);

    pLayout->addWidget(m_pNextAboveLabel);
    pLayout->addWidget(m_pNextBelowLabel);
    pLayout->addWidget(m_pMaxBpmLabel);
    pLayout->addStretch();

    m_pAutoDjEnabled = new ControlProxy("[AutoDJ]", "enabled", this);
    connect(m_pAutoDjEnabled, &ControlProxy::valueChanged, this, &WAutoDjRecommendations::onPlayerChanged);
    connect(&PlayerInfo::instance(), &PlayerInfo::currentPlayingTrackChanged, this, &WAutoDjRecommendations::onPlayerChanged);

    m_updateTimer.setSingleShot(true);
    m_updateTimer.setInterval(200);
    connect(&m_updateTimer, &QTimer::timeout, this, &WAutoDjRecommendations::updateRecommendations);

    updateRecommendations();
}

void WAutoDjRecommendations::setTrackModel(QAbstractItemModel* model) {
    if (m_pModel) {
        disconnect(m_pModel, nullptr, this, nullptr);
    }
    m_pModel = model;
    m_pTrackModel = dynamic_cast<TrackModel*>(model);
    if (m_pModel) {
        connect(m_pModel, &QAbstractItemModel::dataChanged, this, &WAutoDjRecommendations::onModelChanged);
        connect(m_pModel, &QAbstractItemModel::modelReset, this, &WAutoDjRecommendations::onModelChanged);
        connect(m_pModel, &QAbstractItemModel::rowsInserted, this, &WAutoDjRecommendations::onModelChanged);
        connect(m_pModel, &QAbstractItemModel::rowsRemoved, this, &WAutoDjRecommendations::onModelChanged);
    }
    m_updateTimer.start();
}

void WAutoDjRecommendations::onModelChanged() {
    m_updateTimer.start();
}

void WAutoDjRecommendations::onPlayerChanged() {
    m_updateTimer.start();
}

void WAutoDjRecommendations::updateRecommendations() {
    if (!m_pAutoDjEnabled->toBool()) {
        m_pMessageLabel->setText(tr("AutoDJ Mode only"));
        m_pMessageLabel->show();
        m_pNextAboveLabel->hide();
        m_pNextBelowLabel->hide();
        m_pMaxBpmLabel->hide();
        return;
    }

    int playingCount = 0;
    int numDecks = PlayerInfo::instance().numDecks();
    for (int i = 0; i < numDecks; ++i) {
        if (ControlObject::get(ConfigKey(QStringLiteral("[Channel%1]").arg(i + 1), QStringLiteral("play"))) > 0) {
            playingCount++;
        }
    }

    if (playingCount != 1) {
        m_pMessageLabel->setText(tr("Only works with one song playing at a time"));
        m_pMessageLabel->show();
        m_pNextAboveLabel->hide();
        m_pNextBelowLabel->hide();
        m_pMaxBpmLabel->hide();
        return;
    }

    TrackPointer pCurrent = PlayerInfo::instance().getCurrentPlayingTrack();
    if (!pCurrent || !m_pModel || !m_pTrackModel || m_pModel->rowCount() == 0) {
        m_pMessageLabel->setText(tr("No playlist or song playing"));
        m_pMessageLabel->show();
        m_pNextAboveLabel->hide();
        m_pNextBelowLabel->hide();
        m_pMaxBpmLabel->hide();
        return;
    }

    m_pMessageLabel->hide();
    m_pNextAboveLabel->show();
    m_pNextBelowLabel->show();
    m_pMaxBpmLabel->show();

    double currentBpm = pCurrent->getBpm();
    int bpmColumn = m_pTrackModel->columnIndexFromSortColumnId(TrackModel::SortColumnId::Bpm);
    
    int nextAboveIdx = -1;
    int nextBelowIdx = -1;
    int maxBpmIdx = -1;
    double minAboveDiff = 1000.0;
    double minBelowDiff = 1000.0;
    double maxBpmVal = -1.0;

    int rowCount = m_pModel->rowCount();
    for (int i = 0; i < rowCount; ++i) {
        QModelIndex index = m_pModel->index(i, bpmColumn);
        if (!index.isValid()) continue;
        double bpm = m_pModel->data(index).toDouble();
        if (bpm <= 0) continue;
        
        if (bpm > currentBpm) {
            double diff = bpm - currentBpm;
            if (diff < minAboveDiff) {
                minAboveDiff = diff;
                nextAboveIdx = i;
            }
        } else if (bpm < currentBpm) {
            double diff = currentBpm - bpm;
            if (diff < minBelowDiff) {
                minBelowDiff = diff;
                nextBelowIdx = i;
            }
        }

        if (bpm > maxBpmVal) {
            maxBpmVal = bpm;
            maxBpmIdx = i;
        }
    }

    auto setLabelFromIndex = [&](QLabel* pLabel, const QString& type, int idx) {
        if (idx == -1) {
            pLabel->setText(QString("%1: --").arg(type));
            return;
        }
        QModelIndex index = m_pModel->index(idx, 0);
        if (!index.isValid()) {
            pLabel->setText(QString("%1: --").arg(type));
            return;
        }
        TrackPointer pTrack = m_pTrackModel->getTrack(index);
        if (!pTrack) {
            pLabel->setText(QString("%1: --").arg(type));
            return;
        }
        pLabel->setText(QString("%1: %2 - %3 (%4)")
            .arg(type)
            .arg(pTrack->getArtist())
            .arg(pTrack->getTitle())
            .arg(QString::number(pTrack->getBpm(), 'f', 1)));
    };

    setLabelFromIndex(m_pNextAboveLabel, tr("Next Above"), nextAboveIdx);
    setLabelFromIndex(m_pNextBelowLabel, tr("Next Below"), nextBelowIdx);
    setLabelFromIndex(m_pMaxBpmLabel, tr("Max BPM"), maxBpmIdx);
}
