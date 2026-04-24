#include "widget/wplaylistdashboard.h"
#include <QHBoxLayout>
#include <QFrame>

#include "moc_wplaylistdashboard.cpp"

WPlaylistDashboard::WPlaylistDashboard(QWidget* parent)
        : QWidget(parent),
          WBaseWidget(this) {
    auto* pLayout = new QHBoxLayout(this);
    pLayout->setContentsMargins(5, 5, 5, 5);
    pLayout->setSpacing(0);

    m_pHistogram = new WBpmHistogram(this);
    m_pStats = new WPlaylistStats(this);
    m_pRecommendations = new WAutoDjRecommendations(this);

    auto addSeparator = [&]() {
        auto* pLine = new QFrame(this);
        pLine->setFrameShape(QFrame::VLine);
        pLine->setFrameShadow(QFrame::Sunken);
        pLine->setStyleSheet("color: #444;"); // Subtle divider
        return pLine;
    };

    pLayout->addWidget(m_pHistogram, 3);
    pLayout->addWidget(addSeparator());
    pLayout->addWidget(m_pStats, 1);
    pLayout->addWidget(addSeparator());
    pLayout->addWidget(m_pRecommendations, 3);

    connect(m_pHistogram, &WBpmHistogram::bucketClicked, this, &WPlaylistDashboard::bucketClicked);

    setFixedHeight(160);
    
    // Seamless styling: use theme colors
    setAutoFillBackground(true);
    QPalette pal = palette();
    QColor baseColor = pal.color(QPalette::Window);
    pal.setColor(QPalette::Window, baseColor.darker(110));
    setPalette(pal);
    
    // Add a top border and ensure we don't force children to be black
    setStyleSheet(QString("WPlaylistDashboard { border-top: 1px solid #444; background-color: %1; }")
                  .arg(pal.color(QPalette::Window).name()));
    
    show(); // Force show
}

void WPlaylistDashboard::setTrackModel(QAbstractItemModel* model) {
    m_pHistogram->setTrackModel(model);
    m_pStats->setTrackModel(model);
    m_pRecommendations->setTrackModel(model);
}

void WPlaylistDashboard::setHighlightBpm(double bpm) {
    m_pHistogram->setHighlightBpm(bpm);
}

void WPlaylistDashboard::slotEnable(bool enable) {
    setVisible(enable);
}
