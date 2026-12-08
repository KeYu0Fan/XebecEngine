thirdparty 第三方源码
======================
定位: 外部库源码; 只在对应包装层内引用.

当前状态
--------
暂无. JSON 若采用 cJSON/yyjson, 放这里, 只在 core/as/json.c 内引用;
需要决定内存所有权(库自管 + json_free, 或复制进 arena).

目录结构见 结构.txt.
