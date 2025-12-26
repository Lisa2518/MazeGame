#include "data.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <conio.h>
#include <windows.h>

// ========== 全局变量定义 ==========
player_info *player = NULL;
map_info *maze = NULL;
UIState ui_state = {0};
HistoryNode *history_head = NULL;
HistoryNode *history_tail = NULL;
HistoryNode *history_curr = NULL;

// ========== 游戏初始化 ==========
void init_game() {
    // 初始化玩家
    if (player != NULL) {
        player->player_x = maze->initial_x;
        player->player_y = maze->initial_y;
        player->energy = MAX_ENERGY;
        player->treasure = 0;
        player->steps = 0;
        player->trap = false;
        memset(player->remember, 0, sizeof(player->remember));
        memset(player->end_reason, 0, sizeof(player->end_reason));
        memset(player->collected_treasure, 0, sizeof(player->collected_treasure));
    }

    // 初始化UI
    ui_state.game_running = true;
    ui_state.map_visible = true;
    set_map_data(maze->map, maze->row_max, maze->col_max);
    
    // 初始化游戏时记录初始状态到历史
    if (player->mode == 0) {
        init_history();
        add_history_node(player->player_x, player->player_y, ' ', 0);
    }
}

// ========== 移动逻辑 ==========
bool move_player(direction dir, char dir_char) {
    if (player == NULL || maze == NULL) return false;
    if (!ui_state.game_running) return false; // 游戏结束后禁止移动

    int new_x = player->player_x;
    int new_y = player->player_y;

    // 计算新坐标
    switch (dir) {
        case UP: new_x -= 1; break;
        case DOWN: new_x += 1; break;
        case LEFT: new_y -= 1; break;
        case RIGHT: new_y += 1; break;
        case STILL: return true; // 原地不动
        default: return false;
    }

    // 碰撞检测
    if (new_x < 0 || new_x >= maze->row_max || new_y < 0 || new_y >= maze->col_max ||
        ui_state.map_data[new_x][new_y] == 1) {
        player->energy--;
        set_hint("无法移动：遇到墙壁！");
        if (player->energy <= 0) {
            ui_state.game_running = false;
            strcpy(player->end_reason, "体力值耗尽！");
        }
        return false;
    }

    // 更新玩家状态
    player->player_x = new_x;
    player->player_y = new_y;
    player->steps++;
    player->energy--; 
    if (player->steps < MAX_STEPS) player->remember[player->steps - 1] = dir_char; // 记录操作

    // 检查游戏事件（宝藏/陷阱/体力值）
    int collect = check_game_events(); // 用collect传递是否在此步中收集宝藏

    // 实时模式记录历史
    if (player->mode == 0) {
        add_history_node(new_x, new_y, dir_char, collect);
    }

    // 刷新地图
    set_map_data(maze->map, maze->row_max, maze->col_max);
    set_hint("移动成功！");
    return true;
}

// ========== 游戏事件检查（宝藏/陷阱/体力值） ==========
int check_game_events() {
    if (player == NULL || maze == NULL) return 0;

    // 离开陷阱扣体力值
    if (player->trap) {
        player->energy--;
        player->trap = false;
    }

    // 体力值耗尽
    if (player->energy <= 0) {
        ui_state.game_running = false;
        strcpy(player->end_reason, "体力值耗尽！");
        paint_game();
        return 0;
    }

    // 收集宝藏
    int collect = 0;
    if (ui_state.map_data[player->player_x][player->player_y] == 3) {
        player->treasure++;
        collect = 1;

        // 移除地图上的宝藏
        ui_state.map_data[player->player_x][player->player_y] = 0;
        maze->map[player->player_x][player->player_y] = 0;
        player->collected_treasure[player->player_x][player->player_y] = 1;
        
        // 收集所有宝藏，游戏胜利
        if (player->treasure >= maze->treasure_max) {
            strcpy(player->end_reason, "恭喜你，小黄找到了所有宝藏！");
            ui_state.game_running = false;
        }
    }

    // 踩陷阱
    if (ui_state.map_data[player->player_x][player->player_y] == 2) {
        player->trap = true;
    }

    // 更新信息栏
    static char temp_hint[2][128];
    snprintf(temp_hint[0], sizeof(temp_hint[0])-1, "已收集的宝箱数：%d", player->treasure);
    snprintf(temp_hint[1], sizeof(temp_hint[1])-1, "剩余体力值：%d", player->energy);
    char* info_lists[] = {temp_hint[0], temp_hint[1], NULL};
    set_info_list(info_lists);

    return collect;
}

// ========== 撤销恢复 ==========
void init_history() {
    free_history();
    history_head = NULL;
    history_tail = NULL;
    history_curr = NULL;
}

// 创建新节点
void add_history_node(int x, int y, char dir_char, int collect) {
    // 截断当前节点之后的所有历史（撤销/恢复后新增操作会覆盖后续）
    if (history_curr != NULL && history_curr->next != NULL) {
        HistoryNode *tmp = history_curr->next;
        while (tmp != NULL) {
            HistoryNode *next = tmp->next;
            free(tmp);
            tmp = next;
        }
        history_curr->next = NULL;
        history_tail = history_curr; // 更新尾节点为当前节点
    }

    // 创建新节点
    HistoryNode *new_node = (HistoryNode*)malloc(sizeof(HistoryNode));
    if (new_node == NULL) {
        set_hint("内存分配失败！");
        return;
    }

    // 给新结点赋值
    new_node->x = x;
    new_node->y = y;
    new_node->steps = player->steps;
    new_node->energy = player->energy;
    new_node->treasure = player->treasure;
    new_node->collect = collect;
    new_node->dir_char = dir_char;
    new_node->prev = NULL;
    new_node->next = NULL;

    // 将新节点添加到历史链表
    if (history_head == NULL) { // 空链表
        history_head = new_node;
        history_tail = new_node;
        history_curr = new_node;
    } else { // 非空链表，接在当前节点后
        history_curr->next = new_node;
        new_node->prev = history_curr;
        history_tail = new_node; // 更新尾节点
        history_curr = new_node;  // 当前节点指向新节点
    }
}

// 撤销时完整恢复所有状态（UI地图，已收集宝藏标记）
void undo_move() {
    if (history_curr == NULL || history_curr->prev == NULL) {
        set_hint("无法撤销：已经是最初位置！");
        return;
    }
    if (!ui_state.game_running) return; // 游戏结束后禁止撤销

    HistoryNode *prev_node = history_curr->prev;
    
    // 恢复玩家状态
    player->player_x = prev_node->x;
    player->player_y = prev_node->y;
    player->steps = prev_node->steps;
    player->energy = prev_node->energy;
    player->treasure = prev_node->treasure;

    // 恢复宝藏状态
    if (history_curr->collect == 1) { // 撤销的是“收集宝藏”操作
        // 恢复地图上的宝藏（maze和UI双同步）
        maze->map[history_curr->x][history_curr->y] = 3;
        ui_state.map_data[history_curr->x][history_curr->y] = 3;
        // 清除已收集标记
        player->collected_treasure[history_curr->x][history_curr->y] = 0;
    }

    // 清空后续操作记录
    if (player->steps < MAX_STEPS) {
        memset(player->remember + player->steps, 0, MAX_STEPS - player->steps);
    }

    // 更新当前历史节点
    history_curr = prev_node;
    
    // 刷新地图和信息
    set_map_data(maze->map, maze->row_max, maze->col_max);
    check_game_events(); // 刷新信息栏
    set_hint("撤销成功！");
}

// 恢复时完整恢复所有状态（UI地图，已收集宝藏标记）
void redo_move() {
    if (history_curr == NULL || history_curr->next == NULL) {
        set_hint("无法恢复：已经是最新位置！");
        return;
    }
    if (!ui_state.game_running) return; // 游戏结束后禁止恢复

    HistoryNode *next_node = history_curr->next;
    
    // 恢复玩家核心状态
    player->player_x = next_node->x;
    player->player_y = next_node->y;
    player->steps = next_node->steps;
    player->energy = next_node->energy;
    player->treasure = next_node->treasure;

    // 恢复宝藏状态
    if (next_node->collect == 1) { // 恢复的是“收集宝藏”操作
        // 移除地图上的宝藏（maze和UI双同步）
        maze->map[next_node->x][next_node->y] = 0;
        ui_state.map_data[next_node->x][next_node->y] = 0;
        // 标记为已收集
        player->collected_treasure[next_node->x][next_node->y] = 1;
    }

    // 恢复操作记录
    if (player->steps < MAX_STEPS) {
        player->remember[player->steps - 1] = next_node->dir_char;
    }

    // 更新当前历史节点
    history_curr = next_node;
    
    // 刷新地图和信息
    set_map_data(maze->map, maze->row_max, maze->col_max);
    check_game_events(); // 刷新信息栏
    set_hint("恢复成功！");
}

// 释放内存
void free_history() {
    HistoryNode *tmp = history_head;
    while (tmp != NULL) {
        HistoryNode *next = tmp->next;
        free(tmp);
        tmp = next;
    }
    history_head = NULL;
    history_tail = NULL;
    history_curr = NULL;
}

// ========== 地图加载 ==========
// 动态分配内存给一个二维数组
int** alloc_2d_array(int row, int col) {
    int **arr = (int**)malloc(row * sizeof(int*));
    for (int i = 0; i < row; i++) {
        arr[i] = (int*)calloc(col, sizeof(int));
    }
    return arr;
}

// 从文件中读取地图
int get_map(int map_num, map_info *maze) {
    if (maze == NULL) {
        fprintf(stderr, "错误：maze指针未初始化！\n");
        return -1;
    }

    // 地图文件名
    const char *filename = NULL;
    switch (map_num) {
        case 1: filename = "map1.map"; break;
        case 2: filename = "map2.map"; break;
        case 3: filename = "map3.map"; break;
        default:
            fprintf(stderr, "错误：无效的地图编号%d！\n", map_num);
            return -1;
    }

    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        fprintf(stderr, "错误：无法打开地图文件 %s！\n", filename);
        return -1;
    }

    // 读取地图行列
    char buffer[1024] = {0};
    if (fgets(buffer, sizeof(buffer), fp) == NULL) {
        fprintf(stderr, "错误：读取地图行列数失败！\n");
        fclose(fp);
        return -1;
    }
    int row_max, col_max;
    if (sscanf(buffer, "%d %d", &row_max, &col_max) != 2) {
        fprintf(stderr, "错误：地图行列数格式错误！\n");
        fclose(fp);
        return -1;
    }
    maze->row_max = row_max;
    maze->col_max = col_max;

    // 释放原有地图
    if (maze->map != NULL) {
        for (int i = 0; i < maze->row_max; i++) free(maze->map[i]);
        free(maze->map);
    }
    maze->map = alloc_2d_array(row_max, col_max);

    // 读取初始位置
    memset(buffer, 0, sizeof(buffer));
    if (fgets(buffer, sizeof(buffer), fp) == NULL) {
        fprintf(stderr, "错误：读取玩家初始位置失败！\n");
        fclose(fp);
        return -1;
    }
    if (sscanf(buffer, "%d %d", &maze->initial_y, &maze->initial_x) != 2) {
        fprintf(stderr, "错误：玩家初始位置格式错误！\n");
        fclose(fp);
        return -1;
    }

    // 读取地图数据
    int row = 0;
    while (fgets(buffer, sizeof(buffer), fp) != NULL && row < row_max) {
        buffer[strcspn(buffer, "\n\r")] = '\0';
        int col = 0;
        char *num_ptr = buffer;
        while (col < col_max && *num_ptr != '\0') {
            // 跳过非数字字符
            while (*num_ptr != '\0' && !isdigit(*num_ptr) && *num_ptr != '-') num_ptr++;
            if (*num_ptr == '\0') break;
            sscanf(num_ptr, "%d", &maze->map[row][col]);
            col++;
            // 跳过当前数字
            while (*num_ptr != '\0' && (isdigit(*num_ptr) || *num_ptr == '-')) num_ptr++;
        }
        row++;
    }

    // 统计总宝藏数
    maze->treasure_max = 0;
    for (int i = 0; i < row_max; i++) {
        for (int j = 0; j < col_max; j++) {
            if (maze->map[i][j] == 3) maze->treasure_max++;
        }
    }

    fclose(fp);
    return 0;
}

// ========== 进度保存/加载 ==========
// 获取时间
static void get_time(char *time_str, int buf_size) {
    time_t now = time(NULL);
    struct tm *local_tm = localtime(&now);
    strftime(time_str, buf_size, "%Y-%m-%d %H:%M:%S", local_tm);
    time_str[buf_size - 1] = '\0';
}

// 保存进度
bool save_progress() {
    FILE *fp = fopen(SAVE_FILE, "w");
    if (fp == NULL) {
        set_hint("进度保存失败！");
        return false;
    }

    char save_time[50];
    get_time(save_time, sizeof(save_time));

    // 写入基础数据
    fprintf(fp, "map_num:%d\n", maze->map_num);
    fprintf(fp, "x:%d\n", player->player_x);
    fprintf(fp, "y:%d\n", player->player_y);
    fprintf(fp, "steps:%d\n", player->steps);
    fprintf(fp, "energy:%d\n", player->energy);
    fprintf(fp, "treasure:%d\n", player->treasure);
    fprintf(fp, "remember:%s\n", player->remember);
    fprintf(fp, "save_time:%s\n", save_time);
    fprintf(fp, "game_state:%s\n", ui_state.game_running ? "running" : "ended");

    // 写入已收集宝藏
    int counter = 0;
    for (int i = 0; i < maze->row_max; i++) {
        for (int j = 0; j < maze->col_max; j++) {
            if (player->collected_treasure[i][j] == 1) {
                counter++;
                fprintf(fp, "collected_treasure:%d:%d:%d\n", counter, i, j);
            }
        }
    }

    fclose(fp);
    return true;
}

// 清除存档
bool clear_progress() {
    const char *file_path = "save.dat";
    if (remove(file_path) == 0) {
        return true;
    } else {
        return false; 
    }
}

// 加载进度
bool load_progress() {
    FILE *fp = fopen(SAVE_FILE, "r");
    if (fp == NULL) {
        set_hint("进度加载失败：文件不存在！");
        return false;
    }

    char buffer[256];
    int map_num = 0;
    // 读取基础数据
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        char *key = strtok(buffer, ":");
        char *val = strtok(NULL, ":");
        if (key == NULL || val == NULL) continue;

        if (strcmp(key, "map_num") == 0) map_num = atoi(val);
        else if (strcmp(key, "x") == 0) player->player_x = atoi(val);
        else if (strcmp(key, "y") == 0) player->player_y = atoi(val);
        else if (strcmp(key, "steps") == 0) player->steps = atoi(val);
        else if (strcmp(key, "energy") == 0) player->energy = atoi(val);
        else if (strcmp(key, "treasure") == 0) player->treasure = atoi(val);
        else if (strcmp(key, "remember") == 0) strcpy(player->remember, val);
    }
    fclose(fp);

    // 加载地图
    if (get_map(map_num, maze) != 0) {
        set_hint("进度加载失败：地图文件不存在！");
        return false;
    }

    // 读取已收集宝藏
    fp = fopen(SAVE_FILE, "r");
    if (fp == NULL) return false;
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        char *part1 = strtok(buffer, ":");
        char *part2 = strtok(NULL, ":");
        char *part3 = strtok(NULL, ":");
        char *part4 = strtok(NULL, ":");
        if (part1 == NULL || part2 == NULL || part3 == NULL || part4 == NULL) continue;

        if (strcmp(part1, "collected_treasure") == 0) {
            int x = atoi(part3);
            int y = atoi(part4);
            maze->map[x][y] = 0;
            ui_state.map_data[x][y] = 0; // 同步UI地图
            player->collected_treasure[x][y] = 1;
        }
    }
    fclose(fp);

    // 更新UI状态
    ui_state.curr_map_num = map_num;
    ui_state.map_data = maze->map;
    ui_state.map_row = maze->row_max;
    ui_state.map_col = maze->col_max;
    ui_state.map_visible = true;
    maze->map_num = map_num;

    // 重建历史链表
    init_history();
    add_history_node(player->player_x, player->player_y, ' ', 0);

    set_hint("进度加载成功！");
    return true;
}

// 快速读取地图序号
int check_save_map_num() {
    FILE *fp = fopen(SAVE_FILE, "r");
    if (fp == NULL) return 0;

    char buffer[256];
    int map_num = 0;
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        char *key = strtok(buffer, ":");
        char *val = strtok(NULL, ":");
        if (key == NULL || val == NULL) continue;
        if (strcmp(key, "map_num") == 0) map_num = atoi(val);
    }
    fclose(fp);
    return map_num;
}

// 快速读取存档时间
char* check_save_time() {
    FILE *fp = fopen(SAVE_FILE, "r");
    if (fp == NULL) return "无保存记录";

    char buffer[256];
    static char time_str[50] = {0};
    memset(time_str, 0, sizeof(time_str));
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        char *key = strtok(buffer, ":");
        char *val = strtok(NULL, "\0"); 
        if (key == NULL || val == NULL) continue;
        if (strcmp(key, "save_time") == 0) strcpy(time_str, val);
    }
    fclose(fp);
    return time_str[0] ? time_str : "无保存记录";
}

// 快速读取收集宝藏
int check_treasure() {
    FILE *fp = fopen(SAVE_FILE, "r");
    if (fp == NULL) return 0;

    char buffer[256];
    int treasure = 0;
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        char *key = strtok(buffer, ":");
        char *val = strtok(NULL, ":");
        if (key == NULL || val == NULL) continue;
        if (strcmp(key, "treasure") == 0) treasure = atoi(val);
    }
    fclose(fp);
    return treasure;
}

// 快速读取上一局结束状态
bool check_former_game_state() {
    FILE *fp = fopen(SAVE_FILE, "r");
    if (fp == NULL) return false;

    char buffer[256];
    bool game_running = false;
    while (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = '\0';
        char *key = strtok(buffer, ":");
        char *val = strtok(NULL, ":");
        if (key == NULL || val == NULL) continue;
        if (strcmp(key, "game_state") == 0) {
            game_running = (strcmp(val, "running") == 0);
        }
    }
    fclose(fp);
    return game_running;
}

// ========== 排行榜 ==========
// 排序函数
static int compare_rank(const void* a, const void* b) {
    rank_item* ra = (rank_item*)a;
    rank_item* rb = (rank_item*)b;
    if (ra->energy != rb->energy) {
        return rb->energy - ra->energy; // 剩余体力降序
    }
    return strcmp(ra->name, rb->name); // 姓名升序
}

// 保存排行榜
void save_rank(char* name, int energy, int map_num) {
    if (name == NULL || strlen(name) >= MAX_NAME_LEN - 1 || map_num < 1 || map_num > 3 || energy < 0) {
        set_hint("排行榜保存失败：参数错误！");
        return;
    }

    // 确定排行榜文件
    const char* rank_file = NULL;
    switch (map_num) {
        case 1: rank_file = RANK_1_FILE; break;
        case 2: rank_file = RANK_2_FILE; break;
        case 3: rank_file = RANK_3_FILE; break;
        default: return;
    }

    // 读取历史数据
    rank_item rank_list[MAX_RANK_NUM] = {0};
    int rank_count = 0;
    FILE* fp_read = fopen(rank_file, "r");
    if (fp_read != NULL) {
        char line[128] = {0};
        while (fgets(line, sizeof(line), fp_read) != NULL && rank_count < MAX_RANK_NUM) {
            rank_item item = {0};
            int seq;
            if (sscanf(line, "%d %19s %d", &seq, item.name, &item.energy) == 3) {
                rank_list[rank_count++] = item;
            }
            memset(line, 0, sizeof(line));
        }
        fclose(fp_read);
    }

    // 添加新数据
    int is_added = 0;
    if (rank_count < MAX_RANK_NUM) {
        strncpy(rank_list[rank_count].name, name, MAX_NAME_LEN - 1);
        rank_list[rank_count].name[MAX_NAME_LEN - 1] = '\0';
        rank_list[rank_count].energy = energy;
        rank_count++;
        is_added = 1;
    } else {
        // 替换最后一名（能量更高）
        if (energy > rank_list[MAX_RANK_NUM - 1].energy) {
            strncpy(rank_list[MAX_RANK_NUM - 1].name, name, MAX_NAME_LEN - 1);
            rank_list[MAX_RANK_NUM - 1].name[MAX_NAME_LEN - 1] = '\0';
            rank_list[MAX_RANK_NUM - 1].energy = energy;
            is_added = 1;
        }
    }

    // 排序
    if (rank_count > 1) {
        qsort(rank_list, rank_count, sizeof(rank_item), compare_rank);
    }

    // 写入文件
    FILE* fp_write = fopen(rank_file, "w");
    if (fp_write == NULL) {
        set_hint("排行榜保存失败：文件写入错误！");
        return;
    }
    for (int i = 0; i < rank_count; i++) {
        fprintf(fp_write, "%-5d%-20s%-10d\n", i + 1, rank_list[i].name, rank_list[i].energy);
    }
    fclose(fp_write);

    set_hint(is_added ? "排行榜保存成功！" : "能量值不足，未上榜！");
}

// 打印排行榜
void paint_rank() {
    init_ui();
    set_header("请选择关卡\n");
    char* mode_opts[] = {"平凡之路", "康庄大道", "魔王之旅", NULL};
    set_selection_options(mode_opts, 3);
    start_selection();
    paint_choose();
    int map_num = ui_state.selected + 1;

    // 读取并显示排行榜
    system("cls");
    const char* rank_file = NULL;
    switch (map_num) {
        case 1: rank_file = RANK_1_FILE; printf("<平凡之路>排行榜\n"); break;
        case 2: rank_file = RANK_2_FILE; printf("<康庄大道>排行榜\n"); break;
        case 3: rank_file = RANK_3_FILE; printf("<魔王之旅>排行榜\n"); break;
        default: return;
    }

    FILE* fp_read = fopen(rank_file, "r");
    if (fp_read == NULL) {
        printf("暂无排行榜数据！按任意键返回...");
        _getch();
        return;
    }

    printf("\n%-5s%-20s%-10s\n", "排名", "姓名", "剩余体力值");
    char buf[100];
    while (fgets(buf, sizeof(buf), fp_read) != NULL) {
        printf("%s", buf);
    }
    fclose(fp_read);

    printf("\n按任意键返回主菜单...");
    _getch();
}

