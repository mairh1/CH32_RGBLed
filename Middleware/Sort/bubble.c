#include "bubble.h"



/**
 * @brief 冒泡排序 - 整数升序版本（实现）
 *
 * @param arr 指向整数数组的指针
 * @param n 数组元素个数
 */
void bubble_sort_int(int arr[], int n) {
    int i, j, temp;

    // 外层循环控制排序轮数
    for (i = 0; i < n - 1; i++) {
        // 内层循环进行相邻元素比较和交换
        for (j = 0; j < n - 1 - i; j++) {
            // 如果前一个元素大于后一个元素，则交换
            if (arr[j] > arr[j + 1]) {
                // 交换元素
                temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

/**
 * @brief 冒泡排序 - 整数降序版本（实现）
 *
 * @param arr 指向整数数组的指针
 * @param n 数组元素个数
 */
void bubble_sort_int_desc(int arr[], int n) {
    int i, j, temp;

    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            // 如果前一个元素小于后一个元素，则交换（降序）
            if (arr[j] < arr[j + 1]) {
                temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

/**
 * @brief 冒泡排序 - 无符号32位整数升序版本（实现）
 *
 * @param arr 指向无符号32位整数数组的指针
 * @param n 数组元素个数
 */
void bubble_sort_uint32(uint32_t arr[], int n) {
    int i, j;
    uint32_t temp;

    for (i = 0; i < n - 1; i++) {
        for (j = 0; j < n - 1 - i; j++) {
            if (arr[j] > arr[j + 1]) {
                temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
            }
        }
    }
}

/**
 * @brief 冒泡排序 - 整数升序版本（优化版）实现
 *
 * @param arr 指向整数数组的指针
 * @param n 数组元素个数
 */
void bubble_sort_int_optimized(int arr[], int n) {
    int i, j, temp;
    int swapped;  // 交换标志

    for (i = 0; i < n - 1; i++) {
        swapped = 0;  // 每轮开始时重置标志

        for (j = 0; j < n - 1 - i; j++) {
            if (arr[j] > arr[j + 1]) {
                // 交换元素
                temp = arr[j];
                arr[j] = arr[j + 1];
                arr[j + 1] = temp;
                swapped = 1;  // 标记发生了交换
            }
        }

        // 如果本轮没有交换，说明数组已有序，提前结束
        if (swapped == 0) {
            break;
        }
    }
}