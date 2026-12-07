//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type (marbleBoardConfig.txt 두 번째 숫자와 순서 동일) */
typedef enum {
    SMMNODE_TYPE_LECTURE = 0,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_GOTOLAB,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL
} smmNode_e;

/* grade */
typedef enum {
    SMMGRADE_AP = 0,
    SMMGRADE_A0,
    SMMGRADE_AM,
    SMMGRADE_BP,
    SMMGRADE_B0,
    SMMGRADE_BM,
    SMMGRADE_CP,
    SMMGRADE_C0,
    SMMGRADE_CM
} smmGrade_e;

#define SMMGRADE_NR     9

/* object type (13주차 : 구조체 하나로 여러 객체 표현) */
typedef enum {
    SMMOBJ_TYPE_NODE = 0,   //보드칸
    SMMOBJ_TYPE_FOOD,       //음식 카드
    SMMOBJ_TYPE_FEST,       //축제 카드
    SMMOBJ_TYPE_GRADE       //성적
} smmObjType_e;


//object generation (malloc으로 생성 후 void*로 반환)
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

//member retrieving (void* 구조체 포인터를 입력받음)
char* smmObj_getObjectName(void* obj);
int smmObj_getObjectType(void* obj);
int smmObj_getObjectCredit(void* obj);
int smmObj_getObjectEnergy(void* obj);
smmGrade_e smmObj_getObjectGrade(void* obj);

//element to string
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradeScore(smmGrade_e grade);

#endif /* smm_object_h */
