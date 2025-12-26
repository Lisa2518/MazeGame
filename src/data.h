#ifndef DATA_H
#define DATA_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include <ctype.h>
#include <stdbool.h>
#include <time.h>
#include <malloc.h>

// ========== 宏定义 ==========
#define LENGTH 30
#define MAX_STEPS 1000       
#define MAX_ENERGY 200
#define MAX_RANK_NUM 10
#define MAX_NAME_LEN 15

#define SAVE_FILE "save.dat"
#define RANK_1_FILE "rank_1.dat"
#define RANK_2_FILE "rank_2.dat"
#define RANK_3_FILE "rank_3.dat"

// ========== 结构体定义 ==========
// 排行榜条目
typedef struct {
    char name[MAX_NAME_LEN];
    int energy;
} rank_item;

// 玩家数据
typedef struct {
    int mode;               // 0=实时模式，1=编程模式
    int energy;             // 剩余体力
    int treasure;           // 已收集宝藏数
    int steps;              // 步数
    bool trap;              // 是否踩陷阱
    char end_reason[100];   // 游戏结束原因
    char remember[MAX_STEPS];// 操作记录
    int player_x, player_y; // 玩家坐标
    int collected_treasure[LENGTH][LENGTH]; // 已收集宝藏坐标
} player_info;

// 地图信息
typedef struct {
    int row_max, col_max;   // 地图行列数
    int initial_x, initial_y;// 玩家初始坐标
    int **map;              // 地图数据
    int treasure_max;       // 总宝藏数
    int map_num;            // 地图编号
} map_info;

// 历史链表节点
typedef struct HistoryNode {
    int x, y;               // 玩家坐标
    int steps;              // 步数
    int energy;             // 体力
    int treasure;           // 宝藏数
    bool collect;           // 该步是否收集宝藏
    char dir_char;          // 操作字符
    struct HistoryNode *prev;
    struct HistoryNode *next;
} HistoryNode;

// UI状态
typedef struct UIState {
    char header[256];               // 头部标题
    char** info_list;               // 信息列表
    char** selection_opts;          // 选择项
    int max_opt_key;                // 最大选择项索引
    bool map_visible;               // 地图是否可见
    int** map_data;                 // 地图数据
    int map_row, map_col;           // 地图行列
    char hint[128];                 // 提示信息
    bool selection_active;          // 是否处于选择状态
    int selected;                   // 当前选中项
    bool game_running;              // 游戏是否运行
    int curr_map_num;               // 当前地图编号
    bool check_former_game_state;   // 检查上次游戏状态
} UIState;

// ========== 枚举定义 ==========
typedef enum {
    UP, DOWN, LEFT, RIGHT, // 移动方向
    LEAVE,                 // 退出
    STILL,                 // 原地不动
    BACK, TOWARDS,         // 撤销、恢复
    INVALID                // 无效操作
} direction;

// ========== 全局变量声明（在logic.c中定义） ==========
extern player_info *player;
extern map_info *maze;
extern UIState ui_state;
extern HistoryNode *history_head;
extern HistoryNode *history_tail;
extern HistoryNode *history_curr;

// ========== 函数声明 ==========
// UI基础函数（ui_basic.c）
void init_ui();
void set_header(char* text_str);
void set_info_list(char** text_str_list);
void set_map_visible();
void set_map_data(int** map, int row, int col);
void set_selection_options(char** options, int max_key);
int get_selection_index();
void get_input_name(char* out, int buf_size);
direction get_ch();
void set_hint(char* text_str);
void start_selection();
void end_selection();
void paint_choose();
void paint_game();

// 游戏逻辑函数（logic.c）
void init_game();
bool move_player(direction dir, char dir_char);
int check_game_events();
void init_history();
void add_history_node(int x, int y, char dir_char, int collect);
void undo_move();
void redo_move();
void free_history();
int get_map(int map_num, map_info *maze);
int ** alloc_2d_array(int row, int col);
bool save_progress();
bool clear_progress();
bool load_progress();
int check_save_map_num();
char* check_save_time();
int check_treasure();
bool check_former_game_state();
void save_rank(char* name, int energy, int map_num);
static int compare_rank(const void* a, const void* b);
void paint_rank();

// UI模式函数（ui.c）
void run_realtime();
void run_program();
void handle_input();
void check_char(char ch);

// 主流程函数（main.c）
int check_if_load();
int choose_level();
int choose_mode();
void end_page();
int check_if_load_former_break();

#endif // DATA_H