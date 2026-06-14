#ifndef PRODUCT_H
#define PRODUCT_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 引入目录操作所需的头文件 (Windows)
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

// 定义数据存储文件路径
#define DATA_FILE_PATH "products.bin"
#define SALES_FILE_PATH "sales.bin"

// 定义最大销售记录数 (增加到 10000 以支持更多记录)
#define MAX_SALES_RECORDS 10000

// 定义默认管理员密码
#define DEFAULT_ADMIN_PASSWORD "admin"

// 定义员工结构体
typedef struct Employee {
    int id;             // 员工ID
    char name[50];      // 姓名
    char role[20];      // 职位/角色
    double salary;      // 薪资
    struct Employee *next;
} Employee;

// 定义会员结构体
typedef struct Member {
    int id;             // 会员ID
    char name[50];      // 姓名
    char phone[20];     // 电话
    double points;      // 积分
    struct Member *next;
} Member;

// 定义商品结构体
typedef struct Product {
    int id;             // 商品ID
    char name[50];      // 商品名称
    double price;       // 商品价格
    int stock;          // 库存数量
    int dangerThreshold; // 危险阈值（库存低于此值时预警）
    struct Product *next; // 指向下一个节点的指针
} Product;

// 定义销售记录结构体
typedef struct {
    int recordId;       // 记录ID
    int productId;      // 商品ID
    char productName[50]; // 商品名称
    int quantity;       // 购买数量
    double unitPrice;   // 单价
    double totalPrice;  // 总价
    time_t timestamp;   // 交易时间
} SalesRecord;

// 函数声明

// === 链表基础操作 ===
// 修改 createNode 签名以包含 threshold
Product* createNode(int id, const char *name, double price, int stock, int threshold);
void freeList(Product **head);

// 新增：释放员工和会员链表
void freeEmployeeList(Employee **head);
void freeMemberList(Member **head);

int getListLength(const Product *head);

// === 数据持久化 ===
void saveProducts(const Product *head);
Product* loadProducts(void);
void initProductSystem(Product **head);

// 新增：销售记录持久化
void saveSalesToFile(const SalesRecord *records, int count);
int loadSalesFromFile(SalesRecord *records);

// === 单条操作 ===
void addProduct(Product **head);
void modifyProduct(Product *head);
void deleteProduct(Product **head);
void queryProduct(const Product *head);

// === 批量操作 ===
void batchAddProducts(Product **head);
void batchDeleteProducts(Product **head);

// === 查询与显示 ===
void displayAllProducts(const Product *head);
void queryByName(const Product *head);
void queryByPriceRange(const Product *head);
void queryByStockRange(const Product *head);

// === 新增：用户操作 ===
void userBuyProduct(Product **head, SalesRecord *records, int *salesCount, int *nextRecordId);

// === 新增：员工与会员操作 ===
void addEmployee(Employee **head);
void displayEmployees(const Employee *head);
void addMember(Member **head);
void displayMembers(const Member *head);

// === 新增：库存预警 ===
void checkInventoryAlerts(const Product *head);

// === 辅助函数 ===
void clearInputBuffer(void);

// 新增：密码哈希函数（用于安全验证）
unsigned long simpleHash(const char *str);

// 新增：安全输入函数声明（内部使用，不对外暴露）
// static int safeReadInt(int *value, const char *prompt);
// static int safeReadDouble(double *value, const char *prompt);
// static int safeReadString(char *buffer, size_t size, const char *prompt);

#endif // PRODUCT_H