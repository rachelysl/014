//
//  smm_object.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

static char smmNodeName[SMMNODE_TYPE_MAX][MAX_CHARNAME] = {
    "Lecture",
    "Restaurant",
    "Laboratory",
    "Home",
    "GoToLab",
    "FoodChance",
    "Festival"
};

static char smmGradeName[SMMGRADE_MAX][MAX_CHARNAME] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

static float smmGradePoint[SMMGRADE_MAX] = {
    4.3f, 4.0f, 3.7f,
    3.3f, 3.0f, 2.7f,
    2.3f, 2.0f, 1.7f
};

//one struct for board node, food card, festival card and grade
typedef struct {
    char name[MAX_CHARNAME];
    smmObjType_e objType;
    int type;
    int credit;
    int energy;
    smmGrade_e grade;
} smmObject_t;


//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;    //no printf here : standard I/O is used only in main.c

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return ptr;
}

//member retrieving
char* smmObj_getObjectName(void* ptr)
{
    smmObject_t* oPtr = (smmObject_t*)ptr;
    return oPtr->name;
}

int smmObj_getObjectType(void* ptr)
{
    smmObject_t* oPtr = (smmObject_t*)ptr;
    return oPtr->type;
}

int smmObj_getObjectCredit(void* ptr)
{
    smmObject_t* oPtr = (smmObject_t*)ptr;
    return oPtr->credit;
}

int smmObj_getObjectEnergy(void* ptr)
{
    smmObject_t* oPtr = (smmObject_t*)ptr;
    return oPtr->energy;
}

smmGrade_e smmObj_getObjectGrade(void* ptr)
{
    smmObject_t* oPtr = (smmObject_t*)ptr;
    return oPtr->grade;
}


//element to string
char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= SMMNODE_TYPE_MAX)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if (grade < 0 || grade >= SMMGRADE_MAX)
        return "??";
    return smmGradeName[grade];
}

float smmObj_getGradePoint(smmGrade_e grade)
{
    if (grade < 0 || grade >= SMMGRADE_MAX)
        return 0.0f;
    return smmGradePoint[grade];
}
