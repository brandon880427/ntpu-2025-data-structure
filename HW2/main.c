#ifdef _WIN32
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#endif
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#define MAX_TERMS 101
#define MAX_ROWS   100
#define MAX_COLS   100

/*======迷你版 Array ADT Abstract Data Type(1D)======*/
typedef struct 
{
    /* data */
    int row;   //列 總數
    int col;   //行 總數
    int value; //非零總數
} term;

/* ========== UI 工具 ========== */
static void hr(int width){
    for (int i =0; i<width; ++i) putchar('-');
    putchar('\n');
}

static void box_title(const char *title,int width){
    hr(width);
    int len = (int)strlen(title);
    int pad = (width - 2 - len);
    if(pad < 0) pad = 0;
    printf("| %s%*s|\n", title, pad, "");
    hr(width);
}

static void box_section(const char *title,int width){
    int len = (int)strlen(title);
    int left = (width - len)/2;
    if (left <0) left = 0;
    printf("\n");
    hr(width);
    printf("%*s%s\n", left, "", title);
    hr(width);
}

static void print_triples(const char *name, const term a[]) {
    int rows   = a[0].row;
    int cols   = a[0].col;
    int terms  = a[0].value;

    printf("%s[0] = {row=%d, col=%d, value=%d}  (rows, cols, nonzeros)\n",
           name, rows, cols, terms);
    printf(" idx |  row |  col |  value\n");
    hr(32);
    for (int i = 1; i <= terms; ++i) {
        printf(" %3d | %4d | %4d | %6d\n", i, a[i].row, a[i].col, a[i].value);
    }
}

static void print_dense_from_triples(const char *title, const term a[]){
    int R = a[0].row, C = a[0].col, V = a[0].value;
    int mat[MAX_ROWS][MAX_COLS]={0}; //矩陣本人

    for(int i = 1; i<=V; ++i){
        int r = a[i].row, c = a[i].col, v = a[i].value;
        if(r>=0 && r<R && c >= 0 && c<C) mat[r][c]=v; //若是有符合規則(r在R中且c在C中)那該value就會是該矩陣的r的valuee
    }

    box_section(title,60);
    printf("     ");
    for(int c= 0; c<C; ++c) printf("%6d",c);
    printf("\n");
    hr(60);
    for(int r= 0;r<R; ++r){
        printf("%4d |",r);
        for(int c = 0;c<C; ++c)printf("%6d", mat[r][c]);
        printf("\n");
    }
}

// 主要作業
term* fast_transpose(term a[], term b[]){
    // the transpose of a is placed in b
    int num_cols = a[0].col; //A的欄數
    int num_rows = a[0].row;  //A的列數
    int num_terms = a[0].value; //非零元素

    b[0].row = num_cols;
    b[0].col = num_rows;
    b[0].value = num_terms;
    
    if(num_terms == 0) return b;

    int row_terms[MAX_TERMS] = {0};
    int starting_pos[MAX_TERMS] = {0};

    for (int i = 1; i <= num_terms; i++) {
        row_terms[a[i].col]++;          // 注意：以 column(有值) 統計
    }

    starting_pos[0] = 1;
    for(int c =1; c<num_cols; c++){
        starting_pos[c] = starting_pos[c-1] + row_terms[c-1];
    }

    for(int i = 1; i<=num_terms;i++){
        int col = a[i].col;
        int j = starting_pos[col]++;
        b[j].row = a[i].col;
        b[j].col = a[i].row;
        b[j].value = a[i].value;
    }
    return b;
}

static void storesum(term d[], int *totald,int row,int col,int *sum){
    if(*sum != 0){
        if(*totald >= MAX_TERMS-1){
            fprintf(stderr,"Numbers of terms in product exceed %d\n", MAX_TERMS);
            exit(1);
        }
        d[++(*totald)].row = row;
        d[*totald].col = col;
        d[*totald].value = *sum;
        *sum = 0;
    }
}

/* 比較用的小function:回傳 -1/0/1 */
static inline int icmp(int a, int b){
        return(a<b)?-1:(a>b)?1:0;
}

// 稀疏矩陣乘法
static void sparse_mmult (term a[], term b[],term d[]){
    int rowsA = a[0].row, colsA=a[0].col, totalA=a[0].value;
    int rowsB = b[0].row, colsB=b[0].col, totalB=b[0].value;

    if(colsA != rowsB){
        fprintf(stderr,"Incompatible matrices:(%dx%d) x (%dx%d)\n",
                rowsA, colsA,rowsB,colsB);
        exit(1);
    }

    //d的表投
    d[0].row = rowsA;
    d[0].col = colsB;
    d[0].value = 0;

    //先將b矩陣轉置成b^t，讓[row*col]變成[row*row]在合併
    term BT[MAX_TERMS]; memset(BT,0,sizeof(BT));
    fast_transpose(b,BT);

    //設定邊界
    term Aext[MAX_TERMS]; memcpy(Aext, a, sizeof(term)*(totalA+1));
    term BText[MAX_TERMS]; memcpy(BText,BT,sizeof(term)*(totalB+1));                   //
    Aext[totalA+1].row = rowsA; //A的邊界
    BText[totalB+1].row = colsB; //B^t的邊界
    BText[totalB+1].col = 0;

    int totalD = 0;
    int row_begin = 1;
    int row = (totalA>0)? Aext[1].row :0;
    int sum = 0;

    for(int i=1; i<totalA;){
        int column = (totalB>0)?BText[1].row:0;
        for(int j=1;j<=totalB+1;){
            if(Aext[i].row != row){
                storesum(d, &totalD,row,column,&sum);
                i = row_begin;       
                for(; BText[j].row == column;j++);
                column = BText[j].row;
            }
            // BT 換列 (= B 換藍) -> 也把sum存進D
            else if(BText[j].row != column){
                storesum(d, &totalD, row, column, &sum);
                i = row_begin;     //回到該列起點
                column = BText[j].row;  //換下一欄
            }
            else{
                //同一列同一欄，合併a[i].col 與 BT[j].col
                switch( icmp(Aext[i].col, BText[j].col)){
                    case -1: i++;       break;
                    case  0: sum += Aext[i++].value * BText[j++].value; break;
                    case  1: j++;       break;
                }
            }
        }
        for(; Aext[i].row == row; i++);
        row_begin = i;
        row = Aext[i].row;
    }
    
    d[0].value = totalD;
}

int main(void){
    const int width = 72;
    box_title("Sparse Matrix UI • triples + transpose (simple & fast)",width);
    term a[MAX_TERMS] = {
        {3,3,4},
        {1,0, 2},
        {0,1, 5},
        {0,2,-1},
        {1,2, 3},
    };
    term b[MAX_TERMS] = {0};
    term *bt = fast_transpose(a, b);  // bt 就是 b 
    term d[MAX_TERMS]; memset(d,0,sizeof(d));
    
   
     /* 列印原三元組 */
    box_section("A matrix", width);
    print_triples("a", a);

    fast_transpose(a,b);
    box_section("B = A^T", width);
    print_triples("b", b);
    print_dense_from_triples("A martix", a);
    print_dense_from_triples(" B = A^t (fast)",b);

    /*  加分題  */
    sparse_mmult(a, b, d);
    printf("=== Product D = A * B (triples) ===\n");
    print_triples("d",d);
     print_dense_from_triples("Dense A", a);
    print_dense_from_triples("Dense B (Identity)", b);
    print_dense_from_triples("Dense D = A*B", d);   // 應該與 A 相同
    return 0 ;
}