/* ============================================================
 *  图书信息管理系统
 *
 *  功能：添加、修改、删除、排序、查找、统计、文件读写、登录验证
 *
 *  数据文件：
 *    books.txt   每行一本书：ISBN|书名|作者|分类|价格|数量
 *    users.txt   每行一个账号：用户名|密码
 * ============================================================ */
#define _CRT_SECURE_NO_WARNINGS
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
    char  isbn[20];       /* ISBN(国际标准书号)，唯一标识 */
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
 *  二、工具开发
 * ============================================================ */

/* 从键盘读一行，去掉末尾的换行符*/
void readLine(char *buf, int size)
{
    int len;

    if (fgets(buf, size, stdin) == NULL) {/*输入为空的情况*/
        buf[0] = '\0';
        return;
    }

    len = (int)strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        /* 输入太长，缓冲区没读到换行，把剩下的字符处理掉
         * 否则残留内容会被下一次输入直接读走 */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) { }
    }
}

/* 把 src 的内存复制到 dst，如果输入过长自动截断，保证有 '\0' 结尾 */
void copyStr(char *dst, int size, const char *src)
{
    int len = (int)strlen(src);
    if (len > size - 1) len = size - 1;   /* 太长就截断 */
    memcpy(dst, src, (size_t)len);
    dst[len] = '\0';
}

/* 按显示宽度输出一格，让表格对齐
 *短内容补空格到列宽，长内容截断到列宽*/
void printCell(const char *s, int width)
{
    int w = 0;
    int bytes;
    int cols;

    while (*s != '\0') { /*判断当前这个字符是中文还是英文*/
        if ((unsigned char)*s >= 0x80) {/*汉字的每个字节都 >= 0x80*/
            bytes = 2;         
            cols  = 2;          
        } else {
            bytes = 1;
            cols  = 1;
        }

        if (w + cols > width) break;    /* 放不下了，截断 */
        if ((int)strlen(s) < bytes) break;  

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

/* 程序结束时暂停一下,调试用 */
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
    if (fp == NULL) return;      /* 文件不存在 = 第一次运行，库存为空 */

    while (fgets(line, sizeof line, fp) != NULL) {
        if (bookCount >= MAX_BOOKS) break;      /* 数组装不下了 */

        len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[len - 1] = '\0';
        if (line[0] == '\0') continue;          /* 空行跳过 */

        /* %19[^|] ：最多读 19 个字符，遇到 | 就停
         * 因为数字 19 必须比数组大小 20 小 1，留给结尾的 '\0' */
        n = sscanf(line, "%19[^|]|%39[^|]|%29[^|]|%19[^|]|%f|%d",
                   b.isbn, b.name, b.author, b.category,
                   &b.price, &b.count);
        if (n != 6) continue;       /* 字段不齐，或者这一行格式不对，跳过 */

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

    fp = fopen(BOOK_FILE, "w");     /* "w" :因为要先清空再写 */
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

/* 打印表头和分隔线 */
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

/* 读一个整数：直接回车返回 def，格式错误或小于 minVal 也返回 def */
int readInt(const char *prompt, int def, int minVal)
{
    char buf[32];
    int  v;

    printf("%s", prompt);
    readLine(buf, sizeof buf);
    if (buf[0] == '\0') return def;
    if (sscanf(buf, "%d", &v) != 1) return def;
    if (v < minVal) return def;
    return v;
}

/* 读一个价格：直接回车返回 def，格式错误或为负也返回 def */
float readFloat(const char *prompt, float def)
{
    char buf[32];
    float v;

    printf("%s", prompt);
    readLine(buf, sizeof buf);
    if (buf[0] == '\0') return def;
    if (sscanf(buf, "%f", &v) != 1) return def;
    if (v < 0) return def;
    return v;
}

/* ---------- 1. 添加图书 ---------- */
void addBook(void)
{
    Book b;

    if (bookCount >= MAX_BOOKS) {
        printf("  书库已满（最多 %d 种），无法添加\n", MAX_BOOKS);
        return;
    }

    printf("\n----- 添加图书 -----\n");

    printf("ISBN：");
    readLine(b.isbn, sizeof b.isbn);
    if (b.isbn[0] == '\0') { printf("  ISBN 不能为空，已取消\n"); return; }
    if (findBook(b.isbn) != -1) {
        printf("  ISBN %s 已存在，不能重复添加\n", b.isbn);
        return;
    }

    printf("书名：");
    readLine(b.name, sizeof b.name);
    if (b.name[0] == '\0') { printf("  书名不能为空，已取消\n"); return; }

    printf("作者：");
    readLine(b.author, sizeof b.author);

    printf("分类：");
    readLine(b.category, sizeof b.category);

    b.price = readFloat("价格：", -1);
    if (b.price < 0) { printf("  价格无效，已取消\n"); return; }

    b.count = readInt("数量：", -1, 0);
    if (b.count < 0) { printf("  数量无效，已取消\n"); return; }

    books[bookCount] = b;
    bookCount++;
    saveBooks();                        /* 立即落盘，防止异常退出丢数据 */

    printf("  已添加《%s》，当前共 %d 种图书\n", b.name, bookCount);
}

/* ---------- 2. 修改图书 ---------- */
void modifyBook(void)
{
    char isbn[20];
    char buf[40];
    int  idx;
    float p;
    int  c;

    printf("\n----- 修改图书 -----\n");
    printf("请输入要修改的 ISBN：");
    readLine(isbn, sizeof isbn);

    idx = findBook(isbn);
    if (idx == -1) {
        printf("  没有找到 ISBN 为 %s 的图书\n", isbn);
        return;
    }

    printHeader();
    printBook(idx);
    printf("提示：直接回车表示保持原值\n\n");

    printf("书名（%s）：", books[idx].name);
    readLine(buf, sizeof buf);
    if (buf[0] != '\0') copyStr(books[idx].name, sizeof books[idx].name, buf);

    printf("作者（%s）：", books[idx].author);
    readLine(buf, sizeof buf);
    if (buf[0] != '\0') copyStr(books[idx].author, sizeof books[idx].author, buf);

    printf("分类（%s）：", books[idx].category);
    readLine(buf, sizeof buf);
    if (buf[0] != '\0') {
        copyStr(books[idx].category, sizeof books[idx].category, buf);
    }

    sprintf(buf, "%.2f", books[idx].price);
    printf("价格（%s）：", buf);
    readLine(buf, sizeof buf);
    if (buf[0] != '\0') {
        if (sscanf(buf, "%f", &p) == 1 && p >= 0) books[idx].price = p;
        else printf("  价格无效，保持原值\n");
    }

    sprintf(buf, "%d", books[idx].count);
    printf("数量（%s）：", buf);
    readLine(buf, sizeof buf);
    if (buf[0] != '\0') {
        if (sscanf(buf, "%d", &c) == 1 && c >= 0) books[idx].count = c;
        else printf("  数量无效，保持原值\n");
    }

    saveBooks();
    printf("  修改完成\n");
}

/* ---------- 3. 删除图书 ---------- */
void deleteBook(void)
{
    char isbn[20];
    char sure[10];
    int  idx;
    int  i;

    printf("\n----- 删除图书 -----\n");
    printf("请输入要删除的 ISBN：");
    readLine(isbn, sizeof isbn);

    idx = findBook(isbn);
    if (idx == -1) {
        printf("  没有找到 ISBN 为 %s 的图书\n", isbn);
        return;
    }

    printHeader();
    printBook(idx);

    printf("确认删除这本书？(y/n)：");
    readLine(sure, sizeof sure);
    if (sure[0] != 'y' && sure[0] != 'Y') {
        printf("  已取消\n");
        return;
    }

    /* 后面的元素整体前移一位，把空位盖掉 */
    for (i = idx; i < bookCount - 1; i++) {
        books[i] = books[i + 1];
    }
    bookCount--;
    saveBooks();

    printf("  已删除，当前共 %d 种图书\n", bookCount);
}

/* ---------- 4. 查找图书 ---------- */
void searchBook(void)
{
    char key[40];
    char mode[10];
    int  i;
    int  found = 0;
    int  hit;

    printf("\n----- 查找图书 -----\n");
    printf("1. 按 ISBN   2. 按书名   3. 按作者   4. 按分类\n");
    printf("请选择：");
    readLine(mode, sizeof mode);

    if (mode[0] < '1' || mode[0] > '4') {
        printf("  选择无效\n");
        return;
    }

    printf("请输入关键字：");
    readLine(key, sizeof key);
    if (key[0] == '\0') {
        printf("  关键字不能为空\n");
        return;
    }

    printHeader();
    for (i = 0; i < bookCount; i++) {
        hit = 0;
        switch (mode[0]) {
            case '1': hit = (strcmp(books[i].isbn, key) == 0);      break;  /* 精确 */
            case '2': hit = (strstr(books[i].name, key) != NULL);   break;  /* 模糊 */
            case '3': hit = (strstr(books[i].author, key) != NULL); break;
            case '4': hit = (strstr(books[i].category, key) != NULL); break;
        }
        if (hit) {
            printBook(i);
            found++;
        }
    }

    if (found == 0) printf("没有找到匹配的图书\n");
    else            printf("共找到 %d 条记录\n", found);
}

/* ---------- 5. 排序 ---------- */
void sortBook(void)
{
    char mode[10];
    int  i;
    int  j;
    int  sw;
    Book t;

    printf("\n----- 排序 -----\n");
    printf("1. 价格升序   2. 价格降序   3. 按书名   4. 数量降序\n");
    printf("请选择：");
    readLine(mode, sizeof mode);

    if (mode[0] < '1' || mode[0] > '4') {
        printf("  选择无效\n");
        return;
    }
    if (bookCount < 2) {
        printf("  图书太少，无需排序\n");
        return;
    }

    /* 冒泡排序，比较的是结构体字段，交换的是整个结构体 */
    for (i = 0; i < bookCount - 1; i++) {
        for (j = 0; j < bookCount - 1 - i; j++) {
            sw = 0;
            switch (mode[0]) {
                case '1': sw = (books[j].price > books[j + 1].price); break;
                case '2': sw = (books[j].price < books[j + 1].price); break;
                case '3': sw = (strcmp(books[j].name, books[j + 1].name) > 0); break;
                case '4': sw = (books[j].count < books[j + 1].count); break;
            }
            if (sw) {
                t = books[j];
                books[j] = books[j + 1];
                books[j + 1] = t;
            }
        }
    }

    saveBooks();
    printf("  排序完成\n");
    showAll(0);
}

/* ---------- 6. 统计信息 ---------- */
void statistics(void)
{
    char buf[20];
    int  i;
    int  j;
    int  totalCopies = 0;
    int  maxIdx = 0;
    int  minIdx = 0;
    int  dup;
    int  kinds;
    int  copies;
    float totalValue = 0.0f;
    float avg = 0.0f;

    if (bookCount == 0) {
        printf("书库为空，没有可统计的数据\n");
        return;
    }

    /* 第一遍：总量、最高价、最低价 */
    for (i = 0; i < bookCount; i++) {
        totalCopies += books[i].count;
        totalValue  += books[i].price * books[i].count;
        if (books[i].price > books[maxIdx].price) maxIdx = i;
        if (books[i].price < books[minIdx].price) minIdx = i;
    }
    if (totalCopies > 0) avg = totalValue / totalCopies;

    printf("\n----- 统计信息 -----\n");
    printf("图书种类：%d 种\n", bookCount);
    printf("馆藏总册数：%d 册\n", totalCopies);
    printf("馆藏总价值：%.2f 元\n", totalValue);
    printf("平均每册价格：%.2f 元\n", avg);
    printf("价格最高：《%s》 %.2f 元\n", books[maxIdx].name, books[maxIdx].price);
    printf("价格最低：《%s》 %.2f 元\n", books[minIdx].name, books[minIdx].price);

    /* 第二遍：按分类汇总。对每个分类，只在其第一次出现的位置统计一次 */
    printf("\n按分类统计：\n");
    printCell("分类", 16); putchar(' ');
    printCell("种数", 8);  putchar(' ');
    printCell("册数", 8);
    printf("\n");

    for (i = 0; i < bookCount; i++) {
        dup = 0;
        for (j = 0; j < i; j++) {
            if (strcmp(books[j].category, books[i].category) == 0) {
                dup = 1;
                break;
            }
        }
        if (dup) continue;

        kinds = 0;
        copies = 0;
        for (j = 0; j < bookCount; j++) {
            if (strcmp(books[i].category, books[j].category) == 0) {
                kinds++;
                copies += books[j].count;
            }
        }

        printCell(books[i].category, 16); putchar(' ');
        sprintf(buf, "%d", kinds);  printCell(buf, 8); putchar(' ');
        sprintf(buf, "%d", copies); printCell(buf, 8);
        printf("\n");
    }
}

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

        switch (tmp[0]) {
            case '1': addBook();    break;
            case '2': showAll(0);   break;
            case '3': modifyBook(); break;
            case '4': deleteBook(); break;
            case '5': searchBook(); break;
            case '6': sortBook();   break;
            case '7': statistics(); break;
            case '0':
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