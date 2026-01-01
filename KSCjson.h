#ifndef __WORK4_H
#define __WORK4_H

#include <stdint.h>

#define MAX_JSON_ADDRESS_LENGTH 1024
#define MAX_JSON_INDEX_LENGTH 31
#define MAX_JSON_STRING_LENGTH 63

#define Hash1bitMask 0x001F

// 32位索引位码
/* |bit31|bit30|bit29|bit28|bit27|bit26|bit25|bit24|bit23|bit22|bit21|bit20|bit19|bit18|bit17|bit16|
 * | Y/N |      值类型      |null                   |新哈希值                                       |
 * |bit15|bit14|bit13|bit12|bit11|bit10|bit9 |bit8 |bit7 |bit6 |bit5 |bit4 |bit3 |bit2 |bit1 |bit0|
 * |null |Length:1~31,信息长度          |  Adddress:0~1023,地址                           |
 */
#define _KJT__INDEX uint32_t

//json文本解析
//状态机
/*|bit7 |bit6|bit5 |bit4 |bit3|bit2|bit1|bit0|
  |KeyorValS/E     |ValueMode      |  0 |  0 |*/
#define  _KJT__STATE uint8_t

//状态机预定义
#define KJT__KSTART      (0<<5)
#define KJT__KIN         (1<<5)
#define KJT__KEND        (2<<5)
#define KJT__VSTART      (3<<5)
#define KJT__VIN         (4<<5)
#define KJT__VEND        (5<<5)
//这是光标所处状态掩码，每次修改就是+0x40
#define KJT__KVMODE      (7<<5)

//值类型标志位
#define KJT__VALUE_ARRAY      (7<<2)    //数组
#define KJT__VALUE_ELE        (6<<2)    //对象
#define KJT__VALUE_STR        (5<<2)    //字符串
#define KJT__VALUE_INT        (4<<2)    //数字
#define KJT__VALUE_BOOL       (3<<2)    //布尔值
#define KJT__VALUE_NULL       (1<<2)    //空指针
//值掩码
#define KJT__VALUE_TYPE       (7<<2)

//设置值类型
#define VAL_SET_TYPE(x,y) ((x) = ((x)&~KJT__VALUE_TYPE)|(y))
//获取值类型
#define VAL_GET_TYPE(x) (((x)&KJT__VALUE_TYPE)>>2)

//索引值结构体
/* Index:索引值
 * IntValue:整数值
 * StringValue:字符串值(地址由用户提供)
 * MaxLength:字符串最大长度
 * Type:值类型(1:空指针,3:布尔值,4:数字,5:字符串,6:对象,7:数组)
 * Length:字符串长度
 *
 */
typedef struct {
    _KJT__INDEX Index;
    uint32_t IntValue;
    uint8_t* StringValue;
    uint16_t MAX_Length;
    uint8_t Type;
    uint8_t Length;    
} K_Json_Value_Short;

//获取索引类型
#define INDEX_GET_TYPE(x) (((x)>>28)&0x07)

typedef enum KSC_Error{
    KSC_OK1 = 0,
    KSC_ERR_UNFAIRTYPE = 1,
    KSC_ERR_STOP = 2,
    KSC_ERR_NOTYPE_TFN = 3,
    KSC_ERR_NOTYPE_INT = 4,
    KSC_ERR_NOTYPE_LESS =5,
    KSC_ERR_STATE = 6,
    KSC_ERR_LESSLENGTH =7
} KSC_Error;

//JSON文件
/* @param Json_Address: JSON数据表的地址
 * @param Json_file_name: JSON文件名
 * @param Json_Index_pair_list: JSON数据索引数组32位 @param (Json_key: 键索引 @param Json_value: 值索引)
 * @param Json_Address_length: JSON数据表长度
 * @param Json_mode: 默认0
 */
typedef struct {
    uint8_t* Json_Address;
    const char* Json_file_name;
    _KJT__INDEX Json_Index_list[MAX_JSON_INDEX_LENGTH];
    uint16_t Json_Address_Length;
    uint8_t Json_mode;
} K_Json_rule_file;

// 函数声明
K_Json_rule_file K_Json_Create(uint8_t Mode, uint8_t* Address, uint16_t Address_length);
uint8_t K_Json_KV_Count(K_Json_rule_file* kj);
uint32_t K_Json_Hash1(const char* str);
uint8_t* K_Json_Index_GetString(K_Json_rule_file* kj, const char* Key, uint8_t* output_buffer);
uint32_t K_Json_Index_GetInt(K_Json_rule_file* kj, const char* Key);
void K_J_C_BUF(uint8_t* buffer, uint8_t count);
K_Json_Value_Short K_Json_Create_S(uint8_t* Buffer, uint16_t MAX_Length);
K_Json_Value_Short* K_Json_Update(K_Json_rule_file* kj, K_Json_Value_Short* kvs, const char* Key);
uint8_t K_Json_Type_Check(const char* Buffer, uint8_t Buffer_Length, uint8_t Type);
KSC_Error K_Json_Write_t(K_Json_rule_file* kj);
uint32_t K_Json_Hash2(const char* key);
uint32_t K_Json_Hash3(const char* key);

// // 测试用JSON数据
// const char* jf2 = "{\
// \"user\": {\
// \"id\": \"12345\",\
// \"profile\": {\
// \"basic_info\": {\
// \"name\": \"John \\\"The\\\" Doe\",\
// \"age\": \"30\",\
// \"email\": \"john.doe@example.com\"\
// },\
// \"preferences\": {\
// \"theme\": \"dark\",\
// \"notifications\": \"true\"\
// }\
// },\
// \"addresses\": [\
// {\
// \"type\": \"home\",\
// \"street\": \"123 \\\"Main\\\" Street\",\
// \"city\": \"New York\"\
// },\
// {\
// \"type\": \"work\", \
// \"street\": \"456 \\\"Business\\\" Ave\",\
// \"city\": \"Boston\"\
// }\
// ]\
// },\
// \"metadata\": {\
// \"version\": \"1.0\",\
// \"created_at\": \"2024-01-15T10:30:00Z\",\
// \"tags\": [\"user\", \"premium\", \"verified\"]\
// },\
// \"user\": {\
// \"status\": \"active\",\
// \"last_login\": \"2024-01-20T08:45:12Z\"\
// }\
// }";

#endif