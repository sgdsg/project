#pragma once

#define USE_POSTGRESQL 0
#define LIBPQ_SUPPORTS_BATCH_MODE 0
#define USE_MYSQL 0
#define USE_SQLITE3 1
#define HAS_STD_FILESYSTEM_PATH 1
/* #undef OpenSSL_FOUND */
/* #undef Boost_FOUND */

#define COMPILATION_FLAGS "-g -std=c++17"
#define COMPILER_COMMAND "g++"
#define COMPILER_ID "GNU"

#define INCLUDING_DIRS " -I/usr/include -I/usr/local/include"
