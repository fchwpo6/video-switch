#include "FileListPanel.h"
#include "TaskItemDelegate.h"
#include <QHBoxLayout>
#include <QUrl>

FileListPanel::FileListPanel(QWidget *parent) : QWidget(parent)
{
    setupUI();
}

void FileListPanel::setupUI()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    // Header
    auto *header = new QLabel("源视频文件");
    header->setStyleSheet("font-size: 13px; font-weight: bold; color: #abb2bf; padding: 4px 0;");
    layout->addWidget(header);

    // List
    m_listWidget = new QListWidget();
    m_listWidget->setDragDropMode(QAbstractItemView::InternalMove);
    m_listWidget->setDefaultDropAction(Qt::MoveAction);
    m_listWidget->setSelectionMode(QAbstractItemView::SingleSelection);
    m_listWidget->setItemDelegate(new TaskItemDelegate(m_listWidget));
    m_listWidget->setStyleSheet(
        "QListWidget { background: #21252b; border: 1px solid #3e4451; border-radius: 6px; }"
        "QListWidget::item { padding: 4px; }"
    );
    m_listWidget->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    layout->addWidget(m_listWidget, 1);

    // Buttons
    auto *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(8);

    m_addBtn = new QPushButton("添加文件...");
    m_addBtn->setStyleSheet(
        "QPushButton { background: #3e4451; color: #abb2bf; border: none; "
        "border-radius: 4px; padding: 6px 16px; }"
        "QPushButton:hover { background: #4b5262; }"
    );
    connect(m_addBtn, &QPushButton::clicked, this, &FileListPanel::onAddClicked);

    m_clearBtn = new QPushButton("清空列表");
    m_clearBtn->setStyleSheet(m_addBtn->styleSheet());
    connect(m_clearBtn, &QPushButton::clicked, this, &FileListPanel::onClearClicked);

    btnLayout->addWidget(m_addBtn);
    btnLayout->addWidget(m_clearBtn);
    btnLayout->addStretch();
    layout->addLayout(btnLayout);

    setAcceptDrops(true);
}

void FileListPanel::addFile(const QString &filePath)
{
    auto *item = new QListWidgetItem();
    item->setText(filePath);
    item->setData(Qt::UserRole, m_listWidget->count() + 1);
    item->setData(Qt::UserRole + 1, 0); // status: pending
    item->setData(Qt::UserRole + 2, 0); // progress
    m_listWidget->addItem(item);
    emit fileAdded(filePath);
}

QStringList FileListPanel::files() const
{
    QStringList result;
    for (int i = 0; i < m_listWidget->count(); i++) {
        result << m_listWidget->item(i)->text();
    }
    return result;
}

void FileListPanel::clearFiles()
{
    m_listWidget->clear();
    emit filesCleared();
}

void FileListPanel::updateTaskStatus(int taskId, int status, int progress, const QString &errorMsg)
{
    for (int i = 0; i < m_listWidget->count(); i++) {
        auto *item = m_listWidget->item(i);
        if (item->data(Qt::UserRole).toInt() == taskId) {
            item->setData(Qt::UserRole + 1, status);
            item->setData(Qt::UserRole + 2, progress);
            if (!errorMsg.isEmpty()) {
                item->setToolTip(errorMsg);
            }
            m_listWidget->update();
            break;
        }
    }
}

void FileListPanel::onAddClicked()
{
    QStringList files = QFileDialog::getOpenFileNames(
        this, "选择视频文件", QString(),
        "视频文件 (*.mp4 *.mkv *.avi *.mov *.webm *.wmv *.flv *.m4v *.ts);;所有文件 (*)");
    for (const auto &f : files) {
        addFile(f);
    }
}

void FileListPanel::onClearClicked()
{
    clearFiles();
}

void FileListPanel::onItemRemoveRequested(int row)
{
    if (row >= 0 && row < m_listWidget->count()) {
        auto *item = m_listWidget->takeItem(row);
        emit fileRemoved(item->data(Qt::UserRole).toInt());
        delete item;
    }
}

void FileListPanel::dragEnterEvent(QDragEnterEvent *event)
{
    if (event->mimeData()->hasUrls()) {
        event->acceptProposedAction();
    }
}

void FileListPanel::dropEvent(QDropEvent *event)
{
    for (const QUrl &url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            addFile(url.toLocalFile());
        }
    }
}
