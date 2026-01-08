#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include"algorithm.h"
#include <json.h>


void test()
{
    std::string text = "hello edoyun";
    std::string key = "123456";
    std::string iv = "654321";
    auto out = Algorithm::AES256Encrypt(text, key, iv);
    std::cout << "out:" << Algorithm::v2s(out) << std::endl;
    text = Algorithm::Base64Encode(out);
    std::cout << "base64 out:" << text << std::endl;
    std::vector<char> pub, pri;
    pub.resize(sizeof(Algorithm::c2s_public_key));
    memcpy(pub.data(), Algorithm::c2s_public_key, pub.size());
    pri.resize(sizeof(Algorithm::c2s_private_key));
    memcpy(pri.data(), Algorithm::c2s_private_key, pri.size());
    out = Algorithm::RSAEncrypt(text, pub);
    std::cout << "rsa out:" << Algorithm::v2s(out) << std::endl;
    out = Algorithm::RSADecrypt(out, pri);
    std::cout << "rsa text:" << out.data() << std::endl;
    text = out.data();
    out = Algorithm::Base64Decode(text);
    std::cout << "out:" << Algorithm::v2s(out) << std::endl;
    out = Algorithm::AES256Decrypt(out, key, iv);
    std::cout << "text:" << out.data() << std::endl;
}

#define _WINSOCK_DEPRECATED_NO_WARNINGS
#include <WinSock2.h>//ws2_32.lib
#include <vector>

using QByteArray = std::vector<char>;

std::vector<char>& operator +=(std::vector<char>& left, const std::vector<char>& right)
{
    left.insert(left.end(), right.begin(), right.end());
    return left;
}

//把一段连续的原始内存（char* + size）复制一份，封装成 std::vector<char> 返回
std::vector<char> fromRawData(const char* data, size_t size)
{
    std::vector<char> ret(size);
    memcpy(ret.data(), data, size);
    return ret;
}


class EPacket {
public:
    EPacket()
        : m_cmd(-1)
    {}
    EPacket(int cmd, const QByteArray& data)
        : m_cmd(cmd)
        , m_data(data)
    {}
    EPacket(const EPacket& pack) {
        m_cmd = pack.m_cmd;
        m_data = pack.m_data;
    }
    EPacket& operator=(const EPacket& pack) {
        if (this != &pack) {
            m_cmd = pack.m_cmd;
            m_data = pack.m_data;
        }
        return *this;
    }
public:
    // 将 EPacket 按自定义协议打包为 QByteArray，便于直接发送
    operator QByteArray() {
        QByteArray ret;
        std::cout << __FILE__ << "(" << __LINE__ << "):<" << __FUNCTION__ << ">:" << std::endl;
        //编码 0xFE 0xFF 包长度4字节 命令4字节 json数据（长度不定）
        ret += I16ToBytes((short)0xFFFE);// FE FF
        ret += I32ToBytes((unsigned)(4 + m_data.size()));
        ret += I32ToBytes(m_cmd);
        ret += m_data;
        return ret;
    }
    static EPacket from(const QByteArray& data, size_t& used) {
        EPacket pack;
        used = 0;     //本次从字节流中成功解析并消耗了多少字节
        if (data.size() < 10) return pack;
        size_t i = 0;
        for (; i + 1 < data.size(); i++) {
            if ((data[i] == (char)0xFE) && (data[i + 1] == (char)0xFF)) {
                i += 2;
                break;
            }
        }
        if (i + 1 >= data.size())return pack;//没有找到包头，无法解析
        if (data.size() - i < 8)return pack;//剩余数据不足
        unsigned size = 0;
        memcpy(&size, data.data() + i, sizeof(unsigned));
        i += 4;
        if (data.size() < size + i)return pack;//剩余数据不足
        memcpy(&pack.m_cmd, data.data() + i, sizeof(int));
        i += 4;
        if (size > 4) {
            pack.m_data = fromRawData(data.data() + i, size - 4);
            i += size - 4;
        }
        used = i;
        return pack;
    }
public:
    int m_cmd;
    QByteArray m_data;
};

// 预读课程列表：从文件读取 JSON 并解析返回
Json::Value loadLessions(const std::string& path)
{
    Json::Value root;
    Json::Reader reader;

    // 打开课程列表文件
    FILE* pfile = fopen(path.c_str(), "r");
    std::string buffer;

    if (pfile) {
        // 获取文件长度
        fseek(pfile, 0, SEEK_END);
        size_t len = (size_t)ftell(pfile);
        fseek(pfile, 0, SEEK_SET);

        // 读取整个文件到 buffer
        buffer.resize(len);
        fread((char*)buffer.c_str(), 1, len, pfile);
        fclose(pfile);

        // 把字符串 buffer 里的文本按 JSON 语法解析（parse）成一个 JSON 数据结构，并把结果写到 root 里
        if (reader.parse(buffer, root)) {//bool
            // 调试输出解析结果
            printf("%s(%d):[%s] recv data = %s \r\n",
                __FILE__, __LINE__, __FUNCTION__,
                root.toStyledString().c_str());
        }
    }

    // 解析失败或文件打开失败时，root 为默认空值
    return root;
}



int main()
{
    WSADATA wsa;
    int ret = WSAStartup(MAKEWORD(2, 2), &wsa);          // 初始化 WinSock 2.2
    if (ret != 0) {
        printf("%s(%d):[%s] ret = %d wsalasterror=%d\r\n",
            __FILE__, __LINE__, __FUNCTION__, ret, WSAGetLastError());
        return 0;
    }

    Json::Value lessions = loadLessions("list.json");    // 预加载课程列表
    SOCKET s = socket(PF_INET, SOCK_STREAM, 0);          // 创建 TCP 监听 socket

    //单次执行块
    do {
        sockaddr_in addr, client;
        memset(&addr, 0, sizeof(addr));
        memset(&client, 0, sizeof(client));

        addr.sin_family = AF_INET;
        addr.sin_port = htons(8000);                     // 监听端口 8000
        addr.sin_addr.s_addr = inet_addr("127.0.0.1");   // 绑定到本机回环地址

        ret = bind(s, (sockaddr*)&addr, sizeof(addr));   // 绑定地址与端口
        if (ret != 0) {
            printf("%s(%d):[%s] ret = %d wsalasterror=%d\r\n",
                __FILE__, __LINE__, __FUNCTION__, ret, WSAGetLastError());
            break;
        }

        ret = listen(s, 3);                              // 开始监听，backlog=3
        if (ret != 0) {
            printf("%s(%d):[%s] ret = %d wsalasterror=%d\r\n",
                __FILE__, __LINE__, __FUNCTION__, ret, WSAGetLastError());
            break;
        }

        printf("%s(%d):[%s] start server done!\r\n",
            __FILE__, __LINE__, __FUNCTION__);

        for (int i = 0; i < 100; i++) {                  // 依次处理最多 100 个连接
            int len = sizeof(client);
            SOCKET c = accept(s, (sockaddr*)&client, &len); // 接受客户端连接
            printf("%s(%d):[%s] client = %lld wsalasterror=%d\r\n",
                __FILE__, __LINE__, __FUNCTION__, c, WSAGetLastError());
            if (c <= 0) {
                printf("%s(%d):[%s] ret = %d wsalasterror=%d\r\n",
                    __FILE__, __LINE__, __FUNCTION__, ret, WSAGetLastError());
                break;
            }

            std::vector<char> buffer(1024 * 1024 * 10);  // 接收缓冲区（10MB）

            while (true) {
                ret = recv(c, buffer.data(), (int)buffer.size(), 0); // 接收原始字节流
                printf("%s(%d):[%s] recv = %d wsalasterror=%d\r\n",
                    __FILE__, __LINE__, __FUNCTION__, ret, WSAGetLastError());

                if (ret <= 0) {                          // <=0 表示断开或出错
                    printf("%s(%d):[%s] ret = %d wsalasterror=%d\r\n",
                        __FILE__, __LINE__, __FUNCTION__, ret, WSAGetLastError());
                    break;
                }

                size_t used = 0;  //本次从字节流中成功解析并消耗了多少字节
                EPacket pack = EPacket::from(fromRawData(buffer.data(), ret), used); // 解包（处理粘包/拆包）

                if (used > 0) { //used > 0说明解析出一个完整包
                    if (pack.m_cmd == 0) {               // cmd=0：握手/协商阶段，用 RSA解密
                        QByteArray key = fromRawData((char*)Algorithm::c2s_private_key,// 将内置的 RSA 私钥字节数组封装成 QByteArray，供 RSADecrypt 使用
                            sizeof(Algorithm::c2s_private_key));

                        pack.m_data = Algorithm::RSADecrypt(pack.m_data, key);
                    }
                    else {                                // 其他命令：业务数据，用 AES加密
                        pack.m_data = Algorithm::AES256Decrypt(pack.m_data, AESKEY, AESIV);
                    }

                    Json::Value root;                    // 解析解密后的 JSON
                    Json::Reader reader;
                    if (reader.parse(std::string(pack.m_data.data()), root)) {
                        printf("%s(%d):[%s] recv data = %s \r\n",
                            __FILE__, __LINE__, __FUNCTION__, root.toStyledString().c_str());
                        // TODO: 后续业务处理
                    }

                    if (pack.m_cmd == 0) {               // 握手响应：返回协商出的 AES key
                        root["aeskey"] = Algorithm::aes_key;
                    }
                    else if (pack.m_cmd == 1) {          // 登录响应：返回课程列表
                        root["lessions"] = lessions;
                    }

                    std::string jsonstr = root.toStyledString(); // 重新序列化为 JSON 字符串

                    if (pack.m_cmd == 0) {               // 握手响应仍用 RSA 加密
                        QByteArray rsakey = fromRawData((char*)Algorithm::s2c_public_key,
                            sizeof(Algorithm::s2c_public_key));
                        pack.m_data = Algorithm::RSAEncrypt(jsonstr, rsakey);
                    }
                    else {                               // 业务响应用 AES 加密
                        pack.m_data = Algorithm::AES256Encrypt(jsonstr, AESKEY, AESIV);
                    }

                    std::vector<char> data = pack;       // EPacket -> bytes（走序列化/转换运算符）
                    ret = send(c, data.data(), (int)data.size(), 0); // 发送响应
                    printf("%s(%d):[%s] send = %d wsalasterror=%d\r\n",
                        __FILE__, __LINE__, __FUNCTION__, ret, WSAGetLastError());
                    if (ret <= 0) {
                        printf("%s(%d):[%s] ret = %d wsalasterror=%d\r\n",
                            __FILE__, __LINE__, __FUNCTION__, ret, WSAGetLastError());
                        break;
                    }
                }
                else {
                    printf("%s(%d):[%s] depacket failed!\r\n", __FILE__, __LINE__, __FUNCTION__);
                    break;
                }
            }

            closesocket(c);                              // 关闭客户端 socket
            printf("%s(%d):[%s] client is disconnected = %lld\r\n",
                __FILE__, __LINE__, __FUNCTION__, c);
        }
    } while (false);

    closesocket(s);                                      // 关闭监听 socket
    WSACleanup();                                        // 释放 WinSock
    return 0;
}


