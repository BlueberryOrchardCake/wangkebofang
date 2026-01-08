import QtQuick
import QtQuick.Controls
import Edoyun 1.0

Window {
    id: player
    title: qsTr("易道云播放器")
    width: 1500
    height: 800
    flags: Qt.FramelessWindowHint | Qt.Window
    visible: false

    // 由 Main.qml 的 Connections 监听这些信号（重登/更新信息/关闭）
    signal relogin()
    signal updateUserInfo()
    signal closeWnd()

    // 由 Main.qml 里 client.updateList.connect(player.item.onUpdateList) 触发
    // lessions 是服务端返回的课程数组（每项包含 time/title/url 等字段）
    function onUpdateList(lessions)
    {
        console.log("lessions=" + lessions)

        // 注意：这里假设 lessions 一定是数组；如果服务端返回 null 会崩（之前遇到过）
        if (lessions.length > 0) {
            // lessionList.listModel 实际上是 ELessionList 内部 ListView 的 model（通过 alias 暴露）
            lessionList.listModel.clear()
            for (var i = 0; i < lessions.length; i++) {
                // 直接插入服务端的对象，要求字段名与 ListElement 使用的一致（time/title/url）
                lessionList.listModel.insert(i, lessions[i])
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0; color: "#27282f" }
            GradientStop { position: 1; color: "#282a35" }
        }

        // 顶部标题栏：无边框窗口的拖拽/最小化/最大化/关闭等
        ETitlebar {
            id: titlebar
            width: parent.width
            height: 40
            ismax: player.visibility === Window.Maximized

            property point win: Qt.point(0,0)
            property point offset: Qt.point(0,0)

            onButtonClicked: (button) => {
                if (button === 0) {
                    player.relogin()
                } else if (button === 2) {
                    player.visibility = Window.Minimized
                } else if (button === 3) {
                    player.visibility = Window.Maximized
                    lessionList.visible = false
                } else if (button === 4) {
                    player.visibility = Window.Windowed
                    lessionList.visible = true
                } else if (button === 5) {
                    player.closeWnd()
                    Qt.exit(0)
                }
            }

            // 拖拽窗口（仅 Windowed 状态下）
            onPressed: (mouse) => {
                if (player.visibility === Window.Windowed) {
                    offset.x = mouse.x + player.x
                    offset.y = mouse.y + player.y
                    win.x = player.x
                    win.y = player.y
                }
            }
            onPositionChanged: (mouse) => {
                if (player.visibility === Window.Windowed) {
                    var cur = Qt.point(mouse.x + player.x, mouse.y + player.y)
                    player.x = win.x + cur.x - offset.x
                    player.y = win.y + cur.y - offset.y
                }
            }
        }

        // 视频显示区域
        Rectangle {
            width: player.width
            height: player.height - titlebar.height
            anchors.top: titlebar.bottom
            color: "black"

            // 自定义视频控件（QQuickItem 渲染）
            EdoyunVideo {
                id: videoplayer
                anchors.fill: parent
                autoplay: true
                url: "file:///D:/gpu.mp4" // 当前测试：本地文件；真正播放一般来自 lessionList.currentUrl
            }
        }

        // 底部控制器：播放/暂停/拖进度/上一集/下一集
        EHandset {
            id: handset
            anchors.left: parent.left
            anchors.bottom: parent.bottom

            onPlay: {
                videoplayer.play()
                updateStatus.running = true
            }
            onPause: videoplayer.pause()
            onStop: videoplayer.stop()

            onProcess: (position) => {
                videoplayer.position = position
            }

            // 下一集：移动列表索引 -> 设置 videoplayer.url -> 开启定时器刷新状态
            onNext: {
                var count = lessionList.listModel.count
                lessionList.currentIndex = (lessionList.currentIndex < count - 1) ? (lessionList.currentIndex + 1) : 0
                videoplayer.url = lessionList.currentUrl
                updateStatus.running = true
            }

            // 上一集
            onPrevious: {
                var count = lessionList.listModel.count
                lessionList.currentIndex = (lessionList.currentIndex > 0) ? (lessionList.currentIndex - 1) : (count - 1)
                videoplayer.url = lessionList.currentUrl
                updateStatus.running = true
            }

            // 定时从 videoplayer 拉取播放状态/时长/进度，同步到手柄 UI
            Timer {
                id: updateStatus
                interval: 200
                repeat: true
                onTriggered: {
                    handset.curTime = videoplayer.getCurTime()
                    handset.maxTime = videoplayer.getMaxTime()
                    handset.status  = videoplayer.status

                    if (handset.pressed === false) {
                        handset.degree = (videoplayer.position > 0.0) ? (360 * videoplayer.position) : 0
                    }

                    // 播放异常/结束：停止刷新
                    if (videoplayer.status > 4) {
                        running = false
                        handset.degree = 0
                    }
                }
            }
        }

        // 右侧课程列表：双击即播放当前选中 url
        ELessionList {
            id: lessionList
            width: 300
            height: player.height - titlebar.height
            anchors.top: titlebar.bottom
            anchors.right: parent.right

            onDoubleClicked: {
                videoplayer.url = lessionList.currentUrl
                updateStatus.running = true
            }
        }
    }
}
