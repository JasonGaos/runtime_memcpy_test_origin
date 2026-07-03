# Runtime Memory Copy Original-Style Full Buffer Tests

本目录是一个独立 repo，用官方 `runtime/example/1_basic_features/memory` 里四个基础内存拷贝样例的结构来做增强测试。

它和 `runtime_memcpy_test` 的区别是：这里尽量保留原版 sample 的目录名、`main.cpp` 流程、`CMakeLists.txt`/`run.sh` 形态和日志风格，只把单个 `int` 检查增强为多长度、全 buffer、逐字节检查。

## 覆盖样例

- `1_h2d_sync_memory_copy`：同步 Host-to-Device，待测 `aclrtMemcpy(..., ACL_MEMCPY_HOST_TO_DEVICE)`。
- `2_h2d_async_memory_copy`：异步 Host-to-Device，待测 `aclrtMemcpyAsync(..., ACL_MEMCPY_HOST_TO_DEVICE, stream)`。
- `3_d2h_sync_memory_copy`：同步 Device-to-Host，待测 `aclrtMemcpy(..., ACL_MEMCPY_DEVICE_TO_HOST)`。
- `4_d2h_async_memory_copy`：异步 Device-to-Host，待测 `aclrtMemcpyAsync(..., ACL_MEMCPY_DEVICE_TO_HOST, stream)`。

## 增强点

- 原版只写入并检查第一个 `int`，本 repo 对整个 buffer 逐字节校验。
- 原版固定 `1MB`，本 repo 覆盖 `1, 3, 63, 64, 257, 4096, 4097, 1048576, 1048703` 字节。
- 包含奇数字节、非对齐长度、页边界、`1MB` 和 `1MB + 127`。
- Host 源 buffer 使用确定性 byte pattern，Host 目的 buffer 使用反 pattern 预填充。
- Device buffer 在拷贝前使用 `aclrtMemset` 写入毒化字节，避免未覆盖区域偶然通过。
- 失败时输出 mismatch 总数、首个错误 offset、期望字节和实际字节。

## 校验方式

H2D 样例保持“Host 写数据，拷贝到 Device”的主流程；为了完整检查 Device 内容，会把 Device buffer 再读回 Host 后逐字节比较。

D2H 样例保持“从 Device 拷贝到 Host”的主流程；为了不引入新的自定义 Device kernel，Device buffer 先由一次 H2D 同步拷贝预置为确定性 byte pattern，再执行待测 D2H 拷贝。

这一版不使用 AscendC 自定义检查 kernel，只依赖 ACL runtime API。

## 运行

先确保 CANN 环境可用：

```bash
source ${install_root}/cann/set_env.sh
```

运行全部测试：

```bash
bash runtime_memcpy_original_style_test/run_all.sh
```

单独运行：

```bash
bash runtime_memcpy_original_style_test/1_h2d_sync_memory_copy/run.sh
bash runtime_memcpy_original_style_test/2_h2d_async_memory_copy/run.sh
bash runtime_memcpy_original_style_test/3_d2h_sync_memory_copy/run.sh
bash runtime_memcpy_original_style_test/4_d2h_async_memory_copy/run.sh
```

成功时会看到每个尺寸输出 `all bytes match`。任何字节不一致都会使测试进程返回非 0。
