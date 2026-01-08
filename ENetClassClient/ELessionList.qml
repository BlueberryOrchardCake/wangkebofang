import QtQuick
import QtQuick.Controls

Rectangle { // 这是“课程列表面板”组件，本质是一个带表头 + ListView 的侧边栏/抽屉列表
    id: listView
    color: "#49484D"

    // ====== 对外暴露的接口（父组件可直接用 listView.listModel / listView.currentUrl 等） ======

    // 直接把内部 ListView 的 model 暴露出去：父组件可以替换/修改 model（比如登录后写入课程列表）
    property alias listModel: lessionList.model

    // 暴露当前选中的索引：父组件可以读/写当前选中项
    property alias currentIndex: lessionList.currentIndex

    // 暴露当前选中课程的播放地址：播放器通常直接读取这个 url 播放
    property alias currentUrl: lessionList.currentUrl

    // 双击信号：用户双击列表项时发出（父组件一般在收到后开始播放 currentUrl）
    signal doubleClicked()

    // 加载字体资源，后面 Text 用 alipuhui.name 指定字体
    FontLoader {
        id: alipuhui
        source: "qrc:/font/alipuhuiMEDIUM.TTF"
    }

    // ====== 表头区域：显示“当前选中课程标题” ======
    Rectangle {
        id: header
        width: parent.width
        height: 50
        color: "#5e5e61"

        // 表头左侧一个设置图标按钮（目前仅显示图标，没有绑定点击逻辑）
        RoundButton {
            hoverEnabled: false
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 5
            radius: 20
            display: AbstractButton.IconOnly
            icon.source: "qrc:/pictures/shezhi.png"
        }

        // 表头标题：始终显示“当前选中项”的 title
        // 依赖 lessionList.currentIndex，用户点不同条目这里会自动更新
        Text {
            id: listHeaderTitle
            text: lessionModel.get(lessionList.currentIndex).title
            width: 240
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 50
            elide: Text.ElideRight
            color: "white"
            font.pointSize: 14
            font.family: alipuhui.name
        }
    }

    // ====== 列表区域：显示课程条目 ======
    ListView {
        id: lessionList
        anchors.top: header.bottom
        height: parent.height - header.height
        width: parent.width

        // 当前选中的课程 url（播放器用这个播放）
        // 当 currentIndex 改变时，这个表达式会重新计算
        property string currentUrl: lessionModel.get(currentIndex).url

        // 这里用 ListModel 保存每一条课程数据（time/title/url）
        // 默认先给一个占位项：提示“请登录获取节目”
        // 登录成功后，父组件通常会 clear + append 新数据替换它
        model: ListModel {
            id: lessionModel
            ListElement {
                time: "00:00:00"
                title: "请登录获取节目"
                url: "www.edoyun.com" // 占位 url（真实播放应为 http(s)/m3u8/rtsp 等完整地址）
            }
        }

        // delegate 决定每一行怎么画
        // 其中 time/title/url 变量来自 ListElement 的字段（ListView 自动注入到 delegate 作用域）
        delegate: Rectangle {
            id: listItem
            width: lessionList.width
            height: 30
            color: "transparent"

            // MouseArea 负责交互：点击选中、双击触发播放
            MouseArea {
                id: listMouseArea
                anchors.fill: parent
                hoverEnabled: true

                // 单击：只更新 currentIndex（相当于“选中这一行”）
                onClicked: {
                    lessionList.currentIndex = index
                }

                // 双击：更新 currentIndex 并发出 listView.doubleClicked 信号
                // 父组件一般监听这个信号并调用播放器播放 listView.currentUrl
                onDoubleClicked: {
                    lessionList.currentIndex = index
                    listView.doubleClicked()
                }

                // hovered 用来驱动右侧小图标的 hover 效果
                property bool hovered: false
                onEntered: hovered = true
                onExited: hovered = false
            }

            // Row/Rectangle 负责布局 + 显示文本与图标
            Row {
                id: itemRow
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width

                // 判断这一行是不是“当前选中项”
                // ListView.isCurrentItem 由 ListView 自动提供
                property bool isCurrent: listItem.ListView.isCurrentItem

                Rectangle {
                    width: parent.width
                    height: 40
                    color: "transparent"

                    // 显示“时间 + 标题”
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        width: parent.width - 35
                        font.family: alipuhui.name
                        font.pixelSize: 14

                        // 当前选中项高亮蓝色，否则灰色
                        color: itemRow.isCurrent ? "#3da3f1" : "#dadadb"

                        // time/title 来自 ListElement 字段
                        text: time + " " + title
                        elide: Text.ElideRight
                    }

                    // 右侧播放状态图标：默认/hover/选中三种图片
                    Image {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.right: parent.right
                        anchors.rightMargin: 7
                        width: 20
                        height: 12

                        property string videoHover: "qrc:/pictures/video-hover.png"
                        property string videoSelected: "qrc:/pictures/video-onclick.png"
                        property string videoDefault: "qrc:/pictures/video-default.png"

                        // 选中优先，其次 hover，否则默认
                        source: itemRow.isCurrent
                                ? videoSelected
                                : (listMouseArea.hovered ? videoHover : videoDefault)
                    }
                }
            }
        }

        // 选中项背景高亮（跟随 currentIndex）
        highlight: Rectangle { color: "#37383d" }

        // 允许键盘焦点（比如上下键移动 currentIndex）
        focus: true
    }
}
