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
    void trackDoubleClicked(TrackId trackId);

  public slots:
    void setHighlightBpm(double bpm);
    void slotEnable(bool enable);

  private:
    WBpmHistogram* m_pHistogram;
    WPlaylistStats* m_pStats;
    WAutoDjRecommendations* m_pRecommendations;
};
