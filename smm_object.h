//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type */
typedef enum {
    SMMNODE_TYPE_LECTURE = 0,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_GOTOLAB,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL,
    SMMNODE_TYPE_MAX
} smmNode_e;

/* grade */
typedef enum {
    SMMGRADE_APLUS = 0,
    SMMGRADE_AZERO,
    SMMGRADE_AMINUS,
    SMMGRADE_BPLUS,
    SMMGRADE_BZERO,
    SMMGRADE_BMINUS,
    SMMGRADE_CPLUS,
    SMMGRADE_CZERO,
    SMMGRADE_CMINUS,
    SMMGRADE_MAX
} smmGrade_e;

/* object type */
typedef enum {
    SMMOBJ_TYPE_NODE = 0,   //board node
    SMMOBJ_TYPE_FOOD,       //food card
    SMMOBJ_TYPE_FESTIVAL,   //festival card
    SMMOBJ_TYPE_GRADE       //grade history
} smmObjType_e;


//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

//member retrieving
char* smmObj_getObjectName(void* ptr);
int smmObj_getObjectType(void* ptr);
int smmObj_getObjectCredit(void* ptr);
int smmObj_getObjectEnergy(void* ptr);
smmGrade_e smmObj_getObjectGrade(void* ptr);

//element to string
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradePoint(smmGrade_e grade);

#endif /* smm_object_h */
