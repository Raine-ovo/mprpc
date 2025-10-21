#pragma once

#include "mprpcconfig.h"
#include "mprpcchannel.h"
#include "mprpccontroller.h"

// mprpc 框架的基础类
class MprpcApplication
{
public:
    static void init(int argc, char **argv);
    static MprpcApplication& getInstance();
    static MprpcConfig& getConfig();

private:
    static MprpcConfig m_config;

    // * 单例模式设计
    MprpcApplication(){}
    // 防止通过拷贝/移动方式创建新实例，保证全局唯一
    MprpcApplication(const MprpcApplication&) = delete; // 删除拷贝构造
    MprpcApplication(MprpcApplication&&) = delete; // 删除移动构造
};