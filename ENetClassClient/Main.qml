import QtQuick
import QtQuick.VirtualKeyboard
import Edoyun

Window {//Controller
    id: window
    width: 640
    height: 480
    visible: true
    title: qsTr("Hello World")
    opacity: 0.0
    //数据库
    //用于记住账号/密码
    ESqlite3{
        id: sqlite3
    }
    //网络
    ENetwork{
        id: client
        host: "127.0.0.1"   // 服务端地址（本机回环，仅本机可访问）
        port: 8000          // 服务端端口

        // 对外抛出：当服务端返回课程列表时，通知界面/模型更新
        signal updateList(var lessions)

        Component.onCompleted:{
            client.start()  // 启动网络连接（内部通常是创建 socket 并 connect）

            // 握手：首次连接后发送 cmd=0，用于协商/获取 AES 密钥
            // （服务端收到 cmd=0 后一般用 RSA 解密，并返回 aeskey）
            var data = {
                "time": Qt.formatDateTime(new Date(), "yyyy-MM-dd HH:mm:ss.zzz") // 仅用于调试/追踪请求时间
            }
            client.send(0, data) // cmd=0：握手请求
        }

        // 收到服务端消息回调：cmd 表示协议命令号，data 为解密后的 JSON 数据
        onReceive: (cmd /*int*/, data /*json*/) => {
            // cmd=1：例如登录成功/获取课程列表（按你服务端业务定义）
            if (cmd === 1) {
                console.log("data=" + JSON.stringify(data))

                // 取出课程列表并通知 UI 更新
                var lessions = data["lessions"]
                client.updateList(lessions)

                // 切换界面：隐藏登录页，显示播放器页
                login.opacity = 0
                player.item.visible = true
            }

            // 其他 cmd 可在这里继续扩展处理：如 cmd=0 握手响应、cmd=2 播放状态等
        }

        // 网络错误回调：连接失败、收发异常、解密/解析失败等都可能走这里
        onError: (err) => {
            console.log("error=" + err)
            // 可在此处弹窗提示或回退到登录页
        }

        // 连接建立成功回调（TCP 连接成功，不代表业务握手完成）
        onConnected: {
            console.log("连接成功！")
            // 如果你希望“连接成功后再握手”，也可以把 send(0,data) 放到这里
        }
    }


    //启动画面
    //TODO：加载数据库的数据
    ESplashScreen{
        id: splash
        interval: 1900
        onTimeout: {
            splash.visible = false
            splash.close()
            sqlite3.init()
            var account = sqlite3.read("account")
            var password = sqlite3.read("password")
            var autologin = sqlite3.read("autologin")
            var remember = sqlite3.read("remember")
            console.log("account:"+account)
            console.log("password:"+password)
            console.log("autologin:"+autologin)
            console.log("remember:"+remember)

            if(remember === "true"){
                //设置登录的记住密码状态
                login.account = account
                login.password = password
                login.remember = true
                login.autologin = autologin
                if(autologin === "true"){
                    //设置登录的自动登录状态
                    login.account = account
                    login.password = password
                    login.autologin = true
                    login.remember = true
                    //开启登录流程！//code: 0 ok 其他是失败 msg 是错误信息 成功的话呢为"登录成功！" 失败的话，包含错误原因
                }
            }

            login.visible = true      // 关键：ELoginWindow 是 Window，必须 visible=true 才会弹
            login.opacity = 1.0
        }
    }
    //登录窗口
    ELoginWindow{
        id: login
        property bool isexit: true
        onClose:{
            //主窗口，没有显示，则表示登录是通过启动画面打开的
            if(login.isexit){//这个登录是启动时打开的
                //退出程序
                console.log("ESplashScreen.qml timeout")
                Qt.exit(0)
            }else{
                login.opacity = 0
            }

            //else如果是主窗口打开的，那么直接关闭登录窗口即可，无需退出
        }
        onTryLogin:(account,password,autologin,remember)=>{
                       //尝试通过网络登录，如果成功，则记录
                       var data = {
                           "account": account,
                           "password": password,
                           "time":Qt.formatDateTime(new Date(),"yyyy-MM-dd HH:mm:ss.zzz")
                       }
                       console.log("data="+data)
                       client.send(1, data)
                       console.log("account:"+account)
                       console.log("password:"+password)
                       console.log("autologin:"+autologin)
                       console.log("remember:"+remember)
                       if(remember){
                           sqlite3.write("remember", "true")
                           sqlite3.write("autologin",autologin ? "true":"false")
                           sqlite3.write("account",account)
                           sqlite3.write("password",password)
                       }else{
                           sqlite3.write("remember", "false")
                       }

                       //如果成功，则设置透明度为0
                       //isexit = false
                   }
    }


    //主窗口
    Loader{
        id: player
        asynchronous: true
        source: "EPlayerWindow.qml"
        onLoaded:{
            console.log("EPlayerWindow.qml load done!")
            client.updateList.connect(player.item.onUpdateList)
        }
    }
    Connections{
        target: player.item
        function onCloseWnd(){
            //退出程序
            console.log("EPlayerWindow.qml close")
            Qt.exit(0)
        }
        function onRelogin(){
            console.log("EPlayerWindow.qml relogin")
            //login.source = "ELoginWindow.qml"
            login.opacity = 1.0
        }
        function onUpdateUserInfo(){
            console.log("用户信息更新！")
        }
        //
    }

}
