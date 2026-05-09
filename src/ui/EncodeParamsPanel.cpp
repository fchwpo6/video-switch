#include "EncodeParamsPanel.h"
#include <QFormLayout>

EncodeParamsPanel::EncodeParamsPanel(QWidget *parent) : QWidget(parent)
{
    setupUI();
}

void EncodeParamsPanel::setupUI()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(8);

    // Toggle button
    m_toggleBtn = new QPushButton("> Advanced");
    m_toggleBtn->setStyleSheet(
        "QPushButton { background: transparent; color: #61afef; border: none; "
        "text-align: left; padding: 4px 0; font-size: 12px; }"
        "QPushButton:hover { color: #98c379; }"
    );
    connect(m_toggleBtn, &QPushButton::clicked, this, &EncodeParamsPanel::onToggleExpand);
    layout->addWidget(m_toggleBtn);

    // Collapsible content
    m_contentArea = new QFrame();
    m_contentArea->setVisible(false);
    auto *contentLayout = new QFormLayout(m_contentArea);
    contentLayout->setSpacing(8);
    contentLayout->setContentsMargins(0, 8, 0, 0);

    auto labelStyle = "color: #7f848e; font-size: 11px;";
    auto comboStyle =
        "QComboBox { background: #21252b; color: #abb2bf; border: 1px solid #3e4451; "
        "border-radius: 4px; padding: 4px 8px; min-width: 120px; }"
        "QComboBox:hover { border-color: #61afef; }"
        "QComboBox::drop-down { border: none; width: 20px; }"
        "QComboBox QAbstractItemView { background: #21252b; color: #abb2bf; "
        "selection-background-color: #3e4451; border: 1px solid #3e4451; }";

    // Video codec
    auto *vcLabel = new QLabel("Video Codec");
    vcLabel->setStyleSheet(labelStyle);
    m_videoCodec = new QComboBox();
    m_videoCodec->addItems({"H.264", "H.265/HEVC", "VP9", "MPEG-4"});
    m_videoCodec->setStyleSheet(comboStyle);
    contentLayout->addRow(vcLabel, m_videoCodec);

    // Audio codec
    auto *acLabel = new QLabel("Audio Codec");
    acLabel->setStyleSheet(labelStyle);
    m_audioCodec = new QComboBox();
    m_audioCodec->addItems({"AAC", "MP3", "Opus"});
    m_audioCodec->setStyleSheet(comboStyle);
    contentLayout->addRow(acLabel, m_audioCodec);

    // Bitrate
    auto *brLabel = new QLabel("Bitrate");
    brLabel->setStyleSheet(labelStyle);
    m_bitrate = new QComboBox();
    m_bitrate->addItems({"Auto", "1 Mbps", "2 Mbps", "4 Mbps", "8 Mbps", "16 Mbps"});
    m_bitrate->setStyleSheet(comboStyle);
    contentLayout->addRow(brLabel, m_bitrate);

    // Resolution
    auto *resLabel = new QLabel("Resolution");
    resLabel->setStyleSheet(labelStyle);
    m_resolution = new QComboBox();
    m_resolution->addItems({"Original", "3840x2160 (4K)", "1920x1080 (1080p)",
                            "1280x720 (720p)", "854x480 (480p)", "640x360 (360p)"});
    m_resolution->setStyleSheet(comboStyle);
    contentLayout->addRow(resLabel, m_resolution);

    // FPS
    auto *fpsLabel = new QLabel("Frame Rate");
    fpsLabel->setStyleSheet(labelStyle);
    m_fps = new QComboBox();
    m_fps->addItems({"Original", "60 fps", "30 fps", "24 fps", "15 fps"});
    m_fps->setStyleSheet(comboStyle);
    contentLayout->addRow(fpsLabel, m_fps);

    layout->addWidget(m_contentArea);

    // Connect change signals
    auto notify = [this]() { emit configChanged(); };
    connect(m_videoCodec, &QComboBox::currentIndexChanged, this, notify);
    connect(m_audioCodec, &QComboBox::currentIndexChanged, this, notify);
    connect(m_bitrate, &QComboBox::currentIndexChanged, this, notify);
    connect(m_resolution, &QComboBox::currentIndexChanged, this, notify);
    connect(m_fps, &QComboBox::currentIndexChanged, this, notify);
}

void EncodeParamsPanel::onToggleExpand()
{
    m_expanded = !m_expanded;
    m_contentArea->setVisible(m_expanded);
    m_toggleBtn->setText(m_expanded ? "v Advanced" : "> Advanced");
    emit configChanged();
}

OutputConfig EncodeParamsPanel::getConfig() const
{
    OutputConfig c;

    // Video codec mapping
    static QHash<QString, QString> vcMap = {
        {"H.264", "h264"}, {"H.265/HEVC", "hevc"}, {"VP9", "vp9"}, {"MPEG-4", "mpeg4"}
    };
    c.videoCodec = vcMap.value(m_videoCodec->currentText(), "h264");

    // Audio codec mapping
    static QHash<QString, QString> acMap = {
        {"AAC", "aac"}, {"MP3", "mp3"}, {"Opus", "opus"}
    };
    c.audioCodec = acMap.value(m_audioCodec->currentText(), "aac");

    // Bitrate
    switch (m_bitrate->currentIndex()) {
        case 1: c.bitrate = 1000; break;
        case 2: c.bitrate = 2000; break;
        case 3: c.bitrate = 4000; break;
        case 4: c.bitrate = 8000; break;
        case 5: c.bitrate = 16000; break;
        default: c.bitrate = 0; break;
    }

    // Resolution
    switch (m_resolution->currentIndex()) {
        case 1: c.width = 3840; c.height = 2160; break;
        case 2: c.width = 1920; c.height = 1080; break;
        case 3: c.width = 1280; c.height = 720; break;
        case 4: c.width = 854;  c.height = 480; break;
        case 5: c.width = 640;  c.height = 360; break;
        default: break;
    }

    // FPS
    switch (m_fps->currentIndex()) {
        case 1: c.fps = 60; break;
        case 2: c.fps = 30; break;
        case 3: c.fps = 24; break;
        case 4: c.fps = 15; break;
        default: break;
    }

    return c;
}
