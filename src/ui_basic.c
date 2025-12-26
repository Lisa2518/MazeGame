#include "data.h"

// ========== 基础UI初始化 ==========
void init_ui() {
    memset(&ui_state, 0, sizeof(UIState));
    ui_state.selected = 0;
    ui_state.selection_active = false;
    ui_state.map_visible = false;
    ui_state.game_running = true; // 初始化游戏运行状态

    // 释放原有地图数据，避免野指针
    if (ui_state.map_data != NULL) {
        for (int i = 0; i < ui_state.map_row; i++) free(ui_state.map_data[i]);
        free(ui_state.map_data);
        ui_state.map_data = NULL;
    }

    // 初始化地图/玩家对象
    if (maze == NULL) {
        maze = (map_info*)malloc(sizeof(map_info));
        memset(maze, 0, sizeof(map_info));
    }
    if (player == NULL) {
        player = (player_info*)malloc(sizeof(player_info));
        memset(player, 0, sizeof(player_info));
    }

    init_history();
}

// 设置头部标题
void set_header(char* text_str) {
    if (text_str == NULL) return;
    strncpy(ui_state.header, text_str, sizeof(ui_state.header)-1);
    ui_state.header[sizeof(ui_state.header)-1] = '\0';
}

// 设置信息列表
void set_info_list(char** text_str_list) {
    ui_state.info_list = text_str_list;
}

// 设置地图可见
void set_map_visible() {
    ui_state.map_visible = true;
}

// 设置地图数据
void set_map_data(int** map, int row, int col) {
    // 释放原有数据
    if (ui_state.map_data != NULL) {
        for (int i = 0; i < ui_state.map_row; i++) free(ui_state.map_data[i]);
        free(ui_state.map_data);
        ui_state.map_data = NULL;
    }

    // 检查地图尺寸
    if (row > LENGTH || col > LENGTH) {
        set_hint("地图尺寸超限！");
        return;
    }

    // 设置新地图
    ui_state.map_data = alloc_2d_array(row, col);
    for (int i = 0; i < row; i++) {
        memcpy(ui_state.map_data[i], map[i], col * sizeof(int));
    }
    ui_state.map_row = row;
    ui_state.map_col = col;
}

// 设置选择项
void set_selection_options(char** options, int max_key) {
    ui_state.selection_opts = options;
    ui_state.max_opt_key = max_key - 1;
}

// 开始选择模式
void start_selection() {
    ui_state.selection_active = true;
    ui_state.selected = 0;
}

// 结束选择模式
void end_selection() {
    ui_state.selection_active = false;
}

// 获取选择索引
int get_selection_index() {
    char key = _getch();
    switch (key) {
        case 'w':
            if (ui_state.selected > 0) ui_state.selected--;
            return 1;
        case 's':
            if (ui_state.selected < ui_state.max_opt_key) ui_state.selected++;
            return 1;
        case '\n': case '\r':
            end_selection();
            return 0; // 结束选择
        default:
            return 1;
    }
}

// 读取输入
void get_input_name(char* buf, int len) {
    if (buf == NULL || len <= 0) return;
    memset(buf, 0, len);
    int i = 0;
    char ch;
    // 逐字符读取，过滤换行符
    while ((ch = getchar()) != '\n' && ch != EOF && i < len - 1) {
        buf[i++] = ch;
    }
    buf[i] = '\0';
}

// 获取按键方向
direction get_ch() {
    char input = _getch();
    char key = tolower(input);
    switch (key) {
        case 'w': return UP;
        case 's': return DOWN;
        case 'a': return LEFT;
        case 'd': return RIGHT;
        case 'q': return LEAVE;
        case 'i': return STILL;
        case 'z': return BACK;
        case 'y': return TOWARDS;
        default: return INVALID;
    }
}

// 设置提示信息
void set_hint(char* text_str) {
    if (text_str == NULL) {
        ui_state.hint[0] = '\0';
        return;
    }
    strncpy(ui_state.hint, text_str, sizeof(ui_state.hint) - 1);
    ui_state.hint[sizeof(ui_state.hint) - 1] = '\0';
}

// 绘制选择界面
void paint_choose() {
    int judge = 1;
    while (judge) {
        system("cls");
        // 绘制头部
        printf(" %s", ui_state.header);
        // 绘制信息列表
        if (ui_state.info_list != NULL) {
            char** list = ui_state.info_list;
            while (*list != NULL) {
                printf("%s\n", *list);
                list++;
            }
        }
        // 绘制选择项
        if (ui_state.selection_active) {
            for (int i = 0; i <= ui_state.max_opt_key; i++) {
                if (i == ui_state.selected) {
                    printf("> %s\n", ui_state.selection_opts[i]);
                } else {
                    printf("  %s\n", ui_state.selection_opts[i]);
                }
            }
        }
        // 绘制提示
        if (ui_state.hint[0] != '\0') {
            printf("\n%s\n", ui_state.hint);
        }
        // 处理选择输入
        if (ui_state.selection_active) judge = get_selection_index();
        fflush(stdout);
    }
}

// 绘制游戏界面
void paint_game() {
    system("cls");
    // 绘制头部
    printf("%s", ui_state.header);
    // 绘制信息列表
    if (ui_state.info_list != NULL) {
        char** list = ui_state.info_list;
        while (*list != NULL) {
            printf("%s\n", *list);
            list++;
        }
    }
    // 绘制地图
    if (ui_state.map_visible && ui_state.map_data != NULL && ui_state.map_row > 0 && ui_state.map_col > 0) {
        for (int i = 0; i < ui_state.map_row; i++) {
            for (int j = 0; j < ui_state.map_col; j++) {
                // 检查玩家坐标是否合法
                if (player != NULL && i == player->player_x && j == player->player_y &&
                    player->player_x < ui_state.map_row && player->player_y < ui_state.map_col) {
                    printf("Y"); // 玩家位置
                } else {
                    // 绘制地图元素
                    switch (ui_state.map_data[i][j]) {
                        case 0: printf(" "); break; // 空地
                        case 1: printf("W"); break; // 墙壁
                        case 2: printf("D"); break; // 陷阱
                        case 3: printf("T"); break; // 宝藏
                        default: printf("?"); break; // 未知
                    }
                }
            }
            printf("\n");
        }
    }
    // 绘制提示
    if (ui_state.hint[0] != '\0') printf("\n%s\n", ui_state.hint);
    fflush(stdout);
}