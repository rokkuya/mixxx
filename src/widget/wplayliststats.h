#pragma once

#include <QWidget>
#include <QLabel>
#include <QPointer>
#include <QAbstractItemModel>

#include "library/trackmodel.h"

class WPlaylistStats : public QWidget {
    Q_OBJECT
  public:
    explicit WPlaylistStats(QWidget* parent = nullptr);
    void setTrackModel(QAbstractItemModel* model);

  private slots:
    void onModelChanged();

  private:
    void recalculate();
    QPointer<QAbstractItemModel> m_pModel;
    TrackModel* m_pTrackModel;
    QLabel* m_pMinLabel;
    QLabel* m_pMaxLabel;
    QLabel* m_pAvgLabel;
    QLabel* m_pMedianLabel;
};
