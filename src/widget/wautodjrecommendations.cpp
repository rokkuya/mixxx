#include "widget/wautodjrecommendations.h"
#include <QVBoxLayout>
#include "mixer/playerinfo.h"
#include "control/controlobject.h"
#include "track/keyutils.h"

#include "moc_wautodjrecommendations.cpp"

WAutoDjRecommendations::WAutoDjRecommendations(QWidget* parent)
        : QWidget(parent),
          m_pTrackModel(nullptr) {
    auto* pLayout = new QVBoxLayout(this);
    pLayout->setContentsMargins(10, 5, 10, 5);
    pLayout->setSpacing(5);

    m_pTitleLabel = new QLabel(tr("<b>RECOMMENDATIONS</b>"), this);
    pLayout->addWidget(m_pTitleLabel);

    m_pMessageLabel = new QLabel(this);
    m_pMessageLabel->setAlignment(Qt::AlignCenter);
    m_pMessageLabel->setWordWrap(true);
    pLayout->addWidget(m_pMessageLabel);

    m_pNextAboveLabel = new QLabel(this);
    m_pNextBelowLabel = new QLabel(this);
    m_pBestMatchLabel = new QLabel(this);

    pLayout->addWidget(m_pNextAboveLabel);
    pLayout->addWidget(m_pNextBelowLabel);
    pLayout->addWidget(m_pBestMatchLabel);
    pLayout->addStretch();

    m_pAutoDjEnabled = new ControlProxy("[AutoDJ]", "enabled", this);
    m_pAutoDjEnabled->connectValueChanged(this, &WAutoDjRecommendations::onPlayerChanged);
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
        m_pBestMatchLabel->hide();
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
        m_pBestMatchLabel->hide();
        return;
    }

    TrackPointer pCurrent = PlayerInfo::instance().getCurrentPlayingTrack();
    if (!pCurrent || !m_pModel || !m_pTrackModel || m_pModel->rowCount() == 0) {
        m_pMessageLabel->setText(tr("No playlist or song playing"));
        m_pMessageLabel->show();
        m_pNextAboveLabel->hide();
        m_pNextBelowLabel->hide();
        m_pBestMatchLabel->hide();
        return;
    }

    m_pMessageLabel->hide();
    m_pNextAboveLabel->show();
    m_pNextBelowLabel->show();
    m_pBestMatchLabel->show();

    double currentBpm = pCurrent->getBpm();
    mixxx::track::io::key::ChromaticKey currentKey = pCurrent->getKey();
    int bpmColumn = m_pTrackModel->columnIndexFromSortColumnId(TrackModel::SortColumnId::Bpm);
    int keyColumn = m_pTrackModel->columnIndexFromSortColumnId(TrackModel::SortColumnId::Key);
    if (bpmColumn == -1 || keyColumn == -1) {
        return;
    }

    bool hasKey = (currentKey != mixxx::track::io::key::ChromaticKey::INVALID);
    QList<mixxx::track::io::key::ChromaticKey> compatibleKeys;
    if (hasKey) {
        compatibleKeys = KeyUtils::getCompatibleKeys(currentKey);
    }

    int nextAboveIdx = -1;
    int nextBelowIdx = -1;
    int bestMatchIdx = -1;
    double minAboveDiff = 1000.0;
    double minBelowDiff = 1000.0;
    double minBestDiff = 1000.0;

    int rowCount = m_pModel->rowCount();

    if (hasKey) {
        for (int i = 0; i < rowCount; ++i) {
            QModelIndex bpmIndex = m_pModel->index(i, bpmColumn);
            if (!bpmIndex.isValid()) continue;
            
            double bpm = m_pModel->data(bpmIndex).toDouble();
            if (bpm <= 0) continue;
            
            QModelIndex keyIndex = m_pModel->index(i, keyColumn);
            if (!keyIndex.isValid()) continue;
            
            QString keyText = m_pModel->data(keyIndex).toString();
            mixxx::track::io::key::ChromaticKey trackKey = KeyUtils::guessKeyFromText(keyText);
            if (!compatibleKeys.contains(trackKey)) {
                continue;
            }
            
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
            
            double diff = std::abs(bpm - currentBpm);
            if (diff < minBestDiff) {
                minBestDiff = diff;
                bestMatchIdx = i;
            }
        }
    }

    bool isHarmonic = hasKey && (nextAboveIdx != -1 || nextBelowIdx != -1 || bestMatchIdx != -1);

    if (!isHarmonic) {
        minAboveDiff = 1000.0;
        minBelowDiff = 1000.0;
        minBestDiff = 1000.0;
        nextAboveIdx = -1;
        nextBelowIdx = -1;
        bestMatchIdx = -1;

        for (int i = 0; i < rowCount; ++i) {
            QModelIndex bpmIndex = m_pModel->index(i, bpmColumn);
            if (!bpmIndex.isValid()) continue;
            
            double bpm = m_pModel->data(bpmIndex).toDouble();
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
            
            double diff = std::abs(bpm - currentBpm);
            if (diff < minBestDiff) {
                minBestDiff = diff;
                bestMatchIdx = i;
            }
        }
    }

    QString labelAbove;
    QString labelBelow;
    QString labelBest;

    if (isHarmonic) {
        labelAbove = tr("Next Compatible Above");
        labelBelow = tr("Next Compatible Below");
        labelBest = tr("Best Harmonic Match");
    } else if (hasKey) {
        labelAbove = tr("Next Above (No key match)");
        labelBelow = tr("Next Below (No key match)");
        labelBest = tr("Best BPM Match (No key match)");
    } else {
        labelAbove = tr("Next Above");
        labelBelow = tr("Next Below");
        labelBest = tr("Best BPM Match");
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
        
        QString keyStr = pTrack->getKeyText();
        if (keyStr.isEmpty()) {
            pLabel->setText(QString("%1: %2 - %3 (%4)")
                .arg(type)
                .arg(pTrack->getArtist())
                .arg(pTrack->getTitle())
                .arg(QString::number(pTrack->getBpm(), 'f', 1)));
        } else {
            pLabel->setText(QString("%1: %2 - %3 (%4, %5)")
                .arg(type)
                .arg(pTrack->getArtist())
                .arg(pTrack->getTitle())
                .arg(QString::number(pTrack->getBpm(), 'f', 1))
                .arg(keyStr));
        }
    };

    setLabelFromIndex(m_pNextAboveLabel, labelAbove, nextAboveIdx);
    setLabelFromIndex(m_pNextBelowLabel, labelBelow, nextBelowIdx);
    setLabelFromIndex(m_pBestMatchLabel, labelBest, bestMatchIdx);
}

void WAutoDjRecommendations::updateStyles(const QString& textColor, const QString& titleColor, const QString& secondaryColor) {
    m_pTitleLabel->setStyleSheet(QStringLiteral("color: %1;").arg(titleColor));
    m_pMessageLabel->setStyleSheet(QStringLiteral("color: %1;").arg(secondaryColor));
    m_pNextAboveLabel->setStyleSheet(QStringLiteral("color: %1;").arg(textColor));
    m_pNextBelowLabel->setStyleSheet(QStringLiteral("color: %1;").arg(textColor));
    m_pBestMatchLabel->setStyleSheet(QStringLiteral("color: %1;").arg(textColor));
}
