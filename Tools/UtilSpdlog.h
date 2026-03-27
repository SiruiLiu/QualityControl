// Spdlog_Test.h: 标准系统包含文件的包含文件
// 或项目特定的包含文件。

#pragma once
#include "UtilInclude.h"


///*以下宏函数将信心打印到控制台和文件*/
#define LOGDEBUG(...) SPDLOG_LOGGER_DEBUG(spdlog::default_logger_raw(), __VA_ARGS__);SPDLOG_LOGGER_DEBUG(spdlog::get("logger"), __VA_ARGS__)
#define LOGINFO(...) SPDLOG_LOGGER_INFO(spdlog::default_logger_raw(), __VA_ARGS__);SPDLOG_LOGGER_INFO(spdlog::get("logger"), __VA_ARGS__)
#define LOGWARN(...) SPDLOG_LOGGER_WARN(spdlog::default_logger_raw(), __VA_ARGS__);SPDLOG_LOGGER_WARN(spdlog::get("logger"), __VA_ARGS__)
#define LOGERROR(...) SPDLOG_LOGGER_ERROR(spdlog::default_logger_raw(), __VA_ARGS__);SPDLOG_LOGGER_ERROR(spdlog::get("logger"), __VA_ARGS__)



extern std::shared_ptr<spdlog::logger> logger;
extern std::shared_ptr<spdlog::logger> console ;


// TODO: 在此处引用程序需要的其他标头。
