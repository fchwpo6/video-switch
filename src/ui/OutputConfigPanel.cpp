#include "OutputConfigPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QFileDialog>

OutputConfigPanel::OutputConfigPanel(QWidget *parent) : QWidget(parent)
{
    setupUI();
}

void OutputConfigPanel::setupUI()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(16);

    // Header
    auto *header = new QLabel("输出设置");
    header->setStyleSheet("font-size: 13px; font-weight: bold; color: #abb2bf; padding: 4px 0;");
    layout->addWidget(header);

    // Output directory
    auto *dirLabel = new QLabel("输出目录");
    dirLabel->setStyleSheet("color: #7f848e; font-size: 11px;");
    layout->addWidget(dirLabel);

    auto *dirLayout = new QHBoxLayout();
    m_outputDirEdit = new QLineEdit();
    m_outputDirEdit->setPlaceholderText("选择视频输出目录...");
    m_outputDirEdit->setStyleSheet(
        "QLineEdit { background: #21252b; color: #abb2bf; border: 1px solid #3e4451; "
        "border-radius: 4px; padding: 6px; }"
        "QLineEdit:focus { border-color: #61afef; }"
    );
    m_outputDirEdit->setReadOnly(true);

    m_browseBtn = new QPushButton("浏览...");
    m_browseBtn->setStyleSheet(
        "QPushButton { background: #3e4451; color: #abb2bf; border: none; "
        "border-radius: 4px; padding: 6px 14px; }"
        "QPushButton:hover { background: #4b5262; }"
    );
    connect(m_browseBtn, &QPushButton::clicked, this, &OutputConfigPanel::onBrowseOutput);

    dirLayout->addWidget(m_outputDirEdit, 1);
    dirLayout->addWidget(m_browseBtn);
    layout->addLayout(dirLayout);

    // Output format
    auto *fmtLabel = new QLabel("输出格式");
    fmtLabel->setStyleSheet("color: #7f848e; font-size: 11px;");
    layout->addWidget(fmtLabel);

    m_formatGroup = new QButtonGroup(this);
    auto *fmtGrid = new QGridLayout();
    fmtGrid->setSpacing(6);

    auto addFmtBtn = [&](const QString &label, const QString &value, int row, int col) {
        auto *btn = new QRadioButton(label);
        btn->setStyleSheet(
            "QRadioButton { color: #abb2bf; spacing: 4px; }"
            "QRadioButton::indicator { width: 14px; height: 14px; }"
            "QRadioButton::indicator:checked { background: #61afef; border-radius: 7px; }"
        );
        btn->setProperty("format", value);
        m_formatGroup->addButton(btn);
        fmtGrid->addWidget(btn, row, col);
    };

    addFmtBtn("MP4", "mp4", 0, 0);
    addFmtBtn("MKV", "mkv", 0, 1);
    addFmtBtn("WebM", "webm", 0, 2);
    addFmtBtn("AVI", "avi", 1, 0);
    addFmtBtn("MOV", "mov", 1, 1);
    addFmtBtn("GIF", "gif", 1, 2);

    // Default select MP4
    if (auto *first = qobject_cast<QRadioButton*>(m_formatGroup->buttons().first())) {
        first->setChecked(true);
    }

    layout->addLayout(fmtGrid);
    layout->addStretch();

    connect(m_formatGroup, &QButtonGroup::buttonClicked, this, &OutputConfigPanel::configChanged);
}

void OutputConfigPanel::onBrowseOutput()
{
    QString dir = QFileDialog::getExistingDirectory(this, "选择输出目录");
    if (!dir.isEmpty()) {
        m_outputDirEdit->setText(dir);
        emit configChanged();
    }
}

QString OutputConfigPanel::outputDir() const
{
    return m_outputDirEdit->text();
}

QString OutputConfigPanel::outputFormat() const
{
    auto *btn = m_formatGroup->checkedButton();
    return btn ? btn->property("format").toString() : "mp4";
}
