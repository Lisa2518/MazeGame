#include "data.h"

// ========== 主函数 ==========
int main() {
    // 检查上次游戏是否异常退出
    if (check_former_game_state()) {
        if (check_if_load_former_break()) {
            // 加载进度回到游戏
            int level = check_save_map_num();
            if (level == 0) {
                printf("加载失败，按任意键返回主菜单...");
                _getch();
            } else {
                maze->map_num = level;
                get_map(level, maze);
                init_game();
                load_progress();
                system("cls");
                printf("加载成功，按任意键继续...");
                _getch();
                goto start; // 跳转到模式选择
            }
        } else {
            // 丢弃数据
            clear_progress();
            system("cls");
            printf("已丢弃数据，按任意键继续...");
            _getch();
        }
    }

    // 主循环
    while (1) {
        int level = choose_level();
        if (level == 4) {
            // 查看排行榜
            paint_rank();
            continue;
        }
        if (level == 5) {
            // 退出游戏
            printf("退出游戏！\n");
            break;
        }

        // 加载选中关卡
        maze->map_num = level;
        if (get_map(level, maze) != 0) {
            printf("地图加载失败，按任意键返回...");
            _getch();
            continue;
        }
        init_game();

        // 检查是否加载进度（仅当前关卡有存档时）
        if (check_save_map_num() == level) {
            if (check_if_load()) {
                // 加载进度
                if (!load_progress()) {
                    init_game();
                    printf("加载失败，将重新开始游戏，按任意键继续...");
                    _getch();
                } else {
                    printf("加载成功，按任意键继续...");
                    _getch();
                }
            } else {
                // 新游戏，清空存档
                init_game();
                clear_progress();
                printf("开始新游戏，按任意键继续...");
                _getch();
            }
        } else {
            // 新关卡，初始化游戏
            init_game();
            printf("开始新游戏，按任意键继续...");
            _getch();
        }

start: // 模式选择入口
        ui_state.curr_map_num = level;
        ui_state.map_data = maze->map;
        ui_state.map_row = maze->row_max;
        ui_state.map_col = maze->col_max;
        ui_state.map_visible = true;

        // 选择游戏模式
        int mode = choose_mode();
        if (mode == 2) {
            // 返回主菜单
            printf("按任意键返回主菜单...");
            _getch();
            continue;
        }

        // 运行对应模式
        player->mode = mode;
        printf("按任意键开始游戏...");
        _getch();
        if (mode == 1) {
            run_program(); // 编程模式
        } else {
            run_realtime(); // 实时模式
        }

        // 结束界面
        end_page();

        // 释放本轮内存
        if (player != NULL) {
            memset(player, 0, sizeof(player_info));
        }
        if (maze != NULL) {
            if (maze->map != NULL) {
                for (int i = 0; i < maze->row_max; i++) free(maze->map[i]);
                free(maze->map);
            }
            free(maze);
            maze = NULL;
        }
        free_history();
    }

    // 最终释放内存
    if (player != NULL) free(player);
    if (maze != NULL) {
        if (maze->map != NULL) {
            for (int i = 0; i < maze->row_max; i++) free(maze->map[i]);
            free(maze->map);
        }
        free(maze);
    }
    free_history();

    return 0;
}

// ========== 检查是否加载进度 ==========
int check_if_load() {
    init_ui();
    set_header("是否恢复上次的进度?\n\n");
    char save_time[64];
    strcpy(save_time, check_save_time());
    int treasure = check_treasure();
    char temp_hint[2][128];
    sprintf(temp_hint[0], "上次游玩的时间：%s", save_time);
    sprintf(temp_hint[1], "寻得的宝藏数：%d", treasure);
    char* redo_lists[] = {temp_hint[0], temp_hint[1], NULL};
    set_info_list(redo_lists);

    char* main_opts[] = {"是", "否", NULL};
    set_selection_options(main_opts, 2);
    set_hint("\n按<Enter>选择");
    start_selection();

    paint_choose();
    return (ui_state.selected + 1) % 2; // 0=新游戏，1=加载进度
}

// ========== 检查上次游戏是否异常退出 ==========
int check_if_load_former_break() {
    init_ui();
    set_header("游戏上次未正常退出，我们恢复了你的游戏数据，请选择：\n\n");
    char* main_opts[] = {"回到游戏", "丢弃数据", NULL};
    set_selection_options(main_opts, 2);
    set_hint("\n按<Enter>选择");
    start_selection();
    paint_choose();
    return (ui_state.selected + 1) % 2; // 0=回到游戏，1=丢弃数据
}

// ========== 选择关卡 ==========
int choose_level() {
    init_ui();
    set_header("小黄的奇妙探险！\n");
    int save_map_num = check_save_map_num();
    char temp_opts[3][128];
    // 生成关卡选项（标记上次关卡）
    for (int i = 0; i < 3; i++) {
        if (save_map_num == i + 1) {
            sprintf(temp_opts[i], "开始<%s>(上次)", 
                    (i == 0) ? "平凡之路" : (i == 1) ? "康庄大道" : "魔王之旅");
        } else {
            sprintf(temp_opts[i], "开始<%s>", 
                    (i == 0) ? "平凡之路" : (i == 1) ? "康庄大道" : "魔王之旅");
        }
    }
    char* level_opts[] = {temp_opts[0], temp_opts[1], temp_opts[2], "排行榜", "退出", NULL};
    set_selection_options(level_opts, 5);
    start_selection();
    paint_choose();
    return ui_state.selected + 1; // 1-3=关卡，4=排行榜，5=退出
}

// ========== 选择模式 ==========
int choose_mode() {
    init_ui();
    set_header("选择游戏模式\n");
    char* mode_opts[] = {"实时模式", "编程模式", "返回主菜单", NULL};
    set_selection_options(mode_opts, 3);
    start_selection();
    paint_choose();
    return ui_state.selected; // 0=实时，1=编程，2=返回
}

// ========== 结束界面 ==========
void end_page() {
    init_ui();
    set_header(player->end_reason);
    char temp_hint[3][128];
    player->remember[player->steps] = '\0';
    sprintf(temp_hint[0], "\n行动路径：%s", player->remember);
    sprintf(temp_hint[1], "找到的宝箱数量：%d", player->treasure);
    sprintf(temp_hint[2], "剩余体力值：%d/%d", player->energy, MAX_ENERGY);
    char* end_lists[] = {temp_hint[0], temp_hint[1], temp_hint[2], NULL};
    set_info_list(end_lists);
    ui_state.game_running = false;

    // 胜利处理
    if (strcmp(player->end_reason, "恭喜你，小黄找到了所有宝藏！") == 0) {
        set_hint("\n输入你的名字：");
        paint_game();
        char name[50];
        get_input_name(name, sizeof(name));
        save_rank(name, player->energy, maze->map_num);
        clear_progress(); // 胜利后清空存档
        printf("\n感谢游玩，%s！按任意键退出。", name);
        _getch();
    } else if (strcmp(player->end_reason,"体力值耗尽！") == 0){
        clear_progress();
        set_hint("\n按任意键返回主菜单。");
        paint_game();
        _getch();
        
    } else {
        // 失败/退出处理
        set_hint("\n按任意键返回主菜单。");
        paint_game();
        save_progress(); // 保存进度
        _getch();
    }
}
