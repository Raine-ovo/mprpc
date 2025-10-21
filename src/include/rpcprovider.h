#pragma once
#include "google/protobuf/service.h"

#include <google/protobuf/descriptor.h>
#include <google/protobuf/message.h>
#include <muduo/base/Timestamp.h>
#include <muduo/net/Buffer.h>
#include <muduo/net/Callbacks.h>
#include <muduo/net/TcpServer.h>
#include <muduo/net/EventLoop.h>
#include <muduo/net/InetAddress.h>

#include <unordered_map>

// 框架提供的专门服务发布 rpc 服务 的网络对象类
class RpcProvider
{
public:
    // 这里是框架提供给外部使用的，可以发布 rpc 方法的函数接口
    void NotifyService(::google::protobuf::Service *service);

    // 启动 rpc 服务节点，开始提供 rpc 远程调用服务
    void Run();

private:
    // // 组合了 TcpServer
    // std::unique_ptr<muduo::net::TcpServer> m_tcpserverPtr;
    // 组合 EventLoop
    muduo::net::EventLoop m_eventLoop;

    // service 服务类型信息
    struct ServiceInfo
    {
        // 保存服务对象
        google::protobuf::Service *m_service;
        // 保存服务方法
        std::unordered_map<std::string, const google::protobuf::MethodDescriptor*> m_methodMap;
    };
    // 存储注册成功的服务对象何其服务方法的所有信息
    std::unordered_map<std::string, ServiceInfo> m_serviceMap;

    // 新的 socket 连接回调
    void onConnection(const muduo::net::TcpConnectionPtr&);
    // 已建立连接用户的读写回调
    void onMessage(const muduo::net::TcpConnectionPtr&, muduo::net::Buffer*, muduo::Timestamp);
    // Closure 的回调操作，用于序列化 rpc 的响应和网络发送
    void SendRpcResponse(const muduo::net::TcpConnectionPtr&, google::protobuf::Message*);
};