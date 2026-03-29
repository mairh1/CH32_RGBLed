#ifndef BUBBLE_H
#define BUBBLE_H

#include "main.h"


/**
 * @brief 冒泡排序 - 整数升序版本
 *
 * 通过相邻元素比较和交换，将整数数组按升序排列
 *
 * @param arr 指向整数数组的指针
 * @param n 数组元素个数
 *
 * @note
 * - 时间复杂度：O(n?)
 * - 空间复杂度：O(1)
 * - 适用于小规模数据排序（建议n < 100）
 * - 会修改原始数组
 *
 * @example
 * @code
 * int data[] = {5, 2, 8, 1, 9};
 * bubble_sort_int(data, 5);
 * // data现在为 {1, 2, 5, 8, 9}
 * @endcode
 */
void bubble_sort_int(int arr[], int n);

/**
 * @brief 冒泡排序 - 无符号32位整数升序版本
 *
 * 通过相邻元素比较和交换，将无符号32位整数数组按升序排列
 *
 * @param arr 指向无符号32位整数数组的指针
 * @param n 数组元素个数
 *
 * @note 适用于STM32的uint32_t类型，如定时器计数器值等
 */
void bubble_sort_uint32(uint32_t arr[], int n);

/**
 * @brief 冒泡排序 - 整数降序版本
 *
 * 通过相邻元素比较和交换，将整数数组按降序排列
 *
 * @param arr 指向整数数组的指针
 * @param n 数组元素个数
 *
 * @note 与升序版本仅比较条件不同
 */
void bubble_sort_int_desc(int arr[], int n);

/**
 * @brief 冒泡排序 - 整数升序版本（优化版）
 *
 * 在基础版本上增加了提前终止优化：
 * 如果某一轮没有发生任何交换，说明数组已经有序，提前结束排序
 *
 * @param arr 指向整数数组的指针
 * @param n 数组元素个数
 *
 * @note
 * - 最好情况（数组已有序）：O(n)
 * - 最坏情况（数组逆序）：O(n?)
 * - 平均情况：O(n?)
 *
 * @warning 注意：此优化在某些编译器下可能需要考虑volatile关键字
 */
 void bubble_sort_int_optimized(int arr[], int n);


#endif