#ifndef EDOYUNVIDEO_H
#define EDOYUNVIDEO_H

#include <QQuickItem>
#include <QSGTexture>
#include <QImage>
#include <QSGNode>
#include <QMutex>

// VLC-Qt 相关封装类（用于控制 VLC 播放器实例和媒体）
#include "Instance.h"
#include "Video.h"
#include "Audio.h"
#include "Media.h"
#include "VideoMemoryStream.h"

/**
 * @brief EdoyunVideo
 *
 * 这是一个自定义的 QML 视频播放控件，用于在 QtQuick/QML 中播放视频。
 *
 * 功能特点：
 * 1. 基于 VLC 播放器（libVLC）做底层解码
 * 2. 基于 Qt SceneGraph（QSG）进行视频帧渲染
 * 3. 提供 Q_PROPERTY/Q_INVOKABLE，使 QML 可控制播放行为
 * 4. 通过 VLC 回调（lock/unlock/format）接收解码后的原始视频帧
 * 5. 使用 QImage + QSGTexture 将视频帧显示在 QML 界面中
 *
 * EdoyunVideo 本质上是 “VLC 解码” 与 “Qt Quick 渲染” 的桥接层。
 */
class EdoyunVideo : public QQuickItem, public VlcVideoMemoryStream
{
    Q_OBJECT

    // QML 可访问的属性（Q_PROPERTY 让 QML 与 C++ 双向绑定）
    Q_PROPERTY(bool autoplay READ autoplay WRITE setAutoplay NOTIFY autoplayChanged)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY volumeChanged)
    Q_PROPERTY(qreal position READ position WRITE setPosition NOTIFY positionChanged)
    Q_PROPERTY(QUrl url READ url WRITE setUrl NOTIFY urlChanged)
    Q_PROPERTY(int status READ status CONSTANT)              // 播放状态（Playing / Paused 等）
    Q_PROPERTY(bool seekable READ seekable NOTIFY seekableChanged)

    // 自动注册为 QML 类型，可直接在 QML 中使用 EdoyunVideo{}
    QML_ELEMENT

signals:
    // 通知 QML 属性发生了更新
    void volumeChanged();
    void positionChanged();
    void urlChanged();
    void seekableChanged();
    void autoplayChanged();

    // 每次 VLC 解码完一帧并准备显示时发出
    void frameDone();

public:
    // ==== Q_PROPERTY 对应的 getter / setter ====

    int volume() const;
    void setVolume(int volume);

    qreal position() const;
    void setPosition(qreal position);

    QUrl url() const;
    void setUrl(const QUrl& url);

    int status() const;
    bool seekable() const;

    bool autoplay() const;
    void setAutoplay(bool autoplay);

public:
    // ==== QML 可直接调用的方法 ====
    Q_INVOKABLE QString getCurTime();      // 当前播放时间（格式化）
    Q_INVOKABLE QString getMaxTime();      // 视频总时长（格式化）
    Q_INVOKABLE void play();               // 播放
    Q_INVOKABLE void pause();              // 暂停
    Q_INVOKABLE void stop();               // 停止

public:
    EdoyunVideo(QQuickItem* parent = nullptr);
    ~EdoyunVideo();

protected:
    // ==== Qt SceneGraph 渲染流程 ====

    /**
     * @brief updatePaintNode
     * QQuickItem 必须重载此函数才能自己渲染内容。
     * 这里将 QImage 转换成 QSGTexture（OpenGL 纹理）并渲染到 QML。
     */
    QSGNode* updatePaintNode(QSGNode*, UpdatePaintNodeData*) override;

    // 当控件大小变化时，保持视频帧大小一致
    void geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry) override;

    // ==== VLC 视频帧回调接口（VlcVideoMemoryStream） ====

    /**
     * @brief lockCallback
     * VLC 解码前请求一个 buffer，用于写入原始视频帧。
     */
    virtual void* lockCallback(void** planes) override;

    /**
     * @brief unlockCallback
     * VLC 解码完一帧后回调此函数，将帧从 buffer 转换为 QImage。
     * 为避免线程问题，仅发信号 frameDone() 通知 UI 更新。
     */
    virtual void unlockCallback(void* picture, void *const *planes) override;

    /**
     * @brief displayCallback
     * VLC 表示该帧已经可显示（通常用于同步），这里留空即可。
     */
    virtual void displayCallback(void* picture) override;

    /**
     * @brief formatCallback
     * VLC 告诉我们视频宽高、像素格式、每行字节数。
     * 我们在这里分配 buffer。
     */
    virtual unsigned formatCallback(char* chroma,
                                    unsigned* width, unsigned* height,
                                    unsigned* pitches, unsigned* lines) override;

    /**
     * @brief formatCleanUpCallback
     * VLC 清理格式时的回调。
     */
    virtual void formatCleanUpCallback() override;

    /**
     * @brief releaseResources
     * Qt 清理图形资源，例如关闭窗口或切场景时调用。
     */
    virtual void releaseResources() override;

private:
    // ==== 播放相关状态 ====

    int m_volume;           // 音量
    qreal m_position;       // 播放进度（0~1）
    QUrl m_url;             // 当前播放地址
    int m_status;           // 播放状态
    bool m_seekable;        // 是否允许拖动进度条
    bool m_autoplay;        // 是否自动播放

    // ==== VLC 播放核心组件 ====

    VlcInstance*      m_instance;   // VLC 引擎实例
    VlcVideo*         m_video;      // 视频输出管理
    VlcAudio*         m_audio;      // 音频输出管理
    VlcMedia*         m_media;      // 当前媒体资源
    VlcMediaPlayer*   m_player;     // 播放器控制对象

    // ==== Qt SceneGraph 渲染相关 ====

    QSGTexture* m_texture;      // 当前帧对应的 OpenGL 纹理
    QImage      m_frame;        // 临时保存当前的视频帧图像
    QMutex      m_mutex;        // 保护缓冲区的线程锁
    QByteArray  m_buffer;       // VLC 写入解码帧的原始数据
    bool        m_paintDone;    // 当前帧是否已完成绘制
    QSize       m_size;         // 视频帧尺寸（由 VLC 告知）
};

#endif // EDOYUNVIDEO_H
