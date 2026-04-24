#pragma once

#include <QMap>
#include <QPointer>
#include <QWidget>
#include <QAbstractItemModel>

#include "library/trackmodel.h"

class WBpmHistogram : public QWidget {
    Q_OBJECT
  public:
    explicit WBpmHistogram(QWidget* parent = nullptr);
    void setTrackModel(QAbstractItemModel* pModel);
    void setMinimized(bool minimized);

  signals:
    void bucketClicked(int bpm);

  public slots:
    void setHighlightBpm(double bpm);

  protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

  private slots:
    void onModelChanged();

  private:
    void recalculate();
    QPointer<QAbstractItemModel> m_pModel;
    TrackModel* m_pTrackModel;
    QMap<int, int> m_buckets; // BPM bucket -> count
    bool m_minimized = false;
    int m_hoveredBucket = -1;
    int m_highlightBucket = -1;
};
