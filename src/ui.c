#include "data.h"

// ========== 实时模式 ==========
void run_realtime() {
    set_header("小黄的奇妙探险<实时模式>\n");
    static char temp_hint[2][128];
    ui_state.game_running = true;

    // 初始化历史节点
    add_history_node(maze->initial_x, maze->initial_y, ' ', 0);
    set_hint("使用WASD移动，I原地不动，Z撤销，Y恢复，Q退出游戏");

    while (ui_state.game_running) {
        // 更新信息栏
        snprintf(temp_hint[0], sizeof(temp_hint[0])-1, "已收集的宝箱数：%d", player->treasure);
        snprintf(temp_hint[1], sizeof(temp_hint[1])-1, "剩余体力值：%d", player->energy);
        char* info_lists[] = {temp_hint[0], temp_hint[1], NULL};
        set_info_list(info_lists);

        // 刷新地图
        set_map_visible();
        set_map_data(maze->map, maze->row_max, maze->col_max);

        // 绘制界面 + 处理输入
        paint_game();
        handle_input();
        save_progress(); // 自动保存进度
    }

    paint_game();
    fflush(stdout);
}

// ========== 编程模式 ==========
void run_program() {
    set_header("小黄的奇妙探险<编程模式>\n");
    static char temp_hint[2][128];
    ui_state.game_running = true;

    while (ui_state.game_running) {
        // 更新信息栏
        snprintf(temp_hint[0], sizeof(temp_hint[0])-1, "已收集的宝箱数：%d", player->treasure);
        snprintf(temp_hint[1], sizeof(temp_hint[1])-1, "剩余体力值：%d", player->energy);
        char* info_lists[] = {temp_hint[0], temp_hint[1], NULL};
        set_info_list(info_lists);

        // 绘制界面
        set_hint("输入WASDI组合指令串（如WASD），回车执行；指令串中有Q，则退出游戏");
        set_map_visible();
        set_map_data(maze->map, maze->row_max, maze->col_max);
        paint_game();

        // 读取指令串
        char cmd_str[MAX_STEPS] = {0};
        get_input_name(cmd_str, sizeof(cmd_str));

        // 空指令检查
        if (strlen(cmd_str) == 0) {
            set_hint("指令串为空，请重新输入！");
            paint_game();
            continue;
        }

        // 逐字符执行指令（修复：无效指令不终止游戏）
        for (int i = 0; i < strlen(cmd_str); i++) {
            if (!ui_state.game_running) break; // 游戏结束则退出
            char ch = toupper(cmd_str[i]);
            check_char(ch);
            paint_game(); // 每步绘制界面
        }

        save_progress(); // 执行完指令后保存进度
    }

    paint_game();
    fflush(stdout);
}

// ========== 实时模式输入处理 ==========
void handle_input() {
    char dir_char = '\0';
    direction dir = get_ch();
    switch (dir) {
        case UP:     dir_char = 'U'; move_player(dir, dir_char); break;
        case DOWN:   dir_char = 'D'; move_player(dir, dir_char); break;
        case LEFT:   dir_char = 'L'; move_player(dir, dir_char); break;
        case RIGHT:  dir_char = 'R'; move_player(dir, dir_char); break;
        case STILL:  dir_char = 'I'; move_player(dir, dir_char); break;
        case BACK:    undo_move(); break;
        case TOWARDS: redo_move(); break;
        case LEAVE:  
            ui_state.game_running = false;
            strcpy(player->end_reason, "结束原因：玩家主动退出游戏");
            break;
        case INVALID: 
            set_hint("无效操作（仅支持W/A/S/D/I/Z/Y/Q）");
            paint_game();
            break;
    }
}

// ========== 编程模式指令检查 ==========
void check_char(char ch) {
    direction dir = INVALID;
    char dir_char = '\0';
    switch (ch) {
        case 'W': dir = UP; dir_char = 'U'; break;
        case 'A': dir = LEFT; dir_char = 'L'; break;
        case 'S': dir = DOWN; dir_char = 'D'; break;
        case 'D': dir = RIGHT; dir_char = 'R'; break;
        case 'I': dir = STILL; dir_char = 'I'; break;
        case 'Q': 
            ui_state.game_running = false;
            strcpy(player->end_reason, "结束原因：玩家主动退出游戏");
            return; // 直接返回，不执行后续
        default:
            set_hint("无效指令（仅支持W/A/S/D/I/Q）");
            return;
    }

    // 执行有效移动
    if (dir != INVALID) {
        move_player(dir, dir_char);
    }
}