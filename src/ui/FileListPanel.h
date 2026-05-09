#ifndef FILELISTPANEL_H
#define FILELISTPANEL_H

#include <QWidget>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QLabel>

class FileListPanel : public QWidget
{
    Q_OBJECT

public:
    explicit FileListPanel(QWidget *parent = nullptr);

    void addFile(const QString &filePath);
    QStringList files() const;
    void clearFiles();
    void updateTaskStatus(int taskId, int status, int progress, const QString &errorMsg);

signals:
    void fileAdded(const QString &filePath);
    void fileRemoved(int taskId);
    void filesCleared();

private slots:
    void onAddClicked();
    void onClearClicked();
    void onItemRemoveRequested(int row);

private:
    QListWidget *m_listWidget;
    QPushButton *m_addBtn;
    QPushButton *m_clearBtn;

    void setupUI();

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
};

#endif
