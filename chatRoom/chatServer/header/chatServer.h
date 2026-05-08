#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <vector>
#include <thread>
#include <queue>
#include <condition_variable>
#include <mutex>
#include <functional>
#include <myhead.h>

#define N 128   // 消息缓冲区的大小
#define LOGIN 1 // 表示登录消息类型
#define CHAT 2  // 表示聊天消息类型
#define QUIT 3  // 表示退出消息类型


class chatServer
{
public:
    // 定义消息结构体
    struct MSG
    {
        int type;      // 消息类型
        char name[20]; // 客户端名称
        char text[N];  // 消息内容

        string serialize() const
        {
            string data;                                                      // 临时变量存储要转换的字符串
            data.append(reinterpret_cast<const char *>(&type), sizeof(type)); // 将消息类型放入字符串
            data.append(name, sizeof(name));                                  // 将消息中的客户端名称放入字符串
            data.append(text, sizeof(text));                                  // 将消息正文放入字符串

            return data;
        }

        // 反序列化函数：将二进制数据转换为结构体
        void deserialize(const string &data)
        {
            size_t offset = 0;

            memcpy(&type, data.c_str() + offset, sizeof(type));
            offset += sizeof(type);

            memcpy(name, data.c_str() + offset, sizeof(name));
            offset += sizeof(name);

            memcpy(text, data.c_str() + offset, sizeof(text)); }
    };


    struct Client
    {
        int fd;
        struct sockaddr_in cin;
    };

private:
    int sfd;
    vector<Client> clients;
    mutex client_mutex;

    // 线程池相关变量
    vector<thread> workers;
    queue<function<void()>> tasks;
    mutex task_mutex;
    condition_variable task_cv;
    bool stop;

    void errLog(const char *msg);
    void startThreadPool(size_t numThreads);
    void addTask(function<void()> task);

public:
    chatServer(const char *ip, int port, size_t threadPoolSize = 4);
    ~chatServer();
    void run();
    void handleClient(int client_fd, struct sockaddr_in cin);
    void broadcast(const MSG &msg, int exclude_fd = -1);
};

#endif