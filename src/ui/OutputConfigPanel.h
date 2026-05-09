#ifndef OUTPUTCONFIGPANEL_H
#define OUTPUTCONFIGPANEL_H

#include <QWidget>
#include <QLineEdit>
#include <QComboBox>
#include <QPushButton>
#include <QButtonGroup>
#include <QRadioButton>

class OutputConfigPanel : public QWidget
{
    Q_OBJECT

public:
    explicit OutputConfigPanel(QWidget *parent = nullptr);

    QString outputDir() const;
    QString outputFormat() const;

signals:
    void configChanged();

private slots:
    void onBrowseOutput();

private:
    QLineEdit *m_outputDirEdit;
    QPushButton *m_browseBtn;
    QButtonGroup *m_formatGroup;

    void setupUI();
};

#endif
