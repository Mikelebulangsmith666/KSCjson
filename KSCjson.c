////////////////////////////////////////////////////////////////
/*  program:    JSON解析器
 *  author:     一只瞌睡虫(OneSleepWorm)
 *  version:    V1.0.0
 *  Firstdate:  2025/11/19__0:02
 *  Lastdate:   2025/12/04__21:16
 */
/////////////////////////////////////////////////////////////////
/* V1.0.0 更新；实现了值为字符串，16位整数，bool值，NULL的键值对查询
 *
 */

////////////////////////////////////////////////////////////////

#include "stdio.h"
#include <stdint.h>
#include "Work4.h"

/**
 * 创建JSON对象
 * @param Mode: 默认模式为0
 * @param Address: JSON数据存储地址
 * @param Address_length: JSON数据长度
 * @return: 初始化后的JSON对象
 */
K_Json_rule_file K_Json_Create(uint8_t Mode, uint8_t* Address, uint16_t Address_length){ 
    // 经测试，长度需要补1才可以正常读取
    K_Json_rule_file kj = {Address, 0, {0}, ++Address_length, Mode};
    return kj;
}

/**
 * 计算JSON对象中键值对的数量
 * @param kj: JSON对象指针
 * @return: 键值对数量
 */
uint8_t K_Json_KV_Count(K_Json_rule_file* kj){ 
    uint16_t K_J_Count = 0;
    // 定义状态机变量,-1:对象未开始;0:对象结束;>1:对象开始;
    // 因为json里可能有多个对象，所以第一次进入{从1开始，遇到{则+1，遇到}则-1，直到0，则结束对象扫描，
    int8_t K_J_State =-1;
    // 还得判断是不是字符串
    uint8_t K_J_Is_String = 0;

    uint16_t Length = kj->Json_Address_Length;
    for(uint16_t i = 0; i < Length; i++){
        uint8_t ch = kj->Json_Address[i];
        switch(K_J_State){
            case -1: 
                // 扫描对象开始符
                if(ch == '{'){
                    K_J_State = 1; 
                }
                break;
            case 0:
                return K_J_Count;
                break;
            default: // case 1 and higher
                // 扫描键值对标志符':'或对象开始或结束符
                // 先扫是不是字符串，不是才能继续，否则只能跳过直到找到字符串结束符
                if(K_J_Is_String == 1){
                    // 直到扫出字符串结束符
                    if(ch == '"'){
                        K_J_Is_String = 0;
                    }
                    break;
                }

                if(ch == ':'){
                    K_J_Count++; 
                }else if(ch == '{'){
                    K_J_State++; 
                }else if(ch == '}'){
                    K_J_State--;
                    // 在这里判断是否对象结束防止越位
                    if(K_J_State == 0){
                        return K_J_Count;
                    }
                }else if(ch == '"'){
                    K_J_Is_String = 1;
                }
                break;
        }
    }
    // 数据出错
    return 0;
} 

/**
 * 计算字符串哈希值
 * @param str: 输入字符串
 * @return: 哈希值
 */
// 快速、无乘法、适合 STM32F1 的 32 位字符串哈希
uint32_t K_Json_Hash1(const char* str) {
    uint32_t h = 0x9E3779B9U;  // 非零初始值
    unsigned char c;
    while ((c = (unsigned char)*str++) != 0) {
        h += c;                // 单周期加法
        h ^= (h << 11);
        h ^= (h >> 17);
        h ^= (h << 7);
    }
    return h;
}

//K_Json_Hash_ROR
uint32_t K_Json_Hash3(const char* key) {
    uint32_t hash = 0x9e3779b1U;
    unsigned char c;
    while ((c = (unsigned char)*key++) != 0) {
        hash ^= c;
        hash = (hash >> 13) | (hash << 19);  // ROR by 13 (32-bit)
        hash += 0x6b5d8f1aU;
    }
    return hash;
}
//Jenkins Hash
uint32_t K_Json_Hash2(const char *key) {
    uint32_t hash = 0;
    unsigned char c;
    while ((c=(unsigned char)*key++)!=0) {
        hash += (uint8_t)c;
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    hash += hash << 15;
    return hash;
}

//匹配键值
_KJT__INDEX K_Json_Getvalue(K_Json_rule_file* kj,const char* Kstring){
    //取出桶的索引值
    uint8_t Keylocation = K_Json_Hash1(Kstring)&Hash1bitMask;
    for(uint8_t i =Keylocation;i<MAX_JSON_INDEX_LENGTH;i++){
        uint32_t KeyValue = kj->Json_Index_list[i];
        //printf("键值:%08X\n",KeyValue);
        if(KeyValue>>31){
            if((K_Json_Hash2(Kstring)&0x00FF)==((KeyValue>>16)&0x00FF)){
                //printf("匹配桶%d成功:%s:%08X\n",i,Kstring,KeyValue);
                return KeyValue;
            }else{
                //printf("匹配桶%d但失败了:%02X!=%02X\n",i,K_Json_Hash2(Kstring)&0x00FF,(KeyValue>>16)&0x00FF);
                continue;
            }
        }printf("没有匹配到键值:%08X\n",KeyValue);
        return 0;//找不到
    }return 0;//防止溢出
}


/**
 * 根据键名获取对应的字符串值
 * @param kj: JSON对象指针
 * @param Key: 键名
 * @param output_buffer: 输出缓冲区
 * @return: 字符串值
 */
uint8_t* K_Json_Index_GetString(K_Json_rule_file* kj, const char* Key, uint8_t* output_buffer){ 
    uint32_t K_J_Hash = K_Json_Hash1(Key)&Hash1bitMask;
    // 取出json真实地址
    uint8_t* RAddress = kj->Json_Address;
    // 取出索引数据
    _KJT__INDEX K_J_Index = K_Json_Getvalue(kj,Key);
    uint8_t KLength = (K_J_Index>>10)&Hash1bitMask;
    //printf("Length:%d",KLength);
    // 获取相对地址
    uint16_t KAddress = K_J_Index&0x03FF;
    for(uint8_t i = 0; i < KLength; i++){
        output_buffer[i] = *(RAddress+KAddress+i);
    }
    output_buffer[KLength] = '\0'; // 添加字符串终止符
    return output_buffer;
}

/**
 * 根据键名获取对应的整数值
 * @param kj: JSON对象指针
 * @param Key: 键名
 * @return: 整数值
 */
uint32_t K_Json_Index_GetInt(K_Json_rule_file* kj, const char* Key){ 
    uint32_t K_J_Hash = K_Json_Hash1(Key)&Hash1bitMask;
    uint32_t Fnum = 0;
    // 取出json真实地址
    uint8_t* RAddress = kj->Json_Address;
    // 取出索引数据
    _KJT__INDEX K_J_Index = K_Json_Getvalue(kj,Key);
    uint16_t KAddress = K_J_Index&0x03FF;
    uint8_t KLength = (K_J_Index>>10)&Hash1bitMask;
    uint8_t KCursor = 1;
    uint8_t* RKAddress = RAddress+KAddress;
    
    switch(INDEX_GET_TYPE(K_J_Index)<<2){
        case KJT__VALUE_BOOL:
            if(*(RKAddress) == 't' && *(RKAddress+1) == 'r' 
                && *(RKAddress+2) == 'u' && *(RKAddress+3) == 'e'){
                return 1;
            }else if(*(RKAddress) == 'f' && *(RKAddress+1) == 'a' 
                && *(RKAddress+2) == 'l' && *(RKAddress+3) == 's'&&*(RKAddress+4) == 'e'){
                return 0;
            }
            break;
        case KJT__VALUE_INT:
            for(uint8_t i = KLength; i; i--){
                // 这次要倒序读取，递增一位则乘十倍(字符串转数字).
                Fnum  += ((*(RAddress+KAddress+i-1)-'0')*KCursor);
                KCursor*=10;
            }
            return Fnum;
            break;
        default:
            break;
    }
    return 9999;
}

/**
 * 清空缓冲区
 * @param buffer: 缓冲区指针
 * @param count: 要清空的字节数
 */
void K_J_C_BUF(uint8_t* buffer, uint8_t count){
    if(buffer == NULL || count == 0) return;
    
    for(uint8_t i = 0; i < count; i++){
        buffer[i] = 0;
    }
}

/**
 * 创建JSON值结构体
 * @param Buffer: 字符串值缓冲区
 * @param MAX_Length: 缓冲区最大长度
 * @return: 初始化后的JSON值结构体
 */
K_Json_Value_Short K_Json_Create_S(uint8_t* Buffer, uint16_t MAX_Length){
    return (K_Json_Value_Short){0, 0, Buffer, MAX_Length, 0, 0};
}

//清空值结构体
K_Json_Value_Short K_Json_Clear_S(K_Json_Value_Short* kvs){
    kvs->Index = 0;
    kvs->IntValue = 0;
    kvs->Length = 0;
    kvs->Type = 0;
    return *kvs;
}

/**
 * 更新值结构体
 * @param kj: JSON对象指针
 * @param kvs: JSON值结构体指针
 * @param Key: 键名
 * @return: 更新后的JSON值结构体指针
 */
K_Json_Value_Short* K_Json_Update(K_Json_rule_file* kj, K_Json_Value_Short* kvs, const char* Key){
    K_J_C_BUF(kvs->StringValue, kvs->MAX_Length);
    K_Json_Clear_S(kvs);
    uint32_t K_J_Hash = K_Json_Hash1(Key)&Hash1bitMask;
    // 取出json真实地址
    uint8_t* RAddress = kj->Json_Address;
    // 取出索引数据
    _KJT__INDEX K_J_Index = K_Json_Getvalue(kj,Key);
    uint16_t KAddress = K_J_Index&0x03FF;
    uint8_t KLength = K_J_Index>>10;
    uint8_t* RKAddress = RAddress+KAddress;
    
    // 判断值类型
    switch(INDEX_GET_TYPE(K_J_Index)<<2){
        case KJT__VALUE_STR:
            kvs->StringValue = K_Json_Index_GetString(kj, Key, kvs->StringValue);
            break;
        case KJT__VALUE_INT:
            kvs->IntValue = K_Json_Index_GetInt(kj, Key);
            break;
        case KJT__VALUE_BOOL:
            if(*(RKAddress) == 't' && *(RKAddress+1) == 'r' 
                    && *(RKAddress+2) == 'u' && *(RKAddress+3) == 'e'){
                kvs->Type = KJT__VALUE_BOOL;
                kvs->IntValue = 1;
            }else if(*(RKAddress) == 'f' && *(RKAddress+1) == 'a' 
                && *(RKAddress+2) == 'l' && *(RKAddress+3) == 's'&&*(RKAddress+4) == 'e'){
                kvs->Type = KJT__VALUE_BOOL;
                kvs->IntValue = 0;
            }
            break;
        case KJT__VALUE_NULL:
            kvs->Type = KJT__VALUE_NULL;
            kvs->StringValue = NULL;
            break; 
        default:
            break;
    }
    return kvs;
}

/**
 * 类型可行性验证
 * @param Buffer: 缓冲区
 * @param Buffer_Length: 缓冲区长度
 * @param Type: 待验证类型
 * @return: 0: 符合要求; 1: 不符合要求
 */
uint8_t K_Json_Type_Check(const char* Buffer, uint8_t Buffer_Length, uint8_t Type){ 
    switch(Type&KJT__VALUE_TYPE){
        case KJT__VALUE_ARRAY:  // 暂不处理
        case KJT__VALUE_ELE:    // 暂不处理
        case KJT__VALUE_STR:
            return 0;           // 必过

        case KJT__VALUE_INT:    // 判断是否为数字
            for(uint8_t i = 0; i < Buffer_Length; i++){
                if(Buffer[i] >= '0' && Buffer[i] <= '9'){
                    return 0;
                }
            }  
            return 1;
            
        case KJT__VALUE_BOOL:
            if(Buffer_Length == 5 && Buffer[0] == 'f' && Buffer[1] == 'a' 
                && Buffer[2] == 'l' && Buffer[3] == 's' && Buffer[4] == 'e'){
                return 0;
            } else if(Buffer_Length == 4 && Buffer[0] == 't' && Buffer[1] == 'r' 
                && Buffer[2] == 'u' && Buffer[3] == 'e'){
                return 0;
            } 
            return 1;
            
        case KJT__VALUE_NULL:
            if(Buffer_Length == 4 && Buffer[0] == 'n' && Buffer[1] == 'u' 
                && Buffer[2] == 'l' && Buffer[3] == 'l'){
                return 0;
            } 
            return 1;
            
        default:
            return 1;
    }
}
//赋值桶值
uint8_t K_Json_updatevalue(K_Json_rule_file* kj,_KJT__INDEX Value,const char* Kstring){
    //取出桶的索引值
    uint8_t Keylocation = K_Json_Hash1(Kstring)&Hash1bitMask;
    //printf("哈希桶值为%02X___",Keylocation);
    for(uint8_t i =Keylocation;i<MAX_JSON_INDEX_LENGTH;i++){
        uint32_t KeyValue = kj->Json_Index_list[i];
        if(KeyValue>>31){
            if((KeyValue>>16)&0xFF==K_Json_Hash2(Kstring)&0xFF){
                //同个键，直接覆盖
                kj->Json_Index_list[i] = (1<<31)|((K_Json_Hash2(Kstring)&0xFF)<<16)|Value;
                return 0;
            }
            continue;//否则，跳过已使用的桶
        }else{
            //直接赋值空桶
            kj->Json_Index_list[i] = (1<<31)|((K_Json_Hash2(Kstring)&0xFF)<<16)|Value;
            //printf("%s已写入新桶%d:%08X\n",Kstring,i,(1<<31)|((K_Json_Hash2(Kstring)&0xFF)<<16)|Value);
            return 0;
        }
        printf("找不到空桶\n");
        return 1;//找不到
    }return 2;//防止溢出
}


/* 写入详细方法:
 * 0.首先,json文本会出现无用的:空格(,转义字符)，需要将无用的空格和转义字符去除(0x20,0x92)
 * 1.首先,json的键一定是字符串，所以会被引号包裹，因此识别'"'即0x22为字符串开始符和结束符
 * 2.然后,json的键与值之间用冒号隔开，因此识别':'即0x3A为值开始符
 * 3.1  ,json的值可能是字符串，数字，布尔值，null，因此识别'"'即0x22为字符串开始符和结束符
 * 3.2  ,json的值可能是数组，对象，因此识别'{'和为对象/数组开始符，识别'}'为结束符
 * 4.最后,键值对之间用逗号隔开，因此识别','为结束符。若键值对后面没有逗号，则json解析结束.
 */

//写入JSON文件
/*  @param kj: JSON对象       
    @param Jsontext: JSON文件文本内容
    @param Jsontext_length: JSON文件文本长度*/
KSC_Error K_Json_Write_t(K_Json_rule_file* kj){ 
    // 因为json里可能有多个对象，所以第一次进入{从1开始，遇到{则+1，遇到}则-1，直到0，则结束对象扫描，
    int8_t K_J_Start =-1;
    _KJT__STATE K_J_State =KJT__KSTART|KJT__VALUE_NULL;

    // 字符串缓冲区
    char KString[MAX_JSON_STRING_LENGTH]={0};
    char VString[MAX_JSON_STRING_LENGTH]={0};
    // 字符串长度
    uint16_t KCount = 0;
    uint16_t VCount = 0;
    // 字符串地址
    uint16_t KAddress = 0;
    uint16_t VAddress = 0;
    uint16_t Length = kj->Json_Address_Length;
    // 扫描json字符串
    for(uint16_t i = 0; i < Length; i++){
        uint8_t ch = kj->Json_Address[i];
        switch(K_J_Start){
            // 启动
            case -1: 
                // 扫描对象开始符
                if(ch == '{'){
                    K_J_Start = 1; 
                }
                break;
            case 0:
                return KSC_OK1;
                break;
            default: // case 1 and higher
                // 扫描是不是字符串，不是的话门头就大了
                switch (K_J_State&KJT__KVMODE ){
                    case KJT__KSTART:  // 只扫键值对开始符，清空键缓冲区
                        switch (ch){
                            case '"': 
                                K_J_State += 1<<5;
                                K_J_C_BUF((uint8_t*)KString, KCount);
                                KCount=0;
                                break;
                            default:
                                break;
                        }
                        break;

                    case KJT__KIN:  // 填充字符
                        KAddress=i;
                        switch (ch){
                            case '"': 
                                K_J_State += 1<<5;
                                break;
                            default:
                                KString[KCount]=ch;
                                KCount++;
                                break;
                        }
                        break;
                    
                    case KJT__KEND:  // 扫描键值对结束符，清空值缓冲区
                        switch (ch){
                            case ':': 
                                K_J_State += 1<<5;
                                K_J_C_BUF((uint8_t*)VString, VCount);
                                VCount=0;
                                break;
                            default:
                                break;
                        }
                        break;

                    case KJT__VSTART:  // 扫描值的各种开始符
                        switch (ch){
                            case ' ': case '\t':case '\n':case '\r':
                                break;
                            case '"': 
                                K_J_State += 1<<5;
                                K_J_State=VAL_SET_TYPE(K_J_State, KJT__VALUE_STR);
                                VAddress=i+1;
                                break;
                            case 't': 
                                K_J_State += 1<<5;
                                K_J_State=VAL_SET_TYPE(K_J_State, KJT__VALUE_BOOL);
                                VString[VCount]=ch;
                                VCount++;
                                VAddress=i;
                                break;
                            case 'f': 
                                K_J_State += 1<<5;
                                K_J_State=VAL_SET_TYPE(K_J_State, KJT__VALUE_BOOL);
                                VString[VCount]=ch;
                                VCount++;
                                VAddress=i;
                                break;
                            case 'n': 
                                K_J_State += 1<<5;
                                K_J_State=VAL_SET_TYPE(K_J_State, KJT__VALUE_NULL);
                                VString[VCount]=ch;
                                VCount++;
                                VAddress=i;
                                break;
                            case '0': case '1': case '2': case '3': case '4':case '5':
                            case '6': case '7': case '8': case '9':case '-': case '.':
                                K_J_State += 1<<5;
                                K_J_State=(K_J_State&(~KJT__VALUE_TYPE))|KJT__VALUE_INT;
                                VAddress=i;
                                VString[VCount]=ch;
                                VCount++;
                                break;
                            // 数组，对象太难了，搁着
                            // case '{': K_J_State += 1<<5;K_J_C_BUF(VString,VCount);break;
                            // case '[': K_J_State += 1<<5;break;
                            default: 
                                return KSC_ERR_NOTYPE_LESS;  // 出错
                        }
                        break;
                        
                    case KJT__VIN:
                        // 判断是否值类型是字符串 
                        if((K_J_State&KJT__VALUE_STR)==KJT__VALUE_STR){
                            // 找到字符串结束符
                            switch (ch){
                                case '"': 
                                    K_J_State += 1<<5;
                                    if(K_Json_Type_Check(VString, VCount, K_J_State)){
                                        return KSC_ERR_UNFAIRTYPE;
                                    }else{
                                        //uint8_t Temp_index = K_Json_Hash1(KString)&0x1F;
                                        K_Json_updatevalue(kj,((VAL_GET_TYPE(K_J_State)<<28)|(VCount<<10)|VAddress),KString);
                                        //kj->Json_Index_list[Temp_index]=((VAL_GET_TYPE(K_J_State)<<28)|(VCount<<10)|VAddress);
                                    }
                                    break;
                                default:
                                    VString[VCount]=ch;
                                    VCount++;
                                    break;
                            }
                        }else if((K_J_State&KJT__VALUE_INT)==KJT__VALUE_INT||
                        (K_J_State&KJT__VALUE_BOOL)==KJT__VALUE_BOOL||
                        (K_J_State&KJT__VALUE_NULL)==KJT__VALUE_NULL){
                            // 在这里，因为数字和bool值和null没有终止符，所以需要扫描任何可能异常终止的字符
                            // 这里采用穿透的方式，每一层终止符，最后都会索引值写入，但状态机不可回退，权宜之计
                            
                            switch (ch){
                                case '}': 
                                    K_J_Start --;
                                case ' ': case '\t':case '\n':case '\r': 
                                    K_J_State += 1<<5;
                                case ',': 
                                    K_J_State&=(~KJT__KVMODE);
                                    if(K_Json_Type_Check(VString, VCount, K_J_State)){
                                        return KSC_ERR_UNFAIRTYPE;
                                    }else{
                                        //uint8_t Temp_index = K_Json_Hash1(KString)&0x1F;
                                        //kj->Json_Index_list[Temp_index]=((VAL_GET_TYPE(K_J_State)<<28)|(VCount<<10)|VAddress);
                                        K_Json_updatevalue(kj,((VAL_GET_TYPE(K_J_State)<<28)|(VCount<<10)|VAddress),KString);
                                    }
                                    break;
                                default:
                                    VString[VCount]=ch;
                                    VCount++;
                                    break;
                            } 
                        }else if(K_J_State&KJT__VALUE_ARRAY==KJT__VALUE_ARRAY||
                        K_J_State&KJT__VALUE_ELE==KJT__VALUE_ELE){
                            // 好难处理，搁着
                            break;
                        }
                        break;
                    
                    case KJT__VEND:
                        switch (ch){
                            // 扫描键值对结束符,然后进行类型可行性验证
                            case ',': 
                                K_J_State&=(~KJT__KVMODE);
                                break;
                            case '}': 
                                K_J_Start --;
                                break;
                            default: 
                                break;
                        }
                        break;
                    default:
                        break;
                }
        }
    }
    // 扫到最后json结束都没有结束对象，那就是出错了
    return KSC_ERR_STATE;
}

#ifdef _USE_GCC_
K_Json_rule_file kj1 = {0, 0, {0}, 0, 0};
K_Json_Value_Short kjvs = {0,0,0,0,0};

int main(){
    // 创建输出缓冲区用于获取字符串
    uint8_t output_buffer[32];
    kj1 = K_Json_Create(0,(uint8_t*)jf2, 512);
    kjvs = K_Json_Create_S(output_buffer, 62);
    
    // 解析JSON
    K_Json_Write_t(&kj1);
    
    // 测试获取值
    K_Json_Update(&kj1, &kjvs, "user");
    
    return 0;
}
#endif