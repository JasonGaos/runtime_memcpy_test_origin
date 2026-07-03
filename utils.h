/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef UTILS_H
#define UTILS_H

#include "acl/acl.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>

#define INFO_LOG(fmt, args...) fprintf(stdout, "[INFO]  " fmt "\n", ##args)
#define WARN_LOG(fmt, args...) fprintf(stdout, "[WARN]  " fmt "\n", ##args)
#define ERROR_LOG(fmt, args...) fprintf(stdout, "[ERROR]  " fmt "\n", ##args)

#define CHECK_ERROR(call) \
    do { \
        aclError __ret = (call); \
        if (__ret != ACL_SUCCESS) { \
            ERROR_LOG("Operation failed: %s returned error code %d", #call, static_cast<int32_t>(__ret)); \
            return -1; \
        } \
    } while (0)

#define CHECK_ERROR_WITHOUT_RETURN(call) \
    do { \
        aclError __ret = (call); \
        if (__ret != ACL_SUCCESS) { \
            ERROR_LOG("Operation failed: %s returned error code %d", #call, static_cast<int32_t>(__ret)); \
        } \
    } while (0)

constexpr int32_t kDeviceId = 0;
constexpr int32_t kDevicePoisonByte = 0xA5;

struct VerifyResult {
    size_t mismatchCount = 0U;
    size_t firstOffset = 0U;
    uint8_t expected = 0U;
    uint8_t actual = 0U;
};

inline std::array<size_t, 9U> TestSizes()
{
    return {1U, 3U, 63U, 64U, 257U, 4096U, 4097U, 1024U * 1024U, (1024U * 1024U) + 127U};
}

inline uint8_t ExpectedByte(size_t offset)
{
    return static_cast<uint8_t>((((static_cast<uint64_t>(offset)) * 37ULL) +
        (((static_cast<uint64_t>(offset)) >> 3U) * 17ULL) + 0x5AULL +
        (((static_cast<uint64_t>(offset)) & 0xFFULL) ^
        ((static_cast<uint64_t>(offset)) >> 8U))) & 0xFFULL);
}

inline void FillHostPattern(uint8_t *buffer, size_t size)
{
    for (size_t offset = 0U; offset < size; ++offset) {
        buffer[offset] = ExpectedByte(offset);
    }
}

inline void FillHostInversePattern(uint8_t *buffer, size_t size)
{
    for (size_t offset = 0U; offset < size; ++offset) {
        buffer[offset] = static_cast<uint8_t>(ExpectedByte(offset) ^ 0xFFU);
    }
}

inline VerifyResult VerifyHostPattern(const uint8_t *buffer, size_t size)
{
    VerifyResult result;
    for (size_t offset = 0U; offset < size; ++offset) {
        const uint8_t expected = ExpectedByte(offset);
        const uint8_t actual = buffer[offset];
        if (actual != expected) {
            if (result.mismatchCount == 0U) {
                result.firstOffset = offset;
                result.expected = expected;
                result.actual = actual;
            }
            ++result.mismatchCount;
        }
    }
    return result;
}

inline bool ReportVerifyResult(const char *testName, size_t size, const VerifyResult &result)
{
    if (result.mismatchCount == 0U) {
        INFO_LOG("%s size=%zu all bytes match", testName, size);
        return true;
    }
    ERROR_LOG("%s size=%zu mismatch_count=%zu first_offset=%zu expected=0x%02x actual=0x%02x",
        testName, size, result.mismatchCount, result.firstOffset, static_cast<uint32_t>(result.expected),
        static_cast<uint32_t>(result.actual));
    return false;
}

#endif
