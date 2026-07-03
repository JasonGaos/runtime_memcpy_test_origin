/**
 * Copyright (c) 2025 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

/*
 * This sample demonstrates asynchronous device-to-host memory copy from devPtrB to hostPtrA.
 */

#include "acl/acl.h"
#include "utils.h"

#include <cstdint>

namespace {
constexpr const char *kTestName = "d2h_async_memory_copy_full_check";

int32_t RunOneSize(size_t size, aclrtStream stream)
{
    INFO_LOG("%s size=%zu start", kTestName, size);

    // Allocate memory on the host and device
    uint8_t *hostPtrA = nullptr;
    uint8_t *hostPtrC = nullptr;
    uint8_t *devPtrB = nullptr;
    CHECK_ERROR(aclrtMallocHost((void **)&hostPtrA, size));
    INFO_LOG("Allocate memory on the host memory %p successfully", static_cast<void *>(hostPtrA));
    CHECK_ERROR(aclrtMallocHost((void **)&hostPtrC, size));
    INFO_LOG("Allocate memory on the host memory %p successfully", static_cast<void *>(hostPtrC));

    CHECK_ERROR(aclrtMalloc((void **)&devPtrB, size, ACL_MEM_MALLOC_HUGE_FIRST));
    INFO_LOG("Allocate memory on the device memory %p successfully", static_cast<void *>(devPtrB));
    CHECK_ERROR(aclrtMemset(devPtrB, size, kDevicePoisonByte, size));

    // Write the data to the virtual address devPtrB
    FillHostPattern(hostPtrC, size);
    FillHostInversePattern(hostPtrA, size);
    CHECK_ERROR(aclrtMemcpy(devPtrB, size, hostPtrC, size, ACL_MEMCPY_HOST_TO_DEVICE));
    INFO_LOG("Write full-buffer byte pattern to the virtual memory %p", static_cast<void *>(devPtrB));

    // Copy memory from address devPtrB to address hostPtrA asynchronously
    CHECK_ERROR(aclrtMemcpyAsync(hostPtrA, size, devPtrB, size, ACL_MEMCPY_DEVICE_TO_HOST, stream));
    INFO_LOG("Copy memory from memory %p to memory %p", static_cast<void *>(devPtrB), static_cast<void *>(hostPtrA));

    // Read the value at address hostPtrA
    CHECK_ERROR(aclrtSynchronizeStream(stream));
    const bool match = ReportVerifyResult(kTestName, size, VerifyHostPattern(hostPtrA, size));

    // Release resource of the host and device
    CHECK_ERROR_WITHOUT_RETURN(aclrtFreeHost(hostPtrA));
    CHECK_ERROR_WITHOUT_RETURN(aclrtFreeHost(hostPtrC));
    CHECK_ERROR_WITHOUT_RETURN(aclrtFree(devPtrB));
    return match ? 0 : -1;
}
} // namespace

int32_t main()
{
    CHECK_ERROR(aclInit(nullptr));
    CHECK_ERROR(aclrtSetDevice(kDeviceId));
    aclrtStream stream = nullptr;
    CHECK_ERROR(aclrtCreateStream(&stream));

    int32_t result = 0;
    for (const size_t size : TestSizes()) {
        if (RunOneSize(size, stream) != 0) {
            result = -1;
        }
    }

    // Release resource of the host and device
    CHECK_ERROR_WITHOUT_RETURN(aclrtDestroyStreamForce(stream));
    CHECK_ERROR_WITHOUT_RETURN(aclrtResetDeviceForce(kDeviceId));
    CHECK_ERROR_WITHOUT_RETURN(aclFinalize());
    return result;
}
