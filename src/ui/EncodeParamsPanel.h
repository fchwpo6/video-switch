#ifndef ENCODEPARAMSPANEL_H
#define ENCODEPARAMSPANEL_H

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QFrame>

#include "core/OutputConfig.h"

class EncodeParamsPanel : public QWidget
{
    Q_OBJECT

public:
    explicit EncodeParamsPanel(QWidget *parent = nullptr);
    OutputConfig getConfig() const;

signals:
    void configChanged();

private slots:
    void onToggleExpand();

private:
    QFrame *m_contentArea;
    QPushButton *m_toggleBtn;
    QComboBox *m_videoCodec;
    QComboBox *m_audioCodec;
    QComboBox *m_bitrate;
    QComboBox *m_resolution;
    QComboBox *m_fps;
    bool m_expanded = false;

    void setupUI();
};

#endif
