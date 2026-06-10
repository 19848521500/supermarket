#include "product.h"

// ==================== 辅助函数实现 ====================

// 新增：简单的哈希函数（用于密码保护）
static unsigned long simpleHash(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    return hash;
}

// 新增：安全的整数输入函数（防止死循环和缓冲区溢出）
static int safeReadInt(int *value, const char *prompt) {
    char buffer[64];
    printf("%s", prompt);
    fflush(stdout);
    
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return 0; // 读取失败
    }
    
    // 检查是否为取消操作
    if (buffer[0] == 'q' || buffer[0] == 'Q') {
        return -1; // 用户取消
    }
    
    // 尝试转换
    char *endptr;
    long val = strtol(buffer, &endptr, 10);
    
    // 检查是否有有效数字且没有多余字符
    if (endptr == buffer || (*endptr != '\n' && *endptr != '\0')) {
        printf("输入无效，请输入整数！\n");
        return 0;
    }
    
    *value = (int)val;
    return 1; // 成功
}

// 新增：安全的双精度浮点数输入函数
static int safeReadDouble(double *value, const char *prompt) {
    char buffer[64];
    printf("%s", prompt);
    fflush(stdout);
    
    if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
        return 0;
    }
    
    if (buffer[0] == 'q' || buffer[0] == 'Q') {
        return -1;
    }
    
    char *endptr;
    *value = strtod(buffer, &endptr);
    
    if (endptr == buffer || (*endptr != '\n' && *endptr != '\0')) {
        printf("输入无效，请输入数字！\n");
        return 0;
    }
    
    return 1;
}

// 新增：安全的字符串输入函数（防止缓冲区溢出）
static int safeReadString(char *buffer, size_t size, const char *prompt) {
    printf("%s", prompt);
    fflush(stdout);
    
    if (fgets(buffer, size, stdin) == NULL) {
        return 0;
    }
    
    // 去除换行符
    buffer[strcspn(buffer, "\n")] = '\0';
    
    // 检查是否为空
    if (strlen(buffer) == 0) {
        return 0;
    }
    
    return 1;
}

// 新增：用于 qsort 的比较函数，按 ID 升序排列
static int compareProductById(const void *a, const void *b) {
    Product *prodA = *(Product **)a;
    Product *prodB = *(Product **)b;
    return prodA->id - prodB->id;
}

// 新增：打印单个商品的辅助函数（消除重复代码）
static void printSingleProduct(const Product *p) {
    if (p == NULL) return;
    printf("%-10d %-20s %-10.2f %-10d %-10d\n", 
           p->id, p->name, p->price, p->stock, p->dangerThreshold);
}

// 新增：打印商品列表表头
static void printProductTableHeader(void) {
    printf("\n%-10s %-20s %-10s %-10s %-10s\n", "ID", "名称", "价格", "库存", "阈值");
    printf("------------------------------------------------------------\n");
}

// 确保目录存在
static void ensureDirectoryExists(const char *path) {
    char dirPath[512];
    strncpy(dirPath, path, sizeof(dirPath) - 1);
    dirPath[sizeof(dirPath) - 1] = '\0';
    
    // 找到最后一个反斜杠或斜杠
    char *lastSlash = strrchr(dirPath, '\\');
    if (lastSlash == NULL) {
        lastSlash = strrchr(dirPath, '/');
    }
    
    if (lastSlash != NULL) {
        *lastSlash = '\0';
        
        #ifdef _WIN32
        if (_access(dirPath, 0) != 0) {
            if (_mkdir(dirPath) != 0) {
                printf("警告：无法创建目录 %s\n", dirPath);
            }
        }
        #else
        struct stat st = {0};
        if (stat(dirPath, &st) == -1) {
            mkdir(dirPath, 0700);
        }
        #endif
    }
}

// 清理输入缓冲区
void clearInputBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// 根据ID查找节点
static Product* findNodeById(Product *head, int id) {
    Product *current = head;
    while (current != NULL) {
        if (current->id == id) {
            return current;
        }
        current = current->next;
    }
    return NULL;
}

// ==================== 链表基础操作 (复用模式，针对Employee和Member需单独实现或泛化，此处为简化直接实现特定函数) ====================

// 创建员工节点
static Employee* createEmployeeNode(int id, const char *name, const char *role, double salary) {
    Employee *newNode = (Employee*)malloc(sizeof(Employee));
    if (newNode == NULL) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    newNode->id = id;
    strncpy(newNode->name, name, sizeof(newNode->name) - 1);
    newNode->name[sizeof(newNode->name) - 1] = '\0';
    strncpy(newNode->role, role, sizeof(newNode->role) - 1);
    newNode->role[sizeof(newNode->role) - 1] = '\0';
    newNode->salary = salary;
    newNode->next = NULL;
    return newNode;
}

// 创建会员节点
static Member* createMemberNode(int id, const char *name, const char *phone, double points) {
    Member *newNode = (Member*)malloc(sizeof(Member));
    if (newNode == NULL) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    newNode->id = id;
    strncpy(newNode->name, name, sizeof(newNode->name) - 1);
    newNode->name[sizeof(newNode->name) - 1] = '\0';
    strncpy(newNode->phone, phone, sizeof(newNode->phone) - 1);
    newNode->phone[sizeof(newNode->phone) - 1] = '\0';
    newNode->points = points;
    newNode->next = NULL;
    return newNode;
}

// 创建新节点
// 修改：增加 threshold 参数
Product* createNode(int id, const char *name, double price, int stock, int threshold) {
    Product *newNode = (Product*)malloc(sizeof(Product));
    if (newNode == NULL) {
        printf("错误：内存分配失败！\n");
        return NULL;
    }
    
    newNode->id = id;
    strncpy(newNode->name, name, sizeof(newNode->name) - 1);
    newNode->name[sizeof(newNode->name) - 1] = '\0';
    newNode->price = price;
    newNode->stock = stock;
    newNode->dangerThreshold = threshold; // 设置阈值
    newNode->next = NULL;
    
    return newNode;
}

// 释放整个链表
void freeList(Product **head) {
    Product *current = *head;
    Product *next;
    
    while (current != NULL) {
        next = current->next;
        free(current);
        current = next;
    }
    *head = NULL;
}

// 新增：释放员工链表
void freeEmployeeList(Employee **head) {
    Employee *current = *head;
    Employee *next;
    
    while (current != NULL) {
        next = current->next;
        free(current);
        current = next;
    }
    *head = NULL;
}

// 新增：释放会员链表
void freeMemberList(Member **head) {
    Member *current = *head;
    Member *next;
    
    while (current != NULL) {
        next = current->next;
        free(current);
        current = next;
    }
    *head = NULL;
}

// 获取链表长度
int getListLength(const Product *head) {
    int count = 0;
    const Product *current = head;
    while (current != NULL) {
        count++;
        current = current->next;
    }
    return count;
}

// ==================== 数据持久化 ====================

// 保存商品到文件
// 修复：不再直接写入包含指针的结构体，而是逐个字段写入，避免指针无效问题
void saveProducts(const Product *head) {
    ensureDirectoryExists(DATA_FILE_PATH);
    
    FILE *fp = fopen(DATA_FILE_PATH, "wb");
    if (fp == NULL) {
        printf("错误：无法打开文件进行保存。\n");
        return;
    }
    
    // 新增：写入版本号，用于标识文件格式，防止旧文件数据错位
    int version = 1;
    fwrite(&version, sizeof(int), 1, fp);
    
    // 写入商品数量
    int count = getListLength(head);
    fwrite(&count, sizeof(int), 1, fp);
    
    // 遍历链表写入每个商品的数据字段
    const Product *current = head;
    while (current != NULL) {
        fwrite(&current->id, sizeof(int), 1, fp);
        fwrite(current->name, sizeof(char), sizeof(current->name), fp);
        fwrite(&current->price, sizeof(double), 1, fp);
        fwrite(&current->stock, sizeof(int), 1, fp);
        // 修复：补全危险阈值的写入，确保数据完整保存
        fwrite(&current->dangerThreshold, sizeof(int), 1, fp);
        // 注意：不写入 next 指针
        current = current->next;
    }
    
    fclose(fp);
    printf("商品信息已保存至: %s (共 %d 条)\n", DATA_FILE_PATH, count);
}

// 从文件加载商品
// 修复：逐个字段读取，并重新构建链表
Product* loadProducts(void) {
    FILE *fp = fopen(DATA_FILE_PATH, "rb");
    if (fp == NULL) {
        printf("提示：未找到数据文件，将从空列表开始。\n");
        return NULL;
    }
    
    // 新增：读取并校验版本号
    int version;
    if (fread(&version, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        printf("警告：数据文件损坏或为空，将重置数据。\n");
        return NULL;
    }
    
    // 当前期望的版本号为 1
    if (version != 1) {
        fclose(fp);
        printf("警告：检测到不兼容的数据文件格式 (Version: %d)。\n", version);
        printf("这可能是由旧版本程序生成的文件，导致数据读取错位（如阈值显示异常）。\n");
        printf("请删除 '%s' 文件后重新启动系统以生成新格式文件。\n", DATA_FILE_PATH);
        return NULL;
    }
    
    // 读取商品数量
    int count;
    if (fread(&count, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        return NULL;
    }
    
    if (count <= 0) {
        fclose(fp);
        return NULL;
    }
    
    // 创建链表头节点
    Product *head = NULL;
    Product *tail = NULL;
    
    for (int i = 0; i < count; i++) {
        Product *newNode = (Product*)malloc(sizeof(Product));
        if (newNode == NULL) {
            printf("错误：内存分配失败！\n");
            freeList(&head);
            fclose(fp);
            return NULL;
        }
        
        // 逐个字段读取
        // 注意：这里假设文件格式始终包含 dangerThreshold。
        // 如果是首次运行新代码加载旧文件（旧文件无 threshold）， fread 会失败或数据错位。
        // 为了简化，我们尝试读取所有字段。如果读取失败，说明文件损坏或格式不符。
        size_t readItems = 0;
        readItems += fread(&newNode->id, sizeof(int), 1, fp);
        readItems += fread(newNode->name, sizeof(char), sizeof(newNode->name), fp);
        readItems += fread(&newNode->price, sizeof(double), 1, fp);
        readItems += fread(&newNode->stock, sizeof(int), 1, fp);
        
        // 尝试读取 threshold，如果文件是旧的（没有这个字段），fread 会返回 0
        size_t threshRead = fread(&newNode->dangerThreshold, sizeof(int), 1, fp);
        
        // 如果前4个核心字段都没读全，则出错
        if (readItems < 4) {
            free(newNode);
            break;
        }
        
        // 如果 threshold 没读到（旧文件），给一个默认值，例如 5
        if (threshRead != 1) {
            newNode->dangerThreshold = 5; 
        }
        
        newNode->next = NULL;
        
        if (head == NULL) {
            head = newNode;
            tail = newNode;
        } else {
            tail->next = newNode;
            tail = newNode;
        }
    }
    
    fclose(fp);
    printf("成功从 '%s' 加载 %d 条商品数据。\n", DATA_FILE_PATH, count);
    return head;
}

// 初始化商品系统
void initProductSystem(Product **head) {
    ensureDirectoryExists(DATA_FILE_PATH);
    *head = loadProducts();
}

// ==================== 单条操作 ====================

// 添加商品(插入到链表头部)
void addProduct(Product **head) {
    int id;
    char name[50];
    double price;
    int stock;
    int threshold;
    
    printf("\n--- 添加商品 ---\n");
    
    // 使用安全输入函数
    int result = safeReadInt(&id, "请输入商品ID: ");
    if (result == 0) {
        printf("输入无效！\n");
        return;
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }
    
    // 检查ID是否重复
    if (findNodeById(*head, id) != NULL) {
        printf("错误：商品ID %d 已存在！\n", id);
        return;
    }
    
    if (!safeReadString(name, sizeof(name), "请输入商品名称: ")) {
        printf("名称不能为空！\n");
        return;
    }
    
    result = safeReadDouble(&price, "请输入商品价格: ");
    if (result == 0) {
        printf("输入无效！\n");
        return;
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }
    if (price < 0) {
        printf("价格必须为非负数。\n");
        return;
    }
    
    result = safeReadInt(&stock, "请输入库存数量: ");
    if (result == 0) {
        printf("输入无效！\n");
        return;
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }
    if (stock < 0) {
        printf("库存必须为非负整数。\n");
        return;
    }

    result = safeReadInt(&threshold, "请输入库存危险阈值(低于此值预警): ");
    if (result == 0) {
        printf("输入无效，默认设为0。\n");
        threshold = 0;
    } else if (result == -1) {
        printf("已取消操作。\n");
        return;
    } else if (threshold < 0) {
        printf("阈值必须为非负整数，默认设为0。\n");
        threshold = 0;
    }
    
    // 创建新节点并插入链表头部
    Product *newNode = (Product*)malloc(sizeof(Product));
    if (newNode == NULL) {
        printf("错误：内存分配失败！\n");
        return;
    }
    newNode->id = id;
    strncpy(newNode->name, name, sizeof(newNode->name) - 1);
    newNode->name[sizeof(newNode->name) - 1] = '\0';
    newNode->price = price;
    newNode->stock = stock;
    newNode->dangerThreshold = threshold;
    newNode->next = *head;
    *head = newNode;

    printf("商品添加成功！\n");
    saveProducts(*head);
}

// 修改商品信息
void modifyProduct(Product *head) {
    if (head == NULL) {
        printf("当前没有商品可修改。\n");
        return;
    }
    
    int id;
    printf("\n--- 修改商品 ---\n");
    
    // 使用安全输入函数
    int result = safeReadInt(&id, "请输入要修改的商品ID: ");
    if (result == 0) {
        printf("输入无效！\n");
        return;
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }

    Product *current = findNodeById(head, id);
    if (current == NULL) {
        printf("错误：未找到ID为 %d 的商品。\n", id);
        return;
    }

    printf("当前名称: %s\n", current->name);
    char newName[50];
    if (safeReadString(newName, sizeof(newName), "请输入新名称 (直接回车保持不变): ")) {
        strncpy(current->name, newName, sizeof(current->name) - 1);
        current->name[sizeof(current->name) - 1] = '\0';
    }

    printf("当前价格: %.2f\n", current->price);
    char priceStr[20];
    if (safeReadString(priceStr, sizeof(priceStr), "请输入新价格 (直接回车保持不变): ")) {
        double newPrice = atof(priceStr);
        if (newPrice >= 0) {
            current->price = newPrice;
        } else {
            printf("价格不能为负数，保持原值。\n");
        }
    }

    printf("当前库存: %d\n", current->stock);
    char stockStr[20];
    if (safeReadString(stockStr, sizeof(stockStr), "请输入新库存 (直接回车保持不变): ")) {
        int newStock = atoi(stockStr);
        if (newStock >= 0) {
            current->stock = newStock;
        } else {
            printf("库存不能为负数，保持原值。\n");
        }
    }
    
    printf("当前阈值: %d\n", current->dangerThreshold);
    char threshStr[20];
    if (safeReadString(threshStr, sizeof(threshStr), "请输入新阈值 (直接回车保持不变): ")) {
        int newThresh = atoi(threshStr);
        if (newThresh >= 0) {
            current->dangerThreshold = newThresh;
        } else {
            printf("阈值不能为负数，保持原值。\n");
        }
    }

    printf("商品信息修改成功！\n");
    saveProducts(head);
}

// 删除商品
void deleteProduct(Product **head) {
    if (*head == NULL) {
        printf("当前没有商品可删除。\n");
        return;
    }

    int id;
    printf("\n--- 删除商品 ---\n");
    
    // 使用安全输入
    int result = safeReadInt(&id, "请输入要删除的商品ID: ");
    if (result == 0) {
        printf("输入无效！\n");
        return;
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }

    Product *current = *head;
    Product *prev = NULL;

    while (current != NULL) {
        if (current->id == id) {
            if (prev == NULL) {
                *head = current->next;
            } else {
                prev->next = current->next;
            }
            free(current);
            printf("商品 ID %d 已删除。\n", id);
            saveProducts(*head);
            return;
        }
        prev = current;
        current = current->next;
    }
    printf("错误：未找到ID为 %d 的商品。\n", id);
}

// 批量添加商品
void batchAddProducts(Product **head) {
    int count;
    printf("\n--- 批量添加商品 ---\n");
    
    // 使用安全输入
    int result = safeReadInt(&count, "请输入要添加的商品数量: ");
    if (result == 0 || count <= 0) {
        printf("输入无效！\n");
        return;
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }

    for (int i = 0; i < count; i++) {
        printf("\n--- 第 %d 个商品 ---\n", i + 1);
        int id;
        char name[50];
        double price;
        int stock;
        int threshold;

        result = safeReadInt(&id, "ID: ");
        if (result == 0) { 
            printf("输入无效，跳过此商品\n");
            continue; 
        }
        if (result == -1) {
            printf("用户取消批量添加。\n");
            break;
        }
        
        if (findNodeById(*head, id) != NULL) {
            printf("ID %d 已存在，跳过。\n", id);
            continue;
        }

        if (!safeReadString(name, sizeof(name), "名称: ")) { 
            printf("名称不能为空，跳过。\n"); 
            continue; 
        }

        result = safeReadDouble(&price, "价格: ");
        if (result == 0 || price < 0) { 
            printf("价格输入无效，跳过。\n");
            continue; 
        }
        if (result == -1) {
            printf("用户取消批量添加。\n");
            break;
        }

        result = safeReadInt(&stock, "库存: ");
        if (result == 0 || stock < 0) { 
            printf("库存输入无效，跳过。\n");
            continue; 
        }
        if (result == -1) {
            printf("用户取消批量添加。\n");
            break;
        }

        // 修改：增加阈值输入提示和读取逻辑
        result = safeReadInt(&threshold, "阈值: ");
        if (result == 0) { 
            printf("输入无效，默认设为0。\n");
            threshold = 0; 
        } else if (result == -1) {
            printf("用户取消批量添加。\n");
            break;
        } else if (threshold < 0) {
            printf("阈值不能为负数，默认设为0。\n");
            threshold = 0;
        }

        Product *newNode = createNode(id, name, price, stock, threshold);
        if (newNode) {
            newNode->next = *head;
            *head = newNode;
            printf("添加成功。\n");
        }
    }
    saveProducts(*head);
}

// 批量删除商品
void batchDeleteProducts(Product **head) {
    if (*head == NULL) {
        printf("当前没有商品可删除。\n");
        return;
    }
    
    int count;
    printf("\n--- 批量删除商品 ---\n");
    
    // 使用安全输入
    int result = safeReadInt(&count, "请输入要删除的商品数量: ");
    if (result == 0 || count <= 0) {
        printf("输入无效！\n");
        return;
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }

    // 修复：先收集所有要删除的ID，再统一处理，提高效率
    int *idsToDelete = (int *)malloc(count * sizeof(int));
    if (idsToDelete == NULL) {
        printf("错误：内存分配失败！\n");
        return;
    }
    
    int validCount = 0;
    for (int i = 0; i < count; i++) {
        int id;
        printf("请输入第 %d 个要删除的商品ID (输入q取消): ", i + 1);
        result = safeReadInt(&id, "");
        
        if (result == 0) {
            printf("输入无效，跳过。\n");
            continue;
        }
        if (result == -1) {
            printf("用户取消批量删除。\n");
            break;
        }
        
        // 检查ID是否存在
        if (findNodeById(*head, id) != NULL) {
            idsToDelete[validCount++] = id;
        } else {
            printf("未找到 ID %d，跳过。\n", id);
        }
    }
    
    // 统一删除
    int deletedCount = 0;
    for (int i = 0; i < validCount; i++) {
        int id = idsToDelete[i];
        Product *current = *head;
        Product *prev = NULL;
        
        while (current != NULL) {
            if (current->id == id) {
                if (prev == NULL) {
                    *head = current->next;
                } else {
                    prev->next = current->next;
                }
                free(current);
                printf("商品 ID %d 已删除。\n", id);
                deletedCount++;
                break;
            }
            prev = current;
            current = current->next;
        }
    }
    
    free(idsToDelete);
    
    if (deletedCount > 0) {
        saveProducts(*head);
    }
    printf("批量删除完成，共删除 %d 个商品。\n", deletedCount);
}

// 显示所有商品
void displayAllProducts(const Product *head) {
    if (head == NULL) {
        printf("当前没有商品。\n");
        return;
    }

    // 1. 计算链表长度
    int count = getListLength(head);
    if (count <= 0) {
        printf("当前没有商品。\n");
        return;
    }

    // 2. 分配指针数组
    Product **productArray = (Product **)malloc(count * sizeof(Product *));
    if (productArray == NULL) {
        printf("错误：内存分配失败！\n");
        return;
    }

    // 3. 将链表节点指针填入数组
    const Product *current = head;
    for (int i = 0; i < count; i++) {
        productArray[i] = (Product *)current; // 强制转换以方便排序，不修改数据
        current = current->next;
    }

    // 4. 使用 qsort 按 ID 升序排序
    qsort(productArray, count, sizeof(Product *), compareProductById);

    // 5. 打印表头
    printProductTableHeader();

    // 6. 遍历排序后的数组打印
    for (int i = 0; i < count; i++) {
        Product *p = productArray[i];
        printSingleProduct(p);
    }

    // 7. 释放临时数组
    free(productArray);
}

// 按ID查询
void queryProduct(const Product *head) {
    int id;
    printf("\n--- 按ID查询 ---\n");
    
    // 使用安全输入
    int result = safeReadInt(&id, "请输入商品ID: ");
    if (result == 0) {
        printf("输入无效！\n");
        return;
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }
    
    Product *p = findNodeById((Product*)head, id);
    if (p) {
        printf("找到商品: ID=%d, 名称=%s, 价格=%.2f, 库存=%d, 阈值=%d\n",
               p->id, p->name, p->price, p->stock, p->dangerThreshold);
    } else {
        printf("未找到ID为 %d 的商品。\n", id);
    }
}

// 按名称查询
void queryByName(const Product *head) {
    char name[50];
    printf("\n--- 按名称查询 ---\n");
    printf("请输入商品名称 (支持模糊匹配): ");
    if (fgets(name, sizeof(name), stdin) == NULL) return;
    name[strcspn(name, "\n")] = '\0';
    
    if (strlen(name) == 0) {
        printf("名称不能为空。\n");
        return;
    }

    // 修复：收集匹配的商品并按 ID 排序后输出
    int count = getListLength(head);
    if (count <= 0) {
        printf("当前没有商品。\n");
        return;
    }

    Product **matchedArray = (Product **)malloc(count * sizeof(Product *));
    if (matchedArray == NULL) {
        printf("错误：内存分配失败！\n");
        return;
    }

    int matchedCount = 0;
    const Product *current = head;
    while (current != NULL) {
        if (strstr(current->name, name) != NULL) {
            matchedArray[matchedCount++] = (Product *)current;
        }
        current = current->next;
    }

    if (matchedCount == 0) {
        printf("未找到包含 \"%s\" 的商品。\n", name);
        free(matchedArray);
        return;
    }

    // 按 ID 排序
    qsort(matchedArray, matchedCount, sizeof(Product *), compareProductById);

    // 输出结果
    printProductTableHeader();
    for (int i = 0; i < matchedCount; i++) {
        printSingleProduct(matchedArray[i]);
    }

    free(matchedArray);
}

// 按价格范围查询
void queryByPriceRange(const Product *head) {
    double min, max;
    printf("\n--- 按价格范围查询 ---\n");
    
    // 使用安全输入
    int result = safeReadDouble(&min, "请输入最低价格: ");
    if (result == 0) { 
        printf("输入无效！\n");
        return; 
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }
    
    result = safeReadDouble(&max, "请输入最高价格: ");
    if (result == 0) { 
        printf("输入无效！\n");
        return; 
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }

    if (min > max) {
        double temp = min; min = max; max = temp;
    }

    // 修复：收集匹配的商品并按 ID 排序后输出
    int count = getListLength(head);
    if (count <= 0) {
        printf("当前没有商品。\n");
        return;
    }

    Product **matchedArray = (Product **)malloc(count * sizeof(Product *));
    if (matchedArray == NULL) {
        printf("错误：内存分配失败！\n");
        return;
    }

    int matchedCount = 0;
    const Product *current = head;
    while (current != NULL) {
        if (current->price >= min && current->price <= max) {
            matchedArray[matchedCount++] = (Product *)current;
        }
        current = current->next;
    }

    if (matchedCount == 0) {
        printf("未在价格范围 [%.2f, %.2f] 内找到商品。\n", min, max);
        free(matchedArray);
        return;
    }

    // 按 ID 排序
    qsort(matchedArray, matchedCount, sizeof(Product *), compareProductById);

    // 输出结果
    printProductTableHeader();
    for (int i = 0; i < matchedCount; i++) {
        printSingleProduct(matchedArray[i]);
    }

    free(matchedArray);
}

// 按库存范围查询
void queryByStockRange(const Product *head) {
    int min, max;
    printf("\n--- 按库存范围查询 ---\n");
    
    // 使用安全输入
    int result = safeReadInt(&min, "请输入最小库存: ");
    if (result == 0) { 
        printf("输入无效！\n");
        return; 
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }
    
    result = safeReadInt(&max, "请输入最大库存: ");
    if (result == 0) { 
        printf("输入无效！\n");
        return; 
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }

    if (min > max) {
        int temp = min; min = max; max = temp;
    }

    // 修复：收集匹配的商品并按 ID 排序后输出
    int count = getListLength(head);
    if (count <= 0) {
        printf("当前没有商品。\n");
        return;
    }

    Product **matchedArray = (Product **)malloc(count * sizeof(Product *));
    if (matchedArray == NULL) {
        printf("错误：内存分配失败！\n");
        return;
    }

    int matchedCount = 0;
    const Product *current = head;
    while (current != NULL) {
        if (current->stock >= min && current->stock <= max) {
            matchedArray[matchedCount++] = (Product *)current;
        }
        current = current->next;
    }

    if (matchedCount == 0) {
        printf("未在库存范围 [%d, %d] 内找到商品。\n", min, max);
        free(matchedArray);
        return;
    }

    // 按 ID 排序
    qsort(matchedArray, matchedCount, sizeof(Product *), compareProductById);

    // 输出结果
    printProductTableHeader();
    for (int i = 0; i < matchedCount; i++) {
        printSingleProduct(matchedArray[i]);
    }

    free(matchedArray);
}

// 库存预警
// 修复：定义最低补货数量常量，优化输出格式
#define MIN_RESTOCK_QUANTITY 10

void checkInventoryAlerts(const Product *head) {
    if (head == NULL) {
        printf("当前没有商品。\n");
        return;
    }
    
    printf("\n--- 库存预警与补货建议 ---\n");
    int alertCount = 0;
    
    // 收集需要预警的商品并排序
    int count = getListLength(head);
    Product **alertArray = (Product **)malloc(count * sizeof(Product *));
    if (alertArray == NULL) {
        printf("错误：内存分配失败！\n");
        return;
    }
    
    int alertItemCount = 0;
    const Product *current = head;
    while (current != NULL) {
        if (current->stock <= current->dangerThreshold) {
            alertArray[alertItemCount++] = (Product *)current;
        }
        current = current->next;
    }
    
    if (alertItemCount == 0) {
        printf("所有商品库存充足，无预警。\n");
        free(alertArray);
        return;
    }
    
    // 按 ID 排序
    qsort(alertArray, alertItemCount, sizeof(Product *), compareProductById);
    
    // 输出预警信息
    for (int i = 0; i < alertItemCount; i++) {
        Product *p = alertArray[i];
        printf("[警告] 商品: %s (ID: %d)\n", p->name, p->id);
        printf("       当前库存: %d, 危险阈值: %d\n", p->stock, p->dangerThreshold);
        int suggest = p->dangerThreshold * 2 - p->stock;
        if (suggest < MIN_RESTOCK_QUANTITY) suggest = MIN_RESTOCK_QUANTITY;
        printf("       建议补货数量: %d\n", suggest);
        printf("-------------------------\n");
        alertCount++;
    }
    
    printf("共发现 %d 种商品库存不足。\n", alertCount);
    free(alertArray);
}

// 添加员工
void addEmployee(Employee **head) {
    int id;
    char name[50], role[20];
    double salary;

    printf("\n--- 添加员工 ---\n");
    
    // 使用安全输入
    int result = safeReadInt(&id, "ID: ");
    if (result == 0) { 
        printf("输入无效！\n");
        return; 
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }
    
    // 简单检查ID重复 (实际应遍历链表)
    Employee *curr = *head;
    while(curr) {
        if(curr->id == id) { 
            printf("ID已存在\n"); 
            return; 
        }
        curr = curr->next;
    }

    if (!safeReadString(name, sizeof(name), "姓名: ")) {
        printf("姓名不能为空！\n");
        return;
    }
    
    if (!safeReadString(role, sizeof(role), "职位: ")) {
        printf("职位不能为空！\n");
        return;
    }
    
    result = safeReadDouble(&salary, "薪资: ");
    if (result == 0) { 
        printf("输入无效！\n");
        return; 
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }

    Employee *newNode = createEmployeeNode(id, name, role, salary);
    if (newNode) {
        newNode->next = *head;
        *head = newNode;
        printf("员工添加成功。\n");
    }
}

// 显示员工
void displayEmployees(const Employee *head) {
    if (!head) { printf("无员工数据。\n"); return; }
    printf("\n%-10s %-20s %-20s %-10s\n", "ID", "姓名", "职位", "薪资");
    printf("----------------------------------------------------\n");
    const Employee *curr = head;
    while (curr) {
        printf("%-10d %-20s %-20s %-10.2f\n", curr->id, curr->name, curr->role, curr->salary);
        curr = curr->next;
    }
}

// 添加会员
void addMember(Member **head) {
    int id;
    char name[50], phone[20];
    double points = 0;

    printf("\n--- 添加会员 ---\n");
    
    // 使用安全输入
    int result = safeReadInt(&id, "ID: ");
    if (result == 0) { 
        printf("输入无效！\n");
        return; 
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }

     Member *curr = *head;
    while(curr) {
        if(curr->id == id) { 
            printf("ID已存在\n"); 
            return; 
        }
        curr = curr->next;
    }

    if (!safeReadString(name, sizeof(name), "姓名: ")) {
        printf("姓名不能为空！\n");
        return;
    }
    
    if (!safeReadString(phone, sizeof(phone), "电话: ")) {
        printf("电话不能为空！\n");
        return;
    }

    Member *newNode = createMemberNode(id, name, phone, points);
    if (newNode) {
        newNode->next = *head;
        *head = newNode;
        printf("会员添加成功。\n");
    }
}

// 显示会员
void displayMembers(const Member *head) {
    if (!head) { printf("无会员数据。\n"); return; }
    printf("\n%-10s %-20s %-20s %-10s\n", "ID", "姓名", "电话", "积分");
    printf("----------------------------------------------------\n");
    const Member *curr = head;
    while (curr) {
        printf("%-10d %-20s %-20s %-10.2f\n", curr->id, curr->name, curr->phone, curr->points);
        curr = curr->next;
    }
}

// 用户购买商品
void userBuyProduct(Product **head, SalesRecord *records, int *salesCount, int *nextRecordId) {
    if (*head == NULL) {
        printf("暂无商品可售。\n");
        return;
    }
    
    if (*salesCount >= MAX_SALES_RECORDS) {
        printf("销售记录已满，无法继续交易。\n");
        return;
    }

    int id, quantity;
    printf("\n--- 购买商品 ---\n");
    
    // 使用安全输入
    int result = safeReadInt(&id, "请输入商品ID: ");
    if (result == 0) { 
        printf("输入无效！\n");
        return; 
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }

    Product *p = findNodeById(*head, id);
    if (!p) {
        printf("商品不存在。\n");
        return;
    }

    printf("商品: %s, 价格: %.2f, 库存: %d\n", p->name, p->price, p->stock);
    
    result = safeReadInt(&quantity, "请输入购买数量: ");
    if (result == 0 || quantity <= 0) {
        printf("输入无效，数量必须为正整数。\n");
        return;
    }
    if (result == -1) {
        printf("已取消操作。\n");
        return;
    }

    if (quantity > p->stock) {
        printf("库存不足！当前库存: %d\n", p->stock);
        return;
    }

    // 扣减库存
    p->stock -= quantity;
    double total = p->price * quantity;
    printf("购买成功！总价: %.2f\n", total);

    // 记录销售
    SalesRecord *rec = &records[*salesCount];
    rec->recordId = (*nextRecordId)++;
    rec->productId = p->id;
    strncpy(rec->productName, p->name, sizeof(rec->productName) - 1);
    rec->productName[sizeof(rec->productName) - 1] = '\0';
    rec->quantity = quantity;
    rec->unitPrice = p->price;
    rec->totalPrice = total;
    rec->timestamp = time(NULL);
    
    (*salesCount)++;
    
    saveProducts(*head); // 保存更新后的库存
}

// 保存销售记录
// 修复：添加版本号控制，防止数据结构变化导致的数据错位
void saveSalesToFile(const SalesRecord *records, int count) {
    FILE *fp = fopen(SALES_FILE_PATH, "wb");
    if (!fp) {
        printf("错误：无法打开销售记录文件进行保存。\n");
        return;
    }
    
    // 写入版本号
    int version = 1;
    fwrite(&version, sizeof(int), 1, fp);
    
    fwrite(&count, sizeof(int), 1, fp);
    fwrite(records, sizeof(SalesRecord), count, fp);
    fclose(fp);
}

// 加载销售记录
// 修复：添加版本号校验和兼容性处理
int loadSalesFromFile(SalesRecord *records) {
    FILE *fp = fopen(SALES_FILE_PATH, "rb");
    if (!fp) {
        return 0;
    }
    
    // 读取并校验版本号
    int version;
    if (fread(&version, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        printf("警告：销售记录文件损坏或为空。\n");
        return 0;
    }
    
    if (version != 1) {
        fclose(fp);
        printf("警告：检测到不兼容的销售记录文件格式 (Version: %d)。\n", version);
        printf("请删除 '%s' 文件后重新启动系统。\n", SALES_FILE_PATH);
        return 0;
    }
    
    int count;
    if (fread(&count, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        return 0;
    }
    
    if (count < 0 || count > MAX_SALES_RECORDS) {
        fclose(fp);
        printf("警告：销售记录数量异常 (%d)，将重置。\n", count);
        return 0;
    }
    
    if (count > 0) {
        fread(records, sizeof(SalesRecord), count, fp);
    }
    
    fclose(fp);
    return count;
}
