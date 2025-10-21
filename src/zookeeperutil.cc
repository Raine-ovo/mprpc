#include "zookeeperutil.h"
#include "mprpcapplication.h"
#include <cstdlib>
#include <semaphore.h>
#include <zookeeper/zookeeper.h>

// 全局的 watcher 观察期   zkserver 给 zkclient 的通知
void global_watcher(zhandle_t *zh, int type,
                    int state, const char *path, void *watherCtx)
{
    if (type == ZOO_SESSION_EVENT) // 回调的消息类型是和会话相关的消息类型
    {
        if (state == ZOO_CONNECTED_STATE) // zkclient 和 zkserver 连接成功
        {
            // 此时才是真正连接成功，信号量 post 来继续下面的执行
            sem_t *sem = (sem_t*) zoo_get_context(zh);
            sem_post(sem);
        }
    }
}

ZkClient::ZkClient() : m_zhandle(nullptr)
{
}

ZkClient::~ZkClient()
{
    if (m_zhandle != nullptr)
    {
        zookeeper_close(m_zhandle); // 关闭句柄，释放资源
    }
}

// 连接 zk server
void ZkClient::Start()
{
    std::string host = MprpcApplication::getInstance().getConfig().Load("zookeeper_ip");
    std::string port = MprpcApplication::getInstance().getConfig().Load("zookeeper_port");
    std::string connstr = host + ":" + port;

    /*
    zookeeper_mt: 多线程版本
    zookeeper的API客户端程序提供了三个线程
    API调用线程
    网络I/O线程 pthread_create poll
    wather 回调线程 pthread_create
    */

    // 这里只是创建了一个句柄，而不是连接成功，zookeeper 的连接是异步非阻塞的，连接成功后运行 global_wather 回调函数
    m_zhandle = zookeeper_init(connstr.c_str(), global_watcher, 30000, nullptr, nullptr, 0);
    if (nullptr == m_zhandle)
    {
        std::cout << "zookeeper_init error!" << std::endl;
        exit(EXIT_FAILURE);
    }

    sem_t sem;
    sem_init(&sem, 0, 0);
    // 将信号量设置到句柄的上下文，以供回调函数获取
    zoo_set_context(m_zhandle, &sem);

    sem_wait(&sem);
    std::cout << "zookeeper_init success!" << std::endl;
}

// state=0 永久性节点, 其他为临时性节点
// ZOO_EPHEMERA
void ZkClient::Create(const char *path, const char *data, int datalen, int state)
{
    char path_buffer[128];
    int bufferlen = sizeof(path_buffer);
    int flag;

    // 判断path表示的 znode 节点是否存在，如果存在就不再重复创建
    flag = zoo_exists(m_zhandle, path, 0, nullptr);
    if (ZNONODE == flag) // path 表示的 znode 节点不存在
    {
        // 创建指定 path 的 znode 节点
        flag = zoo_create(m_zhandle, path, data, datalen, 
            &ZOO_OPEN_ACL_UNSAFE, state, path_buffer, bufferlen);
        if (flag == ZOK)
        {
            std::cout << "znode create success... path:" << path << std::endl;
        }
        else
        {
            std::cout << "flag:" << flag << std::endl;
            std::cout << "znode create error... path:" << path << std::endl;
            exit(EXIT_FAILURE);
        }
    }
}

// 根据指定的 path 获取 znode 值
std::string ZkClient::GetData(const char *path)
{
    char buffer[64];
    int bufferlen = sizeof(buffer);
    int flag = zoo_get(m_zhandle, path, 0, buffer, &bufferlen, nullptr);
    if (flag != ZOK)
    {
        std::cout << "get znode error... path:" << path << std::endl;
        return "";
    }
    else
    {
        return buffer;
    }
}