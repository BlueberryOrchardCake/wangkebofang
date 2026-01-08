import QtQuick
import QtQuick.LocalStorage

Item {
    opacity: 0.0                 // 仅提供本地存储能力，不参与界面显示
    property var db              // LocalStorage 数据库句柄（SQLite）

    // 打开/创建本地数据库，并确保 data 表存在
    function init(){
        db = LocalStorage.openDatabaseSync(
                    "Edoyun", "1.0",
                    "本地配置存储：账号/密码/设置等", 10000)
        try{
            db.transaction(function(tx){
                tx.executeSql('CREATE TABLE IF NOT EXISTS data(name TEXT, value TEXT)')
            })
        }catch(err){
            console.log("create database failed!:" + err)
        }
    }

    // 读取 key 对应的 value；不存在返回空串
    function read(key){
        var ret = ""
        if(!db) return ""
        db.transaction(function(tx){
            var result = tx.executeSql('select value from data where name=?', [key])
            if(result.rows.length > 0) ret = result.rows.item(0).value
        })
        return ret
    }

    // 写入/覆盖 key-value
    // return: 0 成功；-1 db未初始化；-2 插入失败
    function write(key, value){
        var ret = -1
        if(!db) return ret
        db.transaction(function(tx){
            // 存在则先删再插（覆盖写）
            var result = tx.executeSql('select value from data where name=?', [key])
            if(result.rows.length > 0){
                tx.executeSql('delete from data where name=?', [key])
            }

            result = tx.executeSql('insert into data values(?,?)', [key, value])
            ret = (result.rowsAffected > 0) ? 0 : -2
        })
        return ret
    }
}
