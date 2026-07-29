#pragma once

#include <QtGlobal>

namespace Constants
{
constexpr int DEFAULT_BAUD_RATE = 115200;
constexpr int READ_COALESCE_MS = 50;
constexpr int SERIAL_CLOSE_TIMEOUT_MS = 3000;
constexpr int MAX_RECEIVE_LINES = 100000;
constexpr int TRIM_RECEIVE_LINES = 30000;
constexpr int SEND_HISTORY_LIMIT = 50;
constexpr int DEFAULT_TIMED_SEND_MS = 1000;
constexpr qint64 LOG_ROTATE_BYTES = 50LL * 1024LL * 1024LL;
constexpr int LOG_ROTATE_COUNT = 10;
constexpr qint64 DAILY_LOG_LIMIT_BYTES = 500LL * 1024LL * 1024LL;
}
