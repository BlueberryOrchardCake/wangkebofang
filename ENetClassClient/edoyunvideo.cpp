#include "edoyunvideo.h"
#include "Common.h"
#include "MediaPlayer.h"
#include <QSGSimpleTextureNode>
#include <QSGFlatColorMaterial>


/**
 * @brief 获取音量
 * 直接代理调用 VLC 的音频模块。
 */
int EdoyunVideo::volume() const
{
    return m_audio->volume();
}

/**
 * @brief 设置音量
 * 设置后发射 volumeChanged()，让 QML 同步 UI。
 */
void EdoyunVideo::setVolume(int volume)
{
    m_audio->setVolume(volume);
    emit volumeChanged();
}


/**
 * @brief 获取播放进度
 * VLC 播放器返回一个 0~1 的 position。
 */
qreal EdoyunVideo::position() const
{
    return m_player->position();
}


/**
 * @brief 设置播放进度（拖动进度条）
 * 注意：VLC 的 position 是浮点数，0 表示开始，1 表示结束。
 */
void EdoyunVideo::setPosition(qreal position)
{
    qDebug().nospace()<<__FILE__<<"("<<__LINE__<<")<"<<__FUNCTION__<<">  set pos:"<<position;

    m_player->setPosition(position);

    qDebug().nospace()<<__FILE__<<"("<<__LINE__<<")<"<<__FUNCTION__<<">  now pos:"<<m_player->position();
}


/**
 * @brief 返回当前视频 URL
 */
QUrl EdoyunVideo::url() const
{
    if (m_media)
        return QUrl(m_media->currentLocation());
    return QUrl();
}


/**
 * @brief 设置播放 URL
 *
 * 这是播放流程的核心步骤：
 * 1. 停止旧播放
 * 2. 构造 VlcMedia（本地文件 or 网络 URL）
 * 3. 调用 m_player->open / openOnly
 * 4. 设置 VLC->Qt 的视频帧回调 setCallbacks()
 */
void EdoyunVideo::setUrl(const QUrl &url)
{
    m_player->stop();

    // 释放旧媒体
    if (m_media) {
        m_media->deleteLater();
    }

    // 创建新的 VLC media
    if (url.isLocalFile()) {
        m_media = new VlcMedia(url.toLocalFile(), true, m_instance);
    } else {
        m_media = new VlcMedia(url.toString(QUrl::FullyEncoded), false, m_instance);
    }

    // 根据 autoplay 决定自动播放
    if (m_autoplay) {
        m_player->open(m_media);
    } else {
        m_player->openOnly(m_media);
    }

    // 关键！
    // 注册 VLC 的帧回调，使 VLC 解码的视频帧写入我们的缓冲区
    setCallbacks(m_player);
}


/**
 * @brief 获取 VLC 播放状态
 * Idle / Playing / Paused / Error 等
 */
int EdoyunVideo::status() const
{
    return m_player->state();
}


/**
 * @brief 是否允许 seek（某些流式媒体不允许）
 */
bool EdoyunVideo::seekable() const
{
    return m_player->seekable();
}


bool EdoyunVideo::autoplay() const
{
    return m_autoplay;
}


/**
 * @brief 设置 autoplay 标志
 */
void EdoyunVideo::setAutoplay(bool autoplay)
{
    m_autoplay = autoplay;
    emit autoplayChanged();
}


/**
 * @brief 获取当前播放时间，格式化成 00:00:00
 */
QString EdoyunVideo::getCurTime()
{
    qint64 t = m_player->time() / 1000;

    qlonglong sec = t % 60;
    t/=60;
    qlonglong min = t % 60;
    t/=60;
    qlonglong hour = t;

    return QString("%1:%2:%3")
        .arg(hour, 2, 10, QChar('0'))
        .arg(min, 2, 10, QChar('0'))
        .arg(sec, 2, 10, QChar('0'));
}


/**
 * @brief 获取总时长
 */
QString EdoyunVideo::getMaxTime()
{
    qint64 t = m_player->length() / 1000;

    qlonglong sec = t % 60;
    t/=60;
    qlonglong min = t % 60;
    t/=60;
    qlonglong hour = t;

    return QString("%1:%2:%3")
        .arg(hour, 2, 10, QChar('0'))
        .arg(min, 2, 10, QChar('0'))
        .arg(sec, 2, 10, QChar('0'));
}


/**
 * @brief 播放
 */
void EdoyunVideo::play()
{
    m_player->play();

    // 若不是暂停状态，重新绑定回调（VLC 可能会重建渲染）
    if (m_player->state() != Vlc::Paused)
        setCallbacks(m_player);
}


/**
 * @brief 暂停
 */
void EdoyunVideo::pause()
{
    m_player->pause();
}


/**
 * @brief 停止播放并清屏
 */
void EdoyunVideo::stop()
{
    m_player->stop();
    unsetCallbacks(m_player);

    m_frame = QImage(width(), height(), QImage::Format_RGB32);
    m_frame.fill(Qt::black);

    update();
}


/**
 * @brief 构造函数
 *
 * 完成：
 * 1. 创建 VLC instance/media player/audio/video
 * 2. 初始化 OpenGL 渲染资源
 * 3. 连接 VLC 回调的信号（positionChanged / seekableChanged）
 */
EdoyunVideo::EdoyunVideo(QQuickItem *parent)
    : QQuickItem(parent)
    , m_volume(50)
    , m_position(0)
    , m_status(0)
    , m_seekable(true)
    , m_autoplay(false)
    , m_instance(nullptr)
    , m_video(nullptr)
    , m_audio(nullptr)
    , m_media(nullptr)
    , m_player(nullptr)
    , m_texture(nullptr)
    , m_frame(width(),height(),QImage::Format_RGB32)
    , m_paintDone(false)
    , m_size(0, 0)
{
    // 允许自定义 OpenGL 内容
    setFlag(ItemHasContents, true);

    // 创建 VLC 播放引擎
    m_instance = new VlcInstance(VlcCommon::args(), this);
    m_player = new VlcMediaPlayer(m_instance);
    m_audio  = new VlcAudio(m_player);
    m_video  = new VlcVideo(m_player);

    // 当一帧解码完成后发信号到 UI 线程 -> update()
    connect(this, &EdoyunVideo::frameDone,
            this, &EdoyunVideo::update,
            Qt::QueuedConnection);

    connect(m_player, &VlcMediaPlayer::positionChanged,
            this, &EdoyunVideo::positionChanged);

    connect(m_player, &VlcMediaPlayer::seekableChanged,
            this, &EdoyunVideo::seekableChanged);

    m_frame.fill(Qt::black);
}


/**
 * @brief 析构函数，释放 VLC 资源
 */
EdoyunVideo::~EdoyunVideo()
{
    if (m_player) m_player->stop();

    delete m_audio;
    delete m_video;
    delete m_media;
    delete m_player;
    delete m_instance;
}


/**
 * @brief 核心绘制：把 QImage 转成 OpenGL 纹理并绘制
 *
 * Qt SceneGraph 渲染流程：
 * VLC 解码帧 → 写到 m_buffer → 转 QImage(m_frame) → 转 OpenGL 纹理 m_texture → QML 显示
 */
QSGNode *EdoyunVideo::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    QSGGeometryNode* geoNode = dynamic_cast<QSGGeometryNode*>(node);
    QSGGeometry* geometry = nullptr;

    int area = int(width() * height());

    if (!geoNode)
    {
        // 第一次创建渲染节点
        geoNode = new QSGGeometryNode();
        geometry = new QSGGeometry(QSGGeometry::defaultAttributes_Point2D(), 6);
        geometry->setDrawingMode(QSGGeometry::DrawTriangles);
        geoNode->setGeometry(geometry);
        geoNode->setFlag(QSGGeometryNode::OwnsGeometry);

        // 创建纹理节点
        QSGSimpleTextureNode* texture = new QSGSimpleTextureNode;

        if (!m_frame.isNull() && m_frame.width()*m_frame.height() != area)
            m_frame = m_frame.scaled(width(), height());

        m_texture = window()->createTextureFromImage(m_frame);
        texture->setTexture(m_texture);
        texture->setRect(0, 0, width(), height());
        texture->setFiltering(QSGTexture::Nearest);

        geoNode->appendChildNode(texture);

        QSGFlatColorMaterial* m = new QSGFlatColorMaterial;
        m->setColor(Qt::transparent);
        geoNode->setMaterial(m);
    }
    else
    {
        // 刷新纹理
        QSGSimpleTextureNode* texture = (QSGSimpleTextureNode*)geoNode->childAtIndex(0);

        if (!m_frame.isNull() && m_frame.width()*m_frame.height() != area)
            m_frame = m_frame.scaled(width(), height());

        m_texture = window()->createTextureFromImage(m_frame);
        texture->setTexture(m_texture);
        texture->setRect(0, 0, width(), height());
        texture->setFiltering(QSGTexture::Nearest);
    }

    // 设置矩形区域（两个三角形）
    QSGGeometry::Point2D* points = geoNode->geometry()->vertexDataAsPoint2D();
    float w = float(width());
    float h = float(height());

    float pts[6][2] = {
        {0,0},{w,0},{w,h},
        {w,h},{0,h},{0,0}
    };
    for (int i = 0; i < 6; i++)
        points[i].set(pts[i][0], pts[i][1]);

    return geoNode;
}


/**
 * @brief QML 控件尺寸变化时，自动缩放视频帧
 */
void EdoyunVideo::geometryChange(const QRectF &, const QRectF &)
{
    if (!m_frame.isNull()) {
        if (m_frame.width() * m_frame.height() != int(width()*height()))
            m_frame = m_frame.scaled(width(), height());
    }
}


/**
 * @brief VLC 请求写入下一帧数据时调用
 * 返回给 VLC 解码线程一个可写的 buffer。
 */
void *EdoyunVideo::lockCallback(void **planes)
{
    m_mutex.lock();
    *planes = m_buffer.data();
    return nullptr;
}


/**
 * @brief VLC 解码完一帧后调用，将数据转 QImage。
 *
 * 注意：此回调不在 UI 线程，所以不能直接 update()。
 * 只能发信号 frameDone()，再让 UI 线程 update。
 */
void EdoyunVideo::unlockCallback(void *, void * const *planes)
{
    unsigned char* data = (unsigned char*)*planes;

    if (!m_paintDone) {
        m_frame = QImage(data, m_size.width(), m_size.height(), QImage::Format_RGB32);
        m_paintDone = true;
    }

    m_mutex.unlock();

    emit frameDone();  // 通知 UI 线程刷新
}


/**
 * @brief VLC 表示该帧已可显示（这里不用处理）
 */
void EdoyunVideo::displayCallback(void *)
{}


/**
 * @brief VLC 告诉我们视频格式（宽高、像素格式）
 * 分配解码帧的 buffer。
 */
unsigned int EdoyunVideo::formatCallback(char *chroma,
                                         unsigned int *width, unsigned int *height,
                                         unsigned int *pitches, unsigned int *lines)
{
    // 设置像素格式 RV32 = 32 位 RGB
    qstrcpy(chroma, "RV32");

    m_size = QSize(*width, *height);

    *pitches = (*width) * 4;       // 每行字节数
    *lines   = (*height);

    // 分配 VLC 解码缓冲区
    m_buffer.resize((*pitches) * (*lines));

    return m_buffer.size();
}


void EdoyunVideo::formatCleanUpCallback()
{
    // 此处暂无资源需要清理
}


/**
 * @brief Qt 清理图形资源，例如窗口关闭时
 */
void EdoyunVideo::releaseResources()
{
    m_player->stop();
    if (m_texture) {
        delete m_texture;
        m_texture = nullptr;
    }
}
