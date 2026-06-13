#pragma once

#include <QWidget>
#include <QLabel>
#include <QPointer>
#include <QAbstractItemModel>
#include <QTimer>

#include "library/trackmodel.h"
#include "control/controlproxy.h"

class WAutoDjRecommendations : public QWidget {
    Q_OBJECT
  public:
    explicit WAutoDjRecommendations(QWidget* parent = nullptr);
    void setTrackModel(QAbstractItemModel* model);
    void updateStyles(const QString& textColor, const QString& titleColor, const QString& secondaryColor);

  private slots:
    void onModelChanged();
    void onPlayerChanged();
    void updateRecommendations();

  private:
    QPointer<QAbstractItemModel> m_pModel;
    TrackModel* m_pTrackModel;
    
    QLabel* m_pTitleLabel;
    QLabel* m_pMessageLabel;
    QLabel* m_pNextAboveLabel;
    QLabel* m_pNextBelowLabel;
    QLabel* m_pBestMatchLabel;

    ControlProxy* m_pAutoDjEnabled;
    QTimer m_updateTimer;
};
