#include "widget/wplaylistdashboard.h"
#include <QHBoxLayout>
#include <QFrame>
#include <QEvent>
#include "widget/wlibrary.h"
#include "widget/wtracktableview.h"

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
    connect(m_pHistogram, &WBpmHistogram::selectTracksBpmClicked, this, &WPlaylistDashboard::selectTracksBpmClicked);
    connect(m_pHistogram, &WBpmHistogram::filterTracksBpmClicked, this, &WPlaylistDashboard::filterTracksBpmClicked);
    connect(m_pHistogram, &WBpmHistogram::clearFilterClicked, this, &WPlaylistDashboard::clearFilterClicked);

    setFixedHeight(160);
    setStyleSheet(QStringLiteral("WPlaylistDashboard { border-top: 1px solid #444; }"));
    
    updateLabelStyles();
    setVisible(false);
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

void WPlaylistDashboard::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::StyleChange || event->type() == QEvent::PaletteChange) {
        updateLabelStyles();
    }
}

void WPlaylistDashboard::updateLabelStyles() {
    QColor bgColor = palette().color(QPalette::Window);
    QColor textColorObj = palette().color(QPalette::WindowText);
    
    WLibrary* pLibrary = nullptr;
    if (parentWidget()) {
        pLibrary = qobject_cast<WLibrary*>(parentWidget());
    }
    
    if (pLibrary && pLibrary->getCurrentTrackTableView()) {
        QPalette tablePalette = pLibrary->getCurrentTrackTableView()->palette();
        bgColor = tablePalette.color(QPalette::Base);
        textColorObj = tablePalette.color(QPalette::Text);
    } else if (parentWidget()) {
        bgColor = parentWidget()->palette().color(QPalette::Window);
        textColorObj = parentWidget()->palette().color(QPalette::WindowText);
    }
    
    double bgLuminance = 0.299 * bgColor.red() + 0.587 * bgColor.green() + 0.114 * bgColor.blue();
    double textLuminance = 0.299 * textColorObj.red() + 0.587 * textColorObj.green() + 0.114 * textColorObj.blue();
    
    // Default to dark theme (light text) since almost all Mixxx skins are dark,
    // and only use light theme (dark text) if the background is light and the text is dark.
    bool isDarkTheme = true;
    if (bgLuminance >= 128 && textLuminance < 128) {
        isDarkTheme = false;
    }
    
    QString textColor;
    QString titleColor;
    QString secondaryColor;
    
    if (isDarkTheme) {
        // Dark theme -> use light text
        textColor = QStringLiteral("#ffffff");
        titleColor = QStringLiteral("#f0bb2b");     // Classic yellow title
        secondaryColor = QStringLiteral("#c8c8c8"); // Brighter secondary text
    } else {
        // Light theme -> use dark text
        textColor = QStringLiteral("#202020");
        titleColor = QStringLiteral("#8b6508");     // Muted gold/brown title
        secondaryColor = QStringLiteral("#606060"); // Muted secondary text
    }
    
    if (textColor == m_currentTextColor &&
            titleColor == m_currentTitleColor &&
            secondaryColor == m_currentSecondaryColor) {
        return; // Avoid infinite style change recursion cascade
    }

    m_currentTextColor = textColor;
    m_currentTitleColor = titleColor;
    m_currentSecondaryColor = secondaryColor;

    m_pStats->updateStyles(textColor, titleColor, secondaryColor);
    m_pRecommendations->updateStyles(textColor, titleColor, secondaryColor);
}
