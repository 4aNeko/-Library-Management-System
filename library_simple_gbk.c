/* ============================================================
 *  图书信息管理系统（GBK 编码）
 *
 *  功能：添加、修改、删除、排序、查找、统计、文件读写、登录验证
 *
 *  编译：
 *    Dev-C++   打开本文件，按 F11 编译运行
 *    命令行     gcc library_simple.c -o library_simple
 *
 *  本文件是 GBK 编码，直接用 Dev-C++ 打开，中文不乱码。
 *
 *  数据文件：
 *    books.txt   每行一本书：ISBN|书名|作者|分类|价格|数量
 *    users.txt   每行一个账号：用户名|密码
 * ============================================================ */
#define _CRT_SECURE_NO_WARNINGS //注意，由于是用vs首次开发的，如果成员用dev或者演示时用dev，注释掉本行
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define MAX_BOOKS 100
#define MAX_USERS 10
#define BOOK_FILE "books.txt"
#define USER_FILE "users.txt"

/* ============================================================
 *  一、数据结构
 * ============================================================ */

/* 一本书 */
typedef struct {
    char  isbn[20];       /* ISBN 号，唯一标识 */
    char  name[40];       /* 书名 */
    char  author[30];     /* 作者 */
    char  category[20];   /* 分类 */
    float price;          /* 价格 */
    int   count;          /* 馆藏数量 */
} Book;

Book books[MAX_BOOKS];    /* 所有书都存在这个数组里 */
int  bookCount = 0;       /* 当前有几本书 */

/* 账号 */
char userNames[MAX_USERS][20];
char userPwds[MAX_USERS][20];
int  userCount = 0;

char currentUser[20] = "";  /* 当前登录的用户名 */

/* ============================================================
 *  二、通用小工具
 * ============================================================ */

/* 从键盘读一行，去掉末尾的换行符*/
void readLine(char *buf, int size)
{
    int len;

    if (fgets(buf, size, stdin) == NULL) {
        buf[0] = '\0';
        return;
    }

    len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    }
}

/* 把 src 复制到 dst，超长自动截断，保证有 '\0' 结尾 */
void copyStr(char *dst, int size, const char *src)
{
    int len = (int)strlen(src);

    if (len > size - 1) len = size - 1;   /* 太长就截断 */
    memcpy(dst, src, (size_t)len);
    dst[len] = '\0';
}

/* 按显示宽度输出一格，左对齐，超宽截断 */
void printCell(const char *s, int width)
{
    int w = 0;
    int bytes;
    int cols;

    while (*s != '\0') {
        if ((unsigned char)*s >= 0x80) {
            bytes = 2;          /* GBK 中文 2 字节 */
            cols  = 2;          /* 屏幕上占 2 列 */
        } else {
            bytes = 1;
            cols  = 1;
        }

        if (w + cols > width) break;    /* 放不下了，截断 */
        if ((int)strlen(s) < bytes) break;   /* 防止截断在半个中文上 */

        fwrite(s, 1, (size_t)bytes, stdout);
        w += cols;
        s += bytes;
    }

    while (w < width) {                 /* 补空格到指定宽度 */
        putchar(' ');
        w++;
    }
}

/* 按 ISBN 找这本书在数组里的下标，找不到返回 -1 */
int findBook(const char *isbn)
{
    int i;

    for (i = 0; i < bookCount; i++) {
        if (strcmp(books[i].isbn, isbn) == 0) return i;
    }
    return -1;
}

/* 程序结束时暂停一下。
 * 不然Dev-C++ 里点运行，程序一结束窗口就立刻关闭，
 * 来不及看输出，所以 Windows 下停住等按键。 */
void pauseBeforeExit(void)
{
#ifdef _WIN32
    printf("\n按任意键退出...");
    system("pause > nul");
#endif
}

/* ============================================================
 *  三、文件读写
 * ============================================================ */

/* 启动时从 books.txt 读入所有图书 */
void loadBooks(void)
{
    FILE *fp;
    char line[200];
    int  len;
    int  n;
    Book b;

    fp = fopen(BOOK_FILE, "r");
    bookCount = 0;
    if (fp == NULL) return;      /* 文件不存在 = 第一次运行，空库，不是错误 */

    while (fgets(line, sizeof line, fp) != NULL) {
        if (bookCount >= MAX_BOOKS) break;      /* 数组装不下了 */

        len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';
        if (line[0] == '\0') continue;          /* 空行跳过 */

        /* %19[^|] 的意思是：最多读 19 个字符，遇到 | 就停
         * 数字 19 必须比数组大小 20 小 1，留给结尾的 '\0' */
        n = sscanf(line, "%19[^|]|%39[^|]|%29[^|]|%19[^|]|%f|%d",
                   b.isbn, b.name, b.author, b.category,
                   &b.price, &b.count);
        if (n != 6) continue;       /* 字段不齐，这一行格式不对，跳过 */

        books[bookCount] = b;
        bookCount++;
    }
    fclose(fp);
}

/* 把内存里所有图书写回 books.txt（整体覆盖） */
void saveBooks(void)
{
    FILE *fp;
    int i;

    fp = fopen(BOOK_FILE, "w");     /* "w" = 先清空再写 */
    if (fp == NULL) {
        printf("  无法写入 %s\n", BOOK_FILE);
        return;
    }

    for (i = 0; i < bookCount; i++) {
        fprintf(fp, "%s|%s|%s|%s|%.2f|%d\n",
                books[i].isbn, books[i].name, books[i].author,
                books[i].category, books[i].price, books[i].count);
    }
    fclose(fp);
}

/* 从 users.txt 读入账号 */
void loadUsers(void)
{
    FILE *fp;
    char line[100];
    int  len;

    fp = fopen(USER_FILE, "r");
    userCount = 0;
    if (fp == NULL) return;

    while (fgets(line, sizeof line, fp) != NULL) {
        if (userCount >= MAX_USERS) break;

        len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';
        if (line[0] == '\0') continue;

        if (sscanf(line, "%19[^|]|%19[^|]",
                   userNames[userCount], userPwds[userCount]) == 2) {
            userCount++;
        }
    }
    fclose(fp);
}

/* 把账号写回 users.txt */
void saveUsers(void)
{
    FILE *fp;
    int i;

    fp = fopen(USER_FILE, "w");
    if (fp == NULL) return;

    for (i = 0; i < userCount; i++) {
        fprintf(fp, "%s|%s\n", userNames[i], userPwds[i]);
    }
    fclose(fp);
}

/* ============================================================
 *  四、登录验证
 * ============================================================ */

/* 登录成功返回 1，三次都失败返回 0 */
int login(void)
{
    char name[20];
    char pwd[20];
    int  chance = 3;
    int  i;

    while (chance > 0) {
        printf("用户名：");
        readLine(name, sizeof name);
        printf("密  码：");
        readLine(pwd, sizeof pwd);

        /* 在所有账号里找一遍 */
        for (i = 0; i < userCount; i++) {
            if (strcmp(userNames[i], name) == 0 &&
                strcmp(userPwds[i], pwd) == 0) {
                copyStr(currentUser, sizeof currentUser, name);
                return 1;
            }
        }

        chance--;
        if (chance > 0) {
            printf("用户名或密码错误，还剩 %d 次机会\n\n", chance);
        }
    }
    return 0;
}

/* ============================================================
 *  五、显示相关
 * ============================================================ */

/* 打印表格的抬头和横线 */
void printHeader(void)
{
    int i;

    printf("\n");
    printCell("ISBN", 20);  putchar(' ');
    printCell("书名", 24);  putchar(' ');
    printCell("作者", 18);  putchar(' ');
    printCell("分类", 10);  putchar(' ');
    printCell("价格", 8);   putchar(' ');
    printCell("数量", 6);
    printf("\n");
    for (i = 0; i < 91; i++) putchar('-');
    printf("\n");
}

/* 打印第 i 本书的一行 */
void printBook(int i)
{
    char buf[20];

    printCell(books[i].isbn, 20);     putchar(' ');
    printCell(books[i].name, 24);     putchar(' ');
    printCell(books[i].author, 18);   putchar(' ');
    printCell(books[i].category, 10); putchar(' ');

    sprintf(buf, "%.2f", books[i].price);
    printCell(buf, 8);                putchar(' ');

    sprintf(buf, "%d", books[i].count);
    printCell(buf, 6);

    printf("\n");
}

/* 显示全部图书。reverse=0 正序，reverse=1 倒序 */
void showAll(int reverse)
{
    int k;
    int i;

    if (bookCount == 0) {
        printf("书库为空\n");
        return;
    }

    printHeader();
    for (k = 0; k < bookCount; k++) {
        i = reverse ? (bookCount - 1 - k) : k;
        printBook(i);
    }
    printf("共 %d 种图书\n", bookCount);
}

/* ============================================================
 *  六、基本功能
 * ============================================================ */


/* ============================================================
 *  七、主程序
 * ============================================================ */

int main(void)
{
    char tmp[20];

    /* 1. 加载账号；一个都没有就建一个默认的 */
    loadUsers();
    if (userCount == 0) {
        copyStr(userNames[0], sizeof userNames[0], "admin");
        copyStr(userPwds[0],  sizeof userPwds[0],  "123456");
        userCount = 1;
        saveUsers();
    }

    /* 2. 登录 */
    printf("===== 图书信息管理系统 =====\n\n");
    if (!login()) {
        printf("登录失败，程序退出\n");
        pauseBeforeExit();
        return 0;
    }
    printf("\n登录成功，欢迎 %s\n", currentUser);

    /* 3. 加载图书数据 */
    loadBooks();
     /* 4. 主循环 */
    while (1) {
        printf("\n===== 主菜单 =====\n");
        printf("1. 添加图书\n");
        printf("2. 显示全部\n");
        printf("3. 修改图书\n");
        printf("4. 删除图书\n");
        printf("5. 查找图书\n");
        printf("6. 排序\n");
        printf("7. 统计信息\n");
        printf("0. 退出\n");
        printf("请选择：");
        readLine(tmp, sizeof tmp);

        switch (atoi(tmp)) {
            case 1: addBook();    break;
            case 2: showAll(0);   break;
            case 3: modifyBook(); break;
            case 4: deleteBook(); break;
            case 5: searchBook(); break;
            case 6: sortBook();   break;
            case 7: statistics(); break;
            case 0:
                saveBooks();
                printf("数据已保存，再见\n");
                pauseBeforeExit();
                return 0;
            default:
                printf("选择无效，请输入 0-7\n");
        }
    }
    
    return 0;
}
