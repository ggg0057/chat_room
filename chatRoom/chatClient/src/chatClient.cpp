#include "../header/chatClient.h"
// 构造函数的定义
ChatClient::ChatClient(const char *ip, int port, const string &name) : name(name), running(true)
{
    // 创建客户端套接字
    cfd = socket(AF_INET, SOCK_STREAM, 0);
    if (cfd < 0)
    {
        perror("socket error");
        return;
    }

    // 连接服务器

    struct sockaddr_in sin;
    sin.sin_family = AF_INET;            // 通信域
    sin.sin_port = htons(port);          // 端口号
    sin.sin_addr.s_addr = inet_addr(ip); // 服务器ip

    // 2、连接服务器
    if (connect(cfd, (struct sockaddr *)&sin, sizeof(sin)) < 0)
    {
        perror("connect error");
        return;
    }

    // 程序执行至此，表示连接服务器成功
    // 顺便向服务器发送登录消息
    sendMsg(LOGIN);
}


ChatClient::~ChatClient()
{
    sendMsg(QUIT);
    close(cfd);    // 关闭套接字
}

// 定义运行客户端函数
void ChatClient::run()
{

    thread recvThread(&ChatClient::recvMsg, this);

    // 主线程向服务器发送消息
    string text;
    while (running)
    {

        getline(cin, text);

        // 判断是否为退出消息
        if (text == "quit")
        {
            // 客户端退出状态
            running = false;
            // 退出消息在析构中发送
            break;
        }


        sendMsg(CHAT, text);
    }

    recvThread.join(); // 回收线程资源
}


void ChatClient::errLog(const char *msg)
{

    cerr << __FILE__ << " " << __func__ << " " << __LINE__ << endl;
    perror(msg);
}


void ChatClient::sendMsg(int type, const string &text)
{
    MSG msg;                                           // 要发送的数据结构体
    msg.type = htonl(type);                            // 消息类型
    strncpy(msg.name, name.c_str(), sizeof(msg.name)); // 设置客户端用户名
    strncpy(msg.text, text.c_str(), sizeof(msg.text)); // 消息正文

    string data = msg.serialize();

    if (send(cfd, data.c_str(), data.size(), 0) < 0)
    {
        errLog("send error");
        return;
    }

    cout << "消息发送成功" << endl;

    // 判断是否为退出消息
    // if(text == "quit")
    //{
    // running = false;
    // exit(EXIT_SUCCESS);  //退出进程
    //}
}


void ChatClient::recvMsg()
{
    // 用于接收消息
    char buffer[sizeof(MSG)];
    while (running)
    {

        int recv_len = recv(cfd, buffer, sizeof(buffer), MSG_DONTWAIT);
        if (recv_len < 0)
        {
            if (errno == EAGAIN)
            {
                // 休眠100ms
                usleep(100000);
            }
            else
            {
                // 错误
                errLog("recv error");
                running = false;
                break;
            }
        }
        else if (recv_len == 0)
        {
            // 错误
            errLog("recv error");
            running = false;
            break;
        }
        else
        {

            MSG msg;

            msg.deserialize(string(buffer, recv_len));
            cout << msg.name << "：" << msg.text << endl;
        }
    }
}
