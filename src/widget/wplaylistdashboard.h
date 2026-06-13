#pragma once

#include <QWidget>

#include "widget/wbasewidget.h"
#include "widget/wbpmhistogram.h"
#include "widget/wplayliststats.h"
#include "widget/wautodjrecommendations.h"

class WPlaylistDashboard : public QWidget, public WBaseWidget {
    Q_OBJECT
  public:
    explicit WPlaylistDashboard(QWidget* parent = nullptr);
    void setTrackModel(QAbstractItemModel* model);

  signals:
    void bucketClicked(int bpm);
    void selectTracksBpmClicked(int minBpm, int maxBpm);
    void filterTracksBpmClicked(int minBpm, int maxBpm);
    void clearFilterClicked();
    void trackDoubleClicked(TrackId trackId);

  public slots:
    void setHighlightBpm(double bpm);
    void slotEnable(bool enable);

  protected:
    void changeEvent(QEvent* event) override;

  private:
    void updateLabelStyles();

    QString m_currentTextColor;
    QString m_currentTitleColor;
    QString m_currentSecondaryColor;

    WBpmHistogram* m_pHistogram;
    WPlaylistStats* m_pStats;
    WAutoDjRecommendations* m_pRecommendations;
};
