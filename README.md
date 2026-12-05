# 外卖点餐与配送系统 —— 分析与测试版本（实验四）

本项目在实验三实现的基础上，新增了商家菜单批量导入模块，并按实验四的要求完成
静态分析、形式化验证、单元/集成测试、覆盖率统计、模糊测试与持续集成。
业务主体仍是 C++17 的命令行程序，领域层与应用层不依赖具体存储，便于白盒测试。

## 1. 目录结构

```
project/
├── CMakeLists.txt            构建脚本（C + C++17）
├── README.md                 本文件
├── .github/workflows/ci.yml  GitHub Actions 工作流
├── include/delivery/
│   ├── common.h              金额、错误码、时钟、ID 生成
│   ├── domain_types.h        实体与枚举
│   ├── domain_rules.h        状态机、权限矩阵、校验
│   ├── repositories.h        仓储接口
│   ├── memory_repository.h   内存仓储实现
│   ├── services.h            应用服务声明
│   ├── menu_csv.h            CSV 解析器接口（C，可被模型检测器验证）
│   └── menu_import.h         菜单导入服务接口
├── src/                      实现文件
│   ├── menu_csv.c            C 解析器（实验四新增）
│   ├── menu_import.cpp       导入包装与错误汇总（实验四新增）
│   └── ...                   实验三的领域服务
├── apps/main.cpp             命令行入口（--demo / --interactive）
├── tests/                    GoogleTest 单元测试与 1 组集成测试
└── fuzz/                     AFL++ 模糊测试工程与语料
```

## 2. 构建与测试

依赖：CMake ≥ 3.16、GCC 8+（同时支持 C 与 C++17）、Ninja（可选）、
GoogleTest 1.14.0（由 CMake FetchContent 拉取）。

```bash
cmake -S . -B build -G Ninja -DDELIVERY_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

默认关闭测试，避免无网络的构建机连主程序都无法编译。断网时可以把
googletest 源码放到本地并指定：

```bash
cmake -S . -B build -G Ninja -DDELIVERY_BUILD_TESTS=ON \
  -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=/path/to/googletest-1.14.0
```

覆盖率构建（gcov + gcovr）：

```bash
cmake -S . -B build-cov -G Ninja \
  -DDELIVERY_BUILD_TESTS=ON -DDELIVERY_ENABLE_COVERAGE=ON
cmake --build build-cov
ctest --test-dir build-cov
gcovr -r . --filter 'src/menu_csv.c' --filter 'src/menu_import.cpp' \
  --fail-under-line 80 --txt --html-details coverage.html
```

## 3. 运行

```bash
./build/delivery_cli --demo          # 固定演示流程
./build/delivery_cli --interactive   # 交互菜单
```

`--demo` 使用可控时钟，输出可复现。

## 4. 菜单批量导入

`CatalogService::ImportMenu(merchant, shop_id, csv)` 接收商家后台导出的
UTF-8 CSV，格式为：

```
name,category,price_cents,daily_qty,spec
宫保鸡丁,热菜,3200,20,微辣
```

规则：

- 每个字段都有长度上限（名称 19 字节、分类 15 字节、规格 23 字节）；
- 单价与日库存必须是正整数，且小计不得超过 `INT_MAX`；
- 单次最多导入 16 行、文件不超过 4096 字节；
- 合法行写入仓储，非法行计入 `rejected`，原因写入 `errors`，不会中断整批。

解析器用纯 C 实现（`src/menu_csv.c`），因此可以被 CBMC 直接做有界模型检测；
C++ 包装层只负责 `std::string` 与仓储对象之间的转换。

## 5. 模糊测试

```bash
cd fuzz
./build_fuzz.sh
mkdir -p in out
printf '宫保鸡丁,热菜,3200,20,微辣\n' > in/seed.csv
AFL_USE_ASAN=1 afl-fuzz -i in -o out -m none -- ./build-fuzz/fuzz_menu_import @@
```

## 6. 代码规模与质量

- 实验三主体：6 个头文件、12 个实现文件、约 3.4k 行有效代码；
- 实验四新增：2 个头文件、2 个实现文件、2 个测试文件、1 个模糊测试入口；
- 全部 51 个 GoogleTest 用例通过；
- 导入模块行覆盖率 95.1%（`menu_csv.c` 96%，`menu_import.cpp` 92%）。
