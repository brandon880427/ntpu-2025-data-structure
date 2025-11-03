#include <stdio.h>
#include <stdlib.h>
// #include <windows.h>
#include <time.h>
#include <string.h>

#define TRUE 1
#define FALSE 0
#define PCT_ZERO 75  // 例如 70 表示 70% 產生 0（可自行調）

int row = 3;
int column = 5;

// static int maze_demo[3][5] = {
//      {0,1,1,1,1},   // 外框牆
//      {1,0,0,0,1},   // 可走路徑
//      {1,1,1,1,0}    // 外框牆
// };

/* 建立元素 */
typedef struct{
    short int vert;
    short int horiz;
} offsets;
/*         (0)N(-1,0)
                  ↑
      (7)NW(-1,-1)   (1)NE(-1,1)
            ↖           ↗
   (6)W(0,-1) ←   •   → (2)E(0,1)
            ↙           ↘
      (5)SW(1,-1)    (3)SE(1,1)
                  ↓
             (4)S(1,0) */

/* 方向0到7 = N,NE,E,SE,S,SW,W,NW */
static offsets move8[8]={
    {-1,0}, // N (0)
    {-1,1}, // NE (1)
    {0,1}, // E (2)
    {1,1}, // SE (3)
    {1,0}, //S (4)
    {1,-1}, //SW(5)
    {0,-1}, //W (6)
    {-1,-1} //NW(7)
};

/* 目標位置與方向 */
typedef struct {short row,col,dir;} Element;

#define MAX_STACK_SIZE 10000
/* 實行目標放像陣列用stack實作 */
static Element stack_[MAX_STACK_SIZE];
/* 操作stack的peak點 */
static int top_ = -1;

/* -----設定:逐步播放(按Enter)或自動播放(把下面的AUTO_STEP改1)----- */
#define AUTO_STEP 0 
/* ------------------------------------------------------------- */

/* 暫停步驟 */
void wait_next_step(const char* why){
    #if AUTO_STEP 
    (void)why;
    #else 
    printf("[下一步] %s (按下 Enter 繼續)",why);
    int c;
    while((c = getchar()) !='\n' && c !=EOF){}
    #endif
}

/* stack function */
static void push(Element e){
    if(top_ >= MAX_STACK_SIZE-1){
        fprintf(stderr,"stack overflow\n");
        exit(1);
    }
    stack_[++top_] = e;
    printf("[PUSH] (%d,%d) next_dir=%d | top=%d\n", e.row, e.col, e.dir, top_);
}

Element pop(void){
    if(top_<0){
        fprintf(stderr,"stack underflow\n");
        exit(1);
    }
    Element e =stack_[top_--];
     printf("[POP]  (%d,%d) start_dir=%d | top=%d\n", e.row, e.col, e.dir, top_);
     return e;
}

/* 列印stack */
void print_stack(void){
    printf("[STACK] size=%d",top_+1);
    for(int i=0;i<=top_;++i){
        printf("(%d,%d|d=%d)%s",stack_[i].row,stack_[i].col,stack_[i].dir,(i==top_?"":"->"));
    }
    printf("\n");
}

/* 列印迷宮：#牆  ·未走  .走過  X目前  S起點  E出口  *完成路徑 found=是否找到出口 1找到0沒有*/
void print_grid(int M, int N, int maze[M][N],int mark[M][N],
                int cur_r, int cur_c, int exit_r, int exit_c, int found)
{
    /* 符號： 牆=#  未走=·  走過=.  當前=X  起點=S  出口=E  結果路徑=* */
    /* 如果已找到，堆疊中的位置都畫成 * */
    int on_path[M][N];
    for(int r=0;r<M;++r){
        for(int c=0;c<N;++c){
            on_path[r][c]=0;
        }
    }
    if (found){
        for(int i=0;i<=top_;++i){
            on_path[stack_[i].row][stack_[i].col] = 1;
        }
        if(cur_r>=0 && cur_r<M && cur_c>=0 && cur_c<N){
            on_path[cur_r][cur_c] =1;
        }
    }

    puts("\n    迷宮狀態：");
    for(int r=0;r<M;++r){
        printf("    ");
        for(int c=0;c<N;++c){
            char ch='?';
            if (maze[r][c]==1) ch = '#';                 /* 牆 */
            else {
                /* ===== 顯示規則（外圈不必是牆；起點固定 (0,0)，出口固定 (M-1,N-1)） ===== */
                if (r==0 && c==0) ch = 'S';              /* 起點：左上 (0,0) */
                else if (r==exit_r && c==exit_c) ch='E'; /* 出口：右下 (M-1,N-1) */
                else if (r == cur_r && c == cur_c) ch = 'X'; /* 目前位置 */
                else if (found && on_path[r][c]) ch='*'; /* 最終路徑 */
                else if (mark[r][c]) ch='.';             /* 走過（已標記） */
                else ch = 'n';                           /* 未走（用中點，避免和走過混淆） */
            }
            printf("%c ", ch);
        }
        puts("");
    }
    puts("    備註：#=牆  n=未走  .=走過  X=目前  S=起點  E=出口  *=完成路徑");
}

void generate_maze(int M, int N, int maze[M][N]) {
    srand(time(NULL)); // 以時間當亂數種子
    for (int r = 0; r < M; r++) {
        for (int c = 0; c < N; c++) {
            // 外框設定為牆，中間隨機 0/1
            if (r == 0 || r == M - 1 || c == 0 || c == N - 1)
                maze[r][c] = 1;
            else
               // 以 PCT_ZERO% 的機率產生 0，否則 1
                maze[r][c] = (rand() % 100 < PCT_ZERO) ? 0 : 1;
        }
    }

    // 起點、終點保證可走
    maze[0][0] = 0;
    maze[M-1][N-1] = 0;
}
/* 主程式 */
//* 主流程：邊走邊畫 */
void solve_and_show(int M, int N,int maze[M][N]){
    top_ = -1;                      // ★ 重置堆疊
    const int START_ROW=0, START_COL=0;
    const int EXIT_ROW=M-1, EXIT_COL=N-1; /* 右下內框為出口 */

    int mark[M][N]; /* 標記走過 */
    memset(mark, 0, sizeof(mark));      // ★ 一次清零
    for(int r=0;r<M;++r) for(int c=0;c<N;++c) mark[r][c]=0;

    /* 起終點有效性檢查(正常用不到) */
    if(maze[START_ROW][START_COL] == 1){
        puts("起點(0,0)是牆，無法開始。請把 maze_demo[0][0] 改成 0。");
        return;
    }
    if (maze[EXIT_ROW][EXIT_COL] == 1) {
        puts("終點(M-1,N-1)是牆，無法到達。請把右下角改成 0。");
        return;
    };

    int found=FALSE;
    int row=START_ROW, col=START_COL, dir=0;
    mark[row][col]=1;
    push((Element){row,col,dir});

    print_grid(M, N,maze, mark, row, col, EXIT_ROW, EXIT_COL, FALSE);
    wait_next_step("初始化完成");

    while (top_>-1 && !found){
        Element cur = pop();
        row=cur.row; col=cur.col; dir=cur.dir;

        /* 從 dir 試到 7；每當移動到新格或回溯時都畫圖 */
        while (dir<8 && !found){
            int nr = row + move8[dir].vert;
            int nc = col + move8[dir].horiz;
            /* 邊界檢查（不依賴外框牆） */
            if (nr < 0 || nr >= M || nc < 0 || nc >= N) { dir++; continue; }

            printf("\n嘗試從 (%d,%d) 方向 %d → (%d,%d)\n", row,col,dir,nr,nc);
            print_grid(M, N,maze, mark, row, col, EXIT_ROW, EXIT_COL, FALSE);
            wait_next_step("嘗試此方向");

            if (nr==EXIT_ROW && nc==EXIT_COL && maze[nr][nc]==0){
                /* 抵達出口：把當前格推回，並顯示完成 */
                push((Element){row,col,(short)(dir+1)});
                row=nr; col=nc; found=TRUE;
                print_grid( M, N,maze ,mark, row, col, EXIT_ROW, EXIT_COL, TRUE);
                puts("\n✅ 找到出口！");
                break;
            }
            printf("  debug: maze[%d][%d]=%d, mark=%d\n", nr, nc, maze[nr][nc], mark[nr][nc]);
            if (maze[nr][nc]==0 && !mark[nr][nc]){
                /* 合法可走：存回目前格（下次從 dir+1 繼續），移動 */
                push((Element){row,col,(short)(dir+1)});
                mark[nr][nc]=1;
                row=nr; col=nc; dir=0;

                print_grid(M, N,maze, mark, row, col, EXIT_ROW, EXIT_COL, FALSE);
                wait_next_step("成功移動到新格子");
            } else {
                /* 牆或已走過，換下一方向 */
                printf("  debug: blocked (wall/visited). dir++\n");
                dir++;
            }
        }

        if (!found && dir>=8){
            /* 這格八方向都不通，顯示回溯（下一圈會 pop 回上一格） */
            print_grid(M, N,maze, mark, row, col, EXIT_ROW, EXIT_COL, FALSE);
            wait_next_step("此格走不通，回溯");
        }
    }

    if (found){
        /* 最終把堆疊上的路徑展成 * 再畫一次 */
        print_grid(M, N,maze, mark, row, col, EXIT_ROW, EXIT_COL, TRUE);
    } else {
        puts("\n❌ 無路可達出口。");
        print_grid( M, N,maze,mark, START_ROW, START_COL, EXIT_ROW, EXIT_COL, FALSE);
    }
}
int main(void){
    int M, N;
    printf("請輸入迷宮大小 M N（建議 >= 3 且 <= 100）：");
    if(scanf("%d %d", &M, &N) != 2|| M<3 || N<3 || M>=100 || N>=100){
        puts("尺寸不合法，請重新執行並輸入合法的M、N");
        return 1;
    }
    // SetConsoleOutputCP(65001); // 設定終端機輸出為 UTF-8
    // SetConsoleCP(65001);       // 設定輸入編碼（可選）
    // int M = (int)(sizeof(maze_demo)/sizeof(maze_demo[0]));
    // int N = (int)(sizeof(maze_demo[0])/sizeof(maze_demo[0][0]));
    int maze_demo[M][N];
    printf("%p\n", maze_demo);
    generate_maze(M, N, maze_demo);
    solve_and_show(M, N,maze_demo);
    return 0;
}