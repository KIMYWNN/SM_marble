//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9


// 0. 구조체 형식 정의 (보드칸/음식/축제/성적 모두 이 구조체로 표현)
//    전역 배열(smm_node)과 노드 개수 변수는 삭제 → linked list(smm_database)에 저장
typedef struct {
    char name[MAX_CHARNAME];
    smmObjType_e objType;   //객체 유형 (보드칸, 음식, 축제, 성적)
    int type;               //보드칸 유형 (lecture, restaurant, ...)
    int credit;
    int energy;
    smmGrade_e grade;       //성적
} smmObject_t;


static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

static float smmGradeScore[MAX_GRADE] = {
    4.3, 4.0, 3.7,
    3.3, 3.0, 2.7,
    2.3, 2.0, 1.7
};


//1. object generation ------------------------------------
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* ptr;

    ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;    //표준 출력은 main.c에서만 → 에러 메시지는 main에서 출력

    strcpy(ptr->name, name);
    ptr->objType = objType;
    ptr->type    = type;
    ptr->credit  = credit;
    ptr->energy  = energy;
    ptr->grade   = grade;

    return (void*)ptr;
}


//2. member retrieving ------------------------------------
char* smmObj_getObjectName(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->name;
}

int smmObj_getObjectType(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->type;
}

int smmObj_getObjectCredit(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->energy;
}

smmGrade_e smmObj_getObjectGrade(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->grade;
}


//element to string ---------------------------------------
char* smmObj_getTypeName(int type)
{
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    return smmGradeName[grade];
}

float smmObj_getGradeScore(smmGrade_e grade)
{
    return smmGradeScore[grade];
}
