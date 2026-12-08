#pragma once
#include <string>
#include "MdwLib.h"
#include <vector>
#include <cstdarg>
#include <cstdio>
#include <stdexcept>
#include <iostream>
#include <windows.h>
#include <memory>
#include <functional>

// 假设已有的头文件
// #import "msado15.dll" no_namespace rename("EOF", "EndOfFile")
// 或其他 ADO 相关头文件

// 日志级别枚举
enum class LogLevel {
	None = 0,
	Error = 1,
	Warning = 2,
	Info = 3,
	Debug = 4
};

// 全局日志级别设置
void SetGlobalLogLevel(LogLevel level);
LogLevel GetGlobalLogLevel();

// 日志回调函数类型
using LogCallback = std::function<void(LogLevel level, int code, const std::string& message)>;
void SetLogCallback(LogCallback callback);

// 错误码定义
namespace ErrorCode {
	constexpr int SUCCESS = 0;
	constexpr int FORMAT_ERROR = 1001;
	constexpr int SQL_INFO = 1002;
	constexpr int SQL_ERROR = 1003;
	constexpr int PROC_ERROR = 1004;
	constexpr int TRANS_ROLLBACK = 1005;
	constexpr int TRANS_ROLLBACK_FAILED = 1006;
	constexpr int CREATE_COMMAND_FAILED = 1007;
	constexpr int RECORDSET_NULL = 1008;
	constexpr int FIELD_NOT_FOUND = 1009;
}

// SafeVal 函数声明 - 返回错误码
int SafeVal(const _RecordsetPtr& rs, const char* fieldName, int& outValue, int defaultValue = 0);
int SafeVal(const _RecordsetPtr& rs, const char* fieldName, float& outValue, float defaultValue = 0.0f);
int SafeVal(const _RecordsetPtr& rs, const char* fieldName, double& outValue, double defaultValue = 0.0);
int SafeVal(const _RecordsetPtr& rs, const char* fieldName, long& outValue, long defaultValue = 0L);
int SafeVal(const _RecordsetPtr& rs, const char* fieldName, bool& outValue, bool defaultValue = false);
int SafeVal(const _RecordsetPtr& rs, const char* fieldName, std::string& outValue, const std::string& defaultValue = "");

// ExecSQL 函数声明
int ExecSQL(Database& dba, _RecordsetPtr& rs, bool dbg, const char* format, ...);

// ExecProc 函数声明
int ExecProc(Database& dba, bool dbg, const char* fmt, ...);

// ExecTrans 函数声明
int ExecTrans(Database& dba, bool dbg, const char* fmt, ...);

// 编码转换函数
std::string UTF8ToGBK(const std::string& strUTF8);
std::string GBKToUTF8(const std::string& strGBK);