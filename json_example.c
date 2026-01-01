#include <stdio.h>
#include <stdint.h>
#include "Work4.h"

// 示例JSON数据
const char* sample_json = "{\"name\":\"John Smith\",\"age\":35,\"city\":\"New York\",\"isStudent\":false,\"spouse\":null,\"height\":59,\"weight\":75}";

int main() {
    // 分配内存用于JSON解析
    K_Json_rule_file json_obj;
    K_Json_Value_Short json_value;
    uint8_t output_buffer[64];
    
    // 初始化JSON对象
    json_obj = K_Json_Create(0, (uint8_t*)sample_json, 256);
    
    // 创建值结构体
    json_value = K_Json_Create_S(output_buffer, sizeof(output_buffer));
    
    // 解析JSON
    KSC_Error err = K_Json_Write_t(&json_obj);
    if (err != KSC_OK1) {
        printf("JSON解析失败,错误代码: %d\n", err);
        return -1;
    }
    
    printf("JSON解析成功!\n");
    printf("原始JSON: %s\n\n", sample_json);
    
    // 获取并显示各个值
    printf("=== 解析结果 ===\n");
    
    // 获取字符串值
    K_Json_Update(&json_obj, &json_value, "name");
    printf("姓名 (字符串): %s\n", json_value.StringValue);
    
    K_Json_Update(&json_obj, &json_value, "city");
    printf("城市 (字符串): %s\n", json_value.StringValue);
    
    // 获取数字值
    K_Json_Update(&json_obj, &json_value, "age");
    printf("年龄 (整数): %d\n", json_value.IntValue);
    // uint32_t i1= K_Json_Hash2("weight");
    // uint32_t i2= K_Json_Hash2("height");
    // printf("weight,height:%08X??%08X\n",i1,i2);
    // uint32_t i3= K_Json_Hash1("height");
    // printf("height:%08X\n",i3);
    K_Json_Update(&json_obj, &json_value, "height");
    printf("身高 (数字): %d\n", json_value.IntValue);
    
    K_Json_Update(&json_obj, &json_value, "weight");
    printf("体重 (整数): %d\n", json_value.IntValue);
    
    // 获取布尔值
    K_Json_Update(&json_obj, &json_value, "isStudent");
    printf("是否学生 (布尔): %s\n", json_value.IntValue ? "true" : "false");
    
    K_Json_Update(&json_obj, &json_value, "hasDegree");
    printf("是否有学位 (布尔): %s\n", json_value.IntValue ? "true" : "false");
    
    // 获取null值
    K_Json_Update(&json_obj, &json_value, "spouse");
    printf("配偶 (Null): %s\n", json_value.StringValue ? (char*)json_value.StringValue : "null");
    
    return 0;
}