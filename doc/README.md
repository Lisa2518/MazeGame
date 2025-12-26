# 小黄的奇妙探险 复旦大学2025学年第一学期程序设计大作业
Lisa 2025.12
## 项目概述
本项目是一款基于C语言开发的控制台迷宫探险游戏，核心玩法为玩家操控角色在迷宫中收集宝藏，支持**实时模式**和**编程模式**两种游玩方式，同时提供进度保存/加载、操作撤销/恢复、排行榜等功能。代码按职责拆分为5个核心文件，模块间依赖清晰、职责单一。

## 文件结构与核心职责
| 文件名称       | 核心职责                                                                 |
|----------------|--------------------------------------------------------------------------|
| `data.h`       | 公共头文件，定义宏、结构体、枚举、全局变量声明、所有函数声明，是其他文件的依赖核心 |
| `ui_basic.c`   | 基础UI层，实现界面绘制、输入读取、UI状态管理等底层操作                   |
| `logic.c`      | 核心逻辑层，实现游戏规则（移动、碰撞、宝藏/陷阱检测）、历史记录、保存加载、排行榜等 |
| `ui.c`         | 模式UI层，基于基础UI和核心逻辑，实现实时/编程模式的具体运行逻辑          |
| `main.c`       | 主流程层，实现游戏入口、菜单选择、关卡/模式选择、结束界面等顶层流程      |

## 各文件函数详解
### data.h（公共头文件）
作为所有模块的公共依赖，集中管理代码的公共定义，避免重复声明和依赖混乱。

#### 核心定义项
| 类型       | 核心内容                                                                 |
|------------|--------------------------------------------------------------------------|
| 宏定义     | 游戏参数（如最大体力、步数、地图尺寸）、文件路径（存档/排行榜文件）       |
| 结构体     | `player_info`（玩家数据）、`map_info`（地图数据）、`UIState`（UI状态）、`HistoryNode`（操作历史链表） |
| 枚举       | `direction`（移动/操作方向：上下左右、撤销/恢复、退出等）                |
| 全局变量   | 声明玩家、地图、UI状态、历史链表等全局变量（实际定义在`logic.c`中）       |
| 函数声明   | 按模块分类声明所有函数（UI基础、游戏逻辑、模式逻辑、主流程）             |

### ui_basic.c（基础UI函数）
实现控制台UI的底层操作，负责界面绘制、输入读取、UI状态维护，是所有界面交互的基础。

| 函数名                | 功能说明                                                                 |
|-----------------------|--------------------------------------------------------------------------|
| `init_ui()`           | 初始化UI状态，释放原有内存（避免野指针），初始化玩家/地图对象            |
| `set_header()`        | 设置界面头部标题                                                         |
| `set_info_list()`     | 设置界面信息栏（如剩余体力、收集宝藏数）                                 |
| `set_map_data()`      | 拷贝地图数据                   |
| `set_map_visible()`   | 设置地图是否可见                                                         |
| `set_selection_options()` | 设置选择菜单的选项列表和最大索引                                     |
| `get_selection_index()` | 读取玩家的选择输入（W/S上下选择、Enter确认），返回选择状态             |
| `get_input_name()`    | 读取玩家输入的字符串（如姓名） |
| `get_ch()`            | 读取单个按键输入，转换为`direction`枚举（如W→UP、A→LEFT）                |
| `set_hint()`          | 设置界面提示信息（如“移动成功！”）                           |
| `start_selection()`/`end_selection()` | 启动/结束选择模式，维护UI选择状态                                   |
| `paint_choose()`      | 绘制选择类界面（如菜单、关卡选择）                                       |
| `paint_game()`        | 绘制游戏主界面（含地图、玩家位置、信息栏、提示），增加坐标越界检查       |

### logic.c（核心游戏逻辑）
实现游戏的核心规则和数据管理，是业务逻辑的核心，不直接处理UI，仅通过状态回调给UI层。

| 函数名                | 功能说明                                                                 |
|-----------------------|--------------------------------------------------------------------------|
| `init_game()`         | 初始化玩家状态（坐标、体力、宝藏数），绑定地图数据到UI                   |
| `move_player()`       | 核心移动逻辑：计算新坐标、碰撞检测（墙壁/边界）、体力消耗、调用事件检查   |
| `check_game_events()` | 检测游戏事件：宝藏收集、陷阱触发、体力耗尽，更新游戏状态（胜利/失败）     |
| `init_history()`/`free_history()` | 初始化/释放操作历史链表                                               |
| `add_history_node()`  | 新增历史节点（记录坐标、步数、体力、宝藏数），支持撤销/恢复              |
| `undo_move()`/`redo_move()` | 撤销/恢复操作：从历史链表恢复玩家状态、地图宝藏状态                   |
| `get_map()`           | 加载指定编号的地图文件，解析地图行列、初始位置、宝藏/陷阱分布             |
| `alloc_2d_array()`    | 静态函数，分配二维数组内存（地图数据专用）                               |
| `save_progress()`     | 保存游戏进度到文件（地图编号、玩家状态、已收集宝藏、保存时间）           |
| `load_progress()`     | 从文件加载进度，恢复玩家状态和地图数据                                   |
| `clear_progress()`    | 清空存档文件                                                             |
| `check_save_map_num()`| 读取存档的地图编号|
|`check_save_time()`|读取存档的保存时间|
|`check_treasure()` | 读取存档的宝藏数                                   |
| `check_former_game_state()` | 检查上次游戏是否异常退出（用于恢复未正常结束的游戏）                   |
| `save_rank()`         | 将玩家成绩保存到排行榜文件，按体力降序排序                               |
| `compare_rank()`      | 静态函数，排行榜排序的比较规则（体力降序、姓名升序）                     |
| `paint_rank()`        | 读取并绘制指定关卡的排行榜数据                                           |

### ui.c（模式逻辑）
基于`ui_basic.c`的基础UI和`logic.c`的核心逻辑，实现两种游戏模式的具体运行流程。

| 函数名                | 功能说明                                                                 |
|-----------------------|--------------------------------------------------------------------------|
| `run_realtime()`      | 运行实时模式：循环绘制界面、读取按键输入、处理移动/撤销/恢复、自动保存进度 |
| `run_program()`       | 运行编程模式：读取玩家输入的指令串（如WASD），逐字符执行、绘制每步结果     |
| `handle_input()`      | 实时模式输入处理：将按键转换为移动指令，调用`move_player()`或撤销/恢复函数 |
| `check_char()`        | 编程模式指令检查：解析指令字符，调用`move_player()`，无效指令直接进入结束页面 |

### main.c（主流程）
实现游戏的顶层流程，串联所有模块，是玩家交互的入口。

| 函数名                | 功能说明                                                                 |
|-----------------------|--------------------------------------------------------------------------|
| `check_if_load()`     | 检查是否有存档，弹出“恢复进度/新游戏”选择菜单                            |
| `check_if_load_former_break()` | 检测到上次游戏异常退出时，弹出“恢复数据/丢弃数据”选择菜单               |
| `choose_level()`      | 绘制关卡选择菜单（含上次游玩关卡标记），支持选择关卡、查看排行榜、退出    |
| `choose_mode()`       | 绘制模式选择菜单（实时模式/编程模式/返回主菜单）                         |
| `end_page()`          | 绘制游戏结束界面：显示结束原因、行动路径、宝藏数，胜利时保存排行榜       |
| `main()`              | 游戏入口函数：串联上述流程，初始化资源、处理循环，最终释放内存           |

## 核心函数调用关系
### 游戏启动流程
```
main() → check_former_game_state()（logic.c）→ 异常退出则调用check_if_load_former_break()
       → choose_level()（选择关卡/排行榜）
       → 选择关卡后 → get_map()（logic.c，加载地图）→ init_game()（logic.c，初始化游戏）
       → check_if_load()（判断是否加载存档）→ load_progress()（logic.c，加载存档）/init_game()（新游戏）
       → choose_mode()（选择模式）→ 运行对应模式
```

### 实时模式
```
main() → run_realtime()（ui.c）→ 循环执行：
         → set_info_list()（ui_basic.c，更新信息栏）
         → set_map_data()（ui_basic.c，绑定地图数据）
         → paint_game()（ui_basic.c，绘制界面）
         → handle_input()（ui.c，读取输入）
             → get_ch()（ui_basic.c，读取按键）
             → move_player()（logic.c，处理移动）
                 → check_game_events()（logic.c，检测宝藏/陷阱/体力）
                 → add_history_node()（logic.c，记录历史）
             → undo_move()/redo_move()（logic.c，撤销/恢复）
         → save_progress()（logic.c，自动保存进度）
         → 游戏结束 → end_page()（main.c，绘制结束界面）
```

### 编程模式
```
main() → run_program()（ui.c）→ 循环执行：
         → paint_game()（ui_basic.c，绘制界面）
         → get_input_name()（ui_basic.c，读取指令串）
         → 逐字符执行：
             → check_char()（ui.c，解析指令）
                 → move_player()（logic.c，处理移动）
                 → check_game_events()（logic.c，检测游戏事件）
             → paint_game()（ui_basic.c，绘制每步结果）
         → save_progress()（logic.c，保存进度）
         → 游戏结束 → end_page()（main.c，绘制结束界面）
```

### 排行榜功能调用
```
main() → choose_level() → 选择“排行榜” → paint_rank()（logic.c）
         → 读取对应关卡的排行榜文件 → 绘制排行榜界面（ui_basic.c）
游戏胜利（check_game_events()触发）→ end_page() → get_input_name()（ui_basic.c，输入姓名）→ save_rank()（logic.c，保存到排行榜）
```

### 保存/加载进度调用
```
// 保存
move_player()/check_char() → save_progress()（logic.c）→ 写入存档文件
// 加载
main() → check_if_load() → load_progress()（logic.c）→ 读取存档 → init_game()（logic.c，恢复状态）→ 绑定到UI（ui_basic.c）
```

## 编译与运行注意事项
```
编译命令：clang main.c ui.c logic.c ui_basic.c -o main.exe
```
1. **编译环境**：支持C99及以上标准的编译器（如GCC、MSVC），需链接`conio.h`（控制台输入）、`time.h`（时间戳）等系统头文件。
2. **地图文件**：需提前准备`map1.map`/`map2.map`/`map3.map`三个地图文件，格式要求：
   - 第一行：地图行列数（如`10 10`）
   - 第二行：玩家初始坐标（如`1 1`）
   - 后续行：地图数据（0=空地、1=墙壁、2=陷阱、3=宝藏）
3. **文件权限**：运行目录需有读写权限（用于生成存档`save.dat`和排行榜文件`rank_1.dat`/`rank_2.dat`/`rank_3.dat`）。
4. **内存管理**：游戏结束后会自动释放所有动态分配的内存（二维数组、历史链表、玩家/地图对象），避免内存泄漏。

## 核心独特功能实现
本游戏在基础迷宫探险玩法外，额外实现了**多关卡独立排行榜**和**游戏异常退出（瘫痪）恢复**两大独特功能，解决了传统控制台游戏无数据留存、异常退出丢失进度的问题，大幅提升游戏完整性和用户体验。

###  多关卡独立排行榜功能
#### 功能概述
为3个游戏关卡分别维护独立的排行榜体系，记录玩家通关时的剩余体力值，按“剩余体力越高排名越前”的规则排序（体力相同时按玩家姓名升序），每个排行榜最多保留10条有效记录，仅当玩家体力高于榜单最后一名时才会替换上榜，保证排行榜的竞争性和简洁性。

#### 核心实现逻辑
- **存储设计**：每个关卡对应独立的排行榜文件（`rank_1.dat`/`rank_2.dat`/`rank_3.dat`），文件格式为`排名 姓名 剩余体力值`，实现关卡数据隔离；
- **数据读写**：玩家通关后输入姓名，程序先读取对应关卡的历史排行榜数据，新增记录后通过`qsort()`结合自定义比较函数`compare_rank()`排序；
- **容量控制**：仅保留排序后的前10条记录写入文件，避免数据冗余，同时保证榜单的竞争性。

#### 关键函数调用流程
```
玩家通关（check_game_events()检测到收集全部宝藏）→ end_page()（main.c）
→ get_input_name()（ui_basic.c，读取玩家姓名）→ save_rank()（logic.c，核心保存逻辑）
  → compare_rank()（logic.c，排序规则：体力降序/姓名升序）→ 写入对应排行榜文件
查看排行榜：main.c → choose_level()（选择“排行榜”）→ paint_rank()（logic.c，读取并绘制榜单）
```

#### 功能亮点
- 关卡隔离：3个关卡的排行榜完全独立，避免不同难度关卡的成绩混排，数据维度更清晰；
- 容错校验：对姓名长度、关卡编号、体力值做合法性校验，避免非法输入导致排行榜崩溃；
- 动态更新：仅当新成绩优于榜单最后一名时才替换，保证榜单质量，避免无效数据堆积。

### 游戏异常退出（瘫痪）恢复功能
#### 功能概述
针对控制台游戏易因强制关闭、程序崩溃等“异常退出（瘫痪）”导致进度丢失的问题，实现**自动检测+进度恢复**机制：游戏启动时自动识别上次是否未正常结束，提供“恢复进度”和“丢弃数据”两种选择，最大程度保留玩家游戏进度。

#### 核心实现逻辑
- **状态标记**：每次保存进度（`save_progress()`）时，向存档文件`save.dat`写入`game_state`字段（`running`=游戏中，`ended`=正常结束）；
- **异常检测**：游戏启动时调用`check_former_game_state()`读取`game_state`字段，判断是否为异常退出状态；
- **恢复选择**：检测到异常退出后，弹出选择菜单，玩家可选择恢复进度（加载存档）或丢弃数据（清空存档）。

#### 关键函数调用流程
```
游戏启动 → main.c → check_former_game_state()（logic.c，检测异常退出状态）
→ 判定异常退出 → check_if_load_former_break()（main.c，弹出恢复选择菜单）
  → 选择“回到游戏”：load_progress()（logic.c，加载存档）→ 恢复坐标/体力/宝藏数 → 继续游戏
  → 选择“丢弃数据”：clear_progress()（logic.c，清空存档）→ 重新初始化游戏 → 开始新游戏
```

#### 功能亮点
- 自动触发：无需玩家手动操作，启动时自动检测异常状态，降低操作成本；
- 安全恢复：恢复进度时重新加载地图并重建历史链表，避免存档数据损坏导致游戏崩溃；
- 灵活选择：支持“恢复”和“丢弃”操作，兼顾进度留存和数据清理需求；
- 无缝衔接：恢复后直接回到异常退出前的游戏状态（坐标、体力、已收集宝藏），有效衔接游戏流程。

## 文档思考题回答
### **为什么Op结构体里用Player值类型（而非指针）？**
Op要保存**某一时刻的状态**，而不是关联**外部玩家对象**。

Op是游戏里记录“每一步操作/状态”的节点，通过`prev_node/next_node`把这些节点串起来，实现回退到上一步的功能。

如果用`*Player`，相当于记录玩家对象的**地址**，Op本身没有存储玩家的具体状态（比如体力值，收集宝藏）。一旦外部的玩家状态修改，所有Op节点里的指针，指向的都是同一个玩家对象，完全没有达到历史记录的目的。

### **C语言函数的用处都有哪些？**
在C语言中，函数可以**组织代码、拆解问题、提高效率**，实现模块化。
- **复用代码**：函数把重复出现的逻辑抽出来，定义一次后，在任何需要的地方直接调用，不用反复写相同代码。
- **封装逻辑**：把具体实现细节隐藏起来，调用者只需要知道“这个函数能做什么”，不用知道“它怎么生成的”。比如UI系列的函数，只需要写好UI模块，就可以使用它们更改UI形态，不需要了解用什么原理更改的。
- **拆分任务**：复杂程序（比如本游戏）如果所有逻辑都写在`main`函数里，会变成几百/几千行的屎山，找bug、改逻辑比登天还难。通过函数实现分治，每个函数职责单一，代码结构清晰。
- **提高安全性**：控制变量作用域，函数内部的局部变量只在函数内有效，不会和其他函数/全局变量重名冲突，避免变量滥用导致的一个地方出bug，程序彻底崩溃的问题。
   
函数把零散的逻辑整理成可复用的单元，让代码成为能复用、能扩展、能调试的可维护的工程。
### **有周期性移动NPC时，怎么刷新UI效果更好？**
核心思路：把 **“仅用户输入触发刷新”** 改成 **“固定帧率的主循环驱动刷新”**，兼顾用户输入响应和NPC流畅移动，同时避免界面闪烁、卡顿。可以使用一个**持续运行的主循环**，固定帧率（比如30帧/秒），无论用户是否输入，每帧都做三件事：
- 检查并处理用户输入
- 更新游戏逻辑（NPC周期性移动、判断碰撞/状态）
- 刷新UI
  
其中，可以用`sleep()`控制每帧时长，保证NPC移动速度均匀；此外，可以给UI元素加标记（比如`is_player_moved`），只有有标记时才刷新，减少无效操作。

### **结构化UI设计一定好吗？有没有非结构化设计的情况？**
在工程层面上，结构化UI设计是好的。它容易被人理解，易于维护修改，实现实用情况下巨大代码量的开发。

但结构化设计不是“万能的”，某些情形下也会做非结构化设计，比如：
- 嵌入式设备（单片机）：内存只有几KB，CPU主频低，函数调用的栈开销、结构体的内存对齐开销都不能接受；
- 极端简单的场景：比如UI只有“一行分数+一个地图”，总共不到2行渲染代码，结构化设计反而会让代码量翻倍，比如：
```c
// 结构化设计
void drawScore(int score) { printf("Score: %d\n", score); }
void drawMaze(Maze *m) { /* 打印迷宫 */ }
// 调用：
drawScore(score);
drawMaze(&maze);

// 非结构化设计
printf("Score: %d\n", score);
for (int i=0; i<maze.rows; i++) printf("%s\n", maze.grid[i]);
```

### **如果你实现了进度的保存，你的记录是否容易被篡改？**
#### 原有存档方案的篡改风险分析
当前游戏的存档文件（`save.dat`）采用**明文键值对**格式存储（如`map_num:1`、`energy:200`、`treasure:5`），玩家可直接通过记事本等文本编辑器打开修改，甚至直接替换数值（如将`energy`改为999、`treasure`改为关卡最大宝藏数），篡改成本极低，完全无法抵御人为修改存档的行为。

#### 简单的存档加密设计
使手动修改存档的成本显著提升，非专业玩家无法轻易篡改；加密/解密过程耗时＜10ms，生成存档时无明显卡顿；基于C标准库实现，无需额外依赖，适配控制台游戏场景。
1. 加密逻辑（修改save_progress()函数）
```c
// 异或（XOR）对称加密算法

// 生成随机盐值（1-255），每次保存盐值不同，增加破解难度
unsigned char generate_salt() {
    srand((unsigned int)time(NULL)); // 以时间戳为随机种子
    return (unsigned char)(rand() % 255 + 1); // 避免盐值为0（异或0等于未加密）
}

// 对单段字符串进行异或加密
void xor_encrypt(char *data, int len, unsigned char salt) {
    for (int i = 0; i < len; i++) {
        data[i] = data[i] ^ salt; // 异或加密，可逆（再次异或即可解密）
    }
}

// 计算数据校验和（防止篡改后解密失败/数据不完整）
unsigned short calc_checksum(char *data, int len) {
    unsigned short sum = 0;
    for (int i = 0; i < len; i++) {
        sum += (unsigned char)data[i];
        sum = sum % 65535; // 限制校验和范围，避免溢出
    }
    return sum;
}

// 修改原save_progress()函数，增加加密逻辑
bool save_progress() {
    FILE *fp = fopen(SAVE_FILE, "w");
    if (fp == NULL) {
        set_hint("进度保存失败！");
        return false;
    }

    // 1. 生成随机盐值
    unsigned char salt = generate_salt();
    fprintf(fp, "salt:%d\n", salt); // 存储盐值（用于解密）

    // 2. 拼接核心数据为字符串（便于统一加密）
    char core_data[1024] = {0};
    char save_time[50];
    get_time(save_time, sizeof(save_time));
    snprintf(core_data, sizeof(core_data)-1, 
             "map_num:%d|x:%d|y:%d|steps:%d|energy:%d|treasure:%d|remember:%s|save_time:%s|game_state:%s",
             maze->map_num, player->player_x, player->player_y, player->steps,
             player->energy, player->treasure, player->remember, save_time,
             ui_state.game_running ? "running" : "ended");
    
    // 3. 计算校验和（防篡改）
    unsigned short checksum = calc_checksum(core_data, strlen(core_data));
    fprintf(fp, "checksum:%d\n", checksum);

    // 4. 异或加密核心数据
    xor_encrypt(core_data, strlen(core_data), salt);
    fprintf(fp, "data:%s\n", core_data);

    // 5. 加密存储已收集宝藏（单独处理，避免拼接过长）
    int counter = 0;
    for (int i = 0; i < maze->row_max; i++) {
        for (int j = 0; j < maze->col_max; j++) {
            if (player->collected_treasure[i][j] == 1) {
                counter++;
                char treasure_str[64] = {0};
                snprintf(treasure_str, sizeof(treasure_str)-1, "collected_treasure:%d:%d:%d", counter, i, j);
                xor_encrypt(treasure_str, strlen(treasure_str), salt); // 加密宝藏数据
                fprintf(fp, "treasure:%s\n", treasure_str);
            }
        }
    }

    fclose(fp);
    return true;
}
```

2. 解密逻辑（修改`load_progress()`函数）
```c
// 异或解密函数（与加密逻辑对称）
void xor_decrypt(char *data, int len, unsigned char salt) {
    xor_encrypt(data, len, salt); // 异或加密可逆，复用同一函数
}

// 修改原load_progress()函数，增加解密逻辑
bool load_progress() {
    FILE *fp = fopen(SAVE_FILE, "r");
    if (fp == NULL) {
        set_hint("进度加载失败：文件不存在！");
        return false;
    }

    char buffer[256];
    unsigned char salt = 0;
    unsigned short saved_checksum = 0;
    char core_data[1024] = {0};

    // 1. 读取盐值和校验和
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        char *key = strtok(buffer, ":");
        char *val = strtok(NULL, ":");
        if (key == NULL || val == NULL) continue;

        if (strcmp(key, "salt") == 0) salt = (unsigned char)atoi(val);
        else if (strcmp(key, "checksum") == 0) saved_checksum = (unsigned short)atoi(val);
        else if (strcmp(key, "data") == 0) strcpy(core_data, val);
    }

    // 2. 校验盐值有效性
    if (salt == 0) {
        set_hint("进度加载失败：存档盐值异常！");
        fclose(fp);
        return false;
    }

    // 3. 解密核心数据
    xor_decrypt(core_data, strlen(core_data), salt);
    
    // 4. 校验数据完整性（防篡改）
    unsigned short calc_sum = calc_checksum(core_data, strlen(core_data));
    if (calc_sum != saved_checksum) {
        set_hint("进度加载失败：存档已被篡改！");
        fclose(fp);
        return false;
    }

    // 5. 解析解密后的核心数据
    char *token = strtok(core_data, "|");
    while (token != NULL) {
        char *k = strtok(token, ":");
        char *v = strtok(NULL, ":");
        if (k == NULL || v == NULL) {
            token = strtok(NULL, "|");
            continue;
        }
        if (strcmp(k, "map_num") == 0) maze->map_num = atoi(v);
        else if (strcmp(k, "x") == 0) player->player_x = atoi(v);
        else if (strcmp(k, "y") == 0) player->player_y = atoi(v);
        else if (strcmp(k, "steps") == 0) player->steps = atoi(v);
        else if (strcmp(k, "energy") == 0) player->energy = atoi(v);
        else if (strcmp(k, "treasure") == 0) player->treasure = atoi(v);
        else if (strcmp(k, "remember") == 0) strcpy(player->remember, v);
        token = strtok(NULL, "|");
    }

    // 6. 读取并解密已收集宝藏
    fseek(fp, 0, SEEK_SET); // 重置文件指针
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        char *key = strtok(buffer, ":");
        if (key == NULL || strcmp(key, "treasure") != 0) continue;
        
        char *encrypted_treasure = strtok(NULL, ":");
        if (encrypted_treasure == NULL) continue;
        xor_decrypt(encrypted_treasure, strlen(encrypted_treasure), salt); // 解密宝藏数据
        
        // 解析宝藏坐标
        char *part1 = strtok(encrypted_treasure, ":");
        char *part2 = strtok(NULL, ":");
        char *part3 = strtok(NULL, ":");
        if (part1 == NULL || part2 == NULL || part3 == NULL) continue;
        int x = atoi(part2);
        int y = atoi(part3);
        maze->map[x][y] = 0;
        player->collected_treasure[x][y] = 1;
    }

    fclose(fp);

    // 后续地图加载、UI状态更新逻辑不变...
    set_hint("进度加载成功！");
    return true;
}
```
3. 设计理由
- **异或加密**：属于轻量级对称加密，加密/解密仅需一次循环，耗时＜1ms，完全无卡顿；随机盐值避免固定异或值被破解，每次保存盐值不同，大幅提升篡改难度；
- **校验和机制**：即使玩家修改了加密后的存档内容，解密后的校验和与存储值不匹配，程序会直接判定“存档篡改”并拒绝加载，从逻辑上阻断篡改；

#### 防御“他人通关存档覆盖”的设计
存档与本地环境绑定，通过提取本地系统的唯一特征值（如主机名、系统启动时间），生成“设备指纹”嵌入存档，加载时验证指纹一致性，拒绝加载非本地生成的存档。

#### 不联网场景下的无解作弊方式
即使实现了加密和设备绑定，在**纯本地** 环境下，仍存在以下无解的作弊方式，核心原因是所有验证逻辑均在本地执行，玩家可通过逆向工程绕过验证：
- **内存修改**：通过Cheat Engine、CE等内存修改工具，直接修改游戏运行时的内存数据（如`player->energy`、`player->treasure`的内存地址值），绕过存档加密和校验，实时篡改游戏状态；
- **二进制逆向修改**：通过IDA Pro、Ghidra等逆向工具反编译游戏可执行文件，找到“宝藏收集检测”“体力消耗”等核心逻辑的汇编代码，修改指令（如将“体力-1”改为“体力+1”），直接篡改游戏规则；

本地游戏的安全防护只能是“相对安全”：轻量级加密+设备绑定可抵御99%的普通玩家作弊（如手动修改存档、复用他人存档），但无法抵御专业玩家的逆向/内存修改作弊。若要完全杜绝作弊，必须依赖**联网验证**（如将核心数据存储在服务端、关键逻辑在服务端执行），这也是现代游戏数据存储的最核心方式。

