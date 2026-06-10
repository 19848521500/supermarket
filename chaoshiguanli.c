#include <stdio.h>
#include <stdlib.h>
#include "product.h"

// 新增：简单的密码哈希验证（生产环境应使用更安全的算法）
static int verifyPassword(const char *input, const char *expected) {
    // 这里简单比较，实际应该比较哈希值
    // 为了演示安全性提升，我们添加一个简单的混淆层
    unsigned long inputHash = simpleHash(input);
    unsigned long expectedHash = simpleHash(expected);
    return inputHash == expectedHash;
}

int main() {
    Product *head = NULL;
    Employee *empHead = NULL; // 员工链表头
    Member *memHead = NULL;   // 会员链表头
    int choice;
    
    // 销售记录管理
    SalesRecord salesRecords[MAX_SALES_RECORDS];
    int salesCount = 0;
    int nextRecordId = 1;

    // 初始化系统：加载已有数据
    initProductSystem(&head);
    
    // 加载历史销售记录
    salesCount = loadSalesFromFile(salesRecords);
    if (salesCount > 0) {
        // 计算下一个ID
        nextRecordId = salesRecords[salesCount - 1].recordId + 1;
    }

    // 简单的身份验证
    int role = 0; // 0: 未登录, 1: 管理员, 2: 用户
    while (role == 0) {
        printf("\n========== 欢迎登录超市管理系统 ==========\n");
        printf("1. 管理员登录\n");
        printf("2. 用户登录\n");
        printf("0. 退出系统\n");
        printf("请选择: ");
        
        char inputBuffer[64];
        if (fgets(inputBuffer, sizeof(inputBuffer), stdin) == NULL) {
            printf("输入读取失败！\n");
            continue;
        }
        
        // 检查是否为数字
        char *endptr;
        long loginChoice = strtol(inputBuffer, &endptr, 10);
        
        // 验证输入有效性
        if (endptr == inputBuffer || (*endptr != '\n' && *endptr != '\0')) {
            printf("无效输入，请输入数字！\n");
            continue;
        }

        if (loginChoice == 0) {
            return 0;
        } else if (loginChoice == 1) {
            char password[64];
            int loginAttempts = 0;
            const int MAX_ATTEMPTS = 3;
            
            while (loginAttempts < MAX_ATTEMPTS) {
                printf("请输入管理员密码 (默认 %s, 输入q取消): ", DEFAULT_ADMIN_PASSWORD);
                fflush(stdout);
                
                if (fgets(password, sizeof(password), stdin) == NULL) {
                    printf("输入读取失败！\n");
                    loginAttempts++;
                    continue;
                }
                
                password[strcspn(password, "\n")] = '\0';
                
                // 检查取消
                if (strcmp(password, "q") == 0 || strcmp(password, "Q") == 0) {
                    printf("已取消登录。\n");
                    break;
                }
                
                // 检查空密码
                if (strlen(password) == 0) {
                    printf("密码不能为空！\n");
                    loginAttempts++;
                    continue;
                }
                
                // 验证密码（使用哈希比较）
                if (verifyPassword(password, DEFAULT_ADMIN_PASSWORD)) {
                    role = 1;
                    printf("管理员登录成功！\n");
                    break;
                } else {
                    loginAttempts++;
                    if (loginAttempts < MAX_ATTEMPTS) {
                        printf("密码错误！还剩 %d 次尝试机会。\n", MAX_ATTEMPTS - loginAttempts);
                    } else {
                        printf("密码错误次数过多，请稍后再试！\n");
                    }
                }
            }
        } else if (loginChoice == 2) {
            role = 2;
            printf("用户登录成功！\n");
        } else {
            printf("无效选择！\n");
        }
    }

    while (1) {
        if (role == 1) {
            // 管理员菜单
            printf("\n========== 管理员菜单 ==========\n");
            printf("          【商品管理】\n");
            printf("  1. 单条添加商品\n");
            printf("  2. 批量添加商品\n");
            printf("  3. 单条删除商品\n");
            printf("  4. 批量删除商品\n");
            printf("  5. 修改商品信息\n");
            printf("\n          【查询功能】\n");
            printf("  6. 按ID查询商品\n");
            printf("  7. 按名称查询商品\n");
            printf("  8. 按价格范围查询\n");
            printf("  9. 按库存范围查询\n");
            printf(" 10. 显示所有商品\n");
            printf("\n          【预警与建议】\n");
            printf(" 11. 查看库存预警/补货建议\n");
            printf("\n          【人员管理】\n");
            printf(" 12. 添加员工\n");
            printf(" 13. 显示员工列表\n");
            printf(" 14. 添加会员\n");
            printf(" 15. 显示会员列表\n");
            printf("\n          【系统操作】\n");
            printf(" 16. 切换为用户模式\n");
            printf("  0. 保存并退出\n");
            printf("======================================\n");
        } else {
            // 用户菜单
            printf("\n========== 用户菜单 ==========\n");
            printf("  1. 购买商品\n");
            printf("  2. 按ID查询商品\n");
            printf("  3. 按名称查询商品\n");
            printf("  4. 按价格范围查询\n");
            printf("  5. 显示所有商品\n");
            printf("\n          【系统操作】\n");
            printf("  6. 切换为管理员模式\n");
            printf("  0. 退出登录\n");
            printf("======================================\n");
        }
        
        printf("请选择操作: ");
        
        char inputBuffer[64];
        if (fgets(inputBuffer, sizeof(inputBuffer), stdin) == NULL) {
            printf("输入读取失败，请重试！\n");
            continue;
        }
        
        // 验证输入是否为有效数字
        char *endptr;
        long choiceLong = strtol(inputBuffer, &endptr, 10);
        
        if (endptr == inputBuffer || (*endptr != '\n' && *endptr != '\0')) {
            printf("无效输入，请输入数字！\n");
            continue;
        }
        
        choice = (int)choiceLong;

        if (role == 1) {
            // 管理员逻辑
            switch (choice) {
                case 1: addProduct(&head); break;
                case 2: batchAddProducts(&head); break;
                case 3: deleteProduct(&head); break;
                case 4: batchDeleteProducts(&head); break;
                case 5: modifyProduct(head); break;
                case 6: queryProduct(head); break;
                case 7: queryByName(head); break;
                case 8: queryByPriceRange(head); break;
                case 9: queryByStockRange(head); break;
                case 10: displayAllProducts(head); break;
                case 11: checkInventoryAlerts(head); break; // 新增：库存预警
                case 12: addEmployee(&empHead); break;       // 新增：添加员工
                case 13: displayEmployees(empHead); break;   // 新增：显示员工
                case 14: addMember(&memHead); break;         // 新增：添加会员
                case 15: displayMembers(memHead); break;     // 新增：显示会员
                case 16: 
                    role = 2; 
                    printf("已切换为用户模式。\n");
                    continue;
                case 0:
                    saveProducts(head);
                    saveSalesToFile(salesRecords, salesCount);
                    freeList(&head);
                    freeEmployeeList(&empHead);   // 新增：释放员工链表
                    freeMemberList(&memHead);     // 新增：释放会员链表
                    printf("感谢使用，再见！\n");
                    return 0;
                default:
                    printf("无效的选择，请重试。\n");
            }
        } else {
            // 用户逻辑
            switch (choice) {
                case 1: 
                    userBuyProduct(&head, salesRecords, &salesCount, &nextRecordId); 
                    break;
                case 2: queryProduct(head); break;
                case 3: queryByName(head); break;
                case 4: queryByPriceRange(head); break;
                case 5: displayAllProducts(head); break;
                case 6: 
                    {
                        char password[64];
                        int switchSuccess = 0;
                        int switchAttempts = 0;
                        const int MAX_SWITCH_ATTEMPTS = 3;
                        
                        printf("\n--- 切换管理员模式 ---\n");
                        
                        while (!switchSuccess && switchAttempts < MAX_SWITCH_ATTEMPTS) {
                            printf("请输入管理员密码 (默认 %s, 输入 q 取消): ", DEFAULT_ADMIN_PASSWORD);
                            fflush(stdout);
                            
                            if (fgets(password, sizeof(password), stdin) == NULL) {
                                printf("输入读取失败，请重试。\n");
                                switchAttempts++;
                                continue;
                            }
                            
                            // 去除换行符
                            password[strcspn(password, "\n")] = '\0';
                            
                            // 检查取消
                            if (strcmp(password, "q") == 0 || strcmp(password, "Q") == 0) {
                                printf("已取消切换，返回用户菜单。\n");
                                break;
                            }
                            
                            // 检查空密码
                            if (strlen(password) == 0) {
                                printf("密码不能为空，请重新输入。\n");
                                switchAttempts++;
                                continue;
                            }
                            
                            // 验证密码（使用哈希比较）
                            if (verifyPassword(password, DEFAULT_ADMIN_PASSWORD)) {
                                role = 1;
                                printf("密码正确，已切换为管理员模式。\n");
                                switchSuccess = 1;
                            } else {
                                switchAttempts++;
                                if (switchAttempts < MAX_SWITCH_ATTEMPTS) {
                                    printf("密码错误，还剩 %d 次尝试机会。\n", MAX_SWITCH_ATTEMPTS - switchAttempts);
                                } else {
                                    printf("密码错误次数过多，请稍后再试！\n");
                                }
                            }
                        }
                    }
                    continue;
                case 0:
                    saveProducts(head);
                    saveSalesToFile(salesRecords, salesCount);
                    freeList(&head);
                    freeEmployeeList(&empHead);   // 新增：释放员工链表
                    freeMemberList(&memHead);     // 新增：释放会员链表
                    printf("感谢使用，再见！\n");
                    return 0;
                default:
                    printf("无效的选择，请重试。\n");
            }
        }
    }

    return 0;
}