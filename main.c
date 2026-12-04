//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;
static int player_nr;

//player information (struct is defined only in smm_object.c, so arrays are used here)
static char player_name[MAX_PLAYER][MAX_CHARNAME];
static int player_position[MAX_PLAYER];
static int player_credit[MAX_PLAYER];
static int player_energy[MAX_PLAYER];
static int player_graduate[MAX_PLAYER];     //graduated or not
static int player_experiment[MAX_PLAYER];   //in experiment or not
static int player_threshold[MAX_PLAYER];    //experiment success threshold


//function prototypes
int isGraduated(void);
void generatePlayers(int n, int initEnergy);
void printGrades(int player);
void goForward(int player, int step);
void printPlayerStatus(void);
float calcAverageGrade(int player);
smmGrade_e takeLecture(int player, char *lectureName, int credit);
void* findGrade(int player, char *lectureName);
int rolldie(int player);
void actionNode(int player);
void doExperiment(int player);


//----------------------------------------------------------------- input helpers
//clear remaining input until end of line (instead of fflush(stdin))
static void clearInputBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

//read one key (Enter alone is fine)
static int getKey(void)
{
    int c = getchar();
    if (c == EOF)
    {
        printf("\nInput ended. Exiting the game.\n");
        exit(0);
    }
    if (c != '\n')
        clearInputBuffer();
    return c;
}


//----------------------------------------------------------------- player
//return graduated player index, or -1 if none
int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (player_graduate[i] == 1)
            return i;
    }
    return -1;
}

void generatePlayers(int n, int initEnergy)
{
    int i;

    for (i = 0; i < n; i++)
    {
        printf("Input %i-th player name : ", i + 1);
        scanf(" %199[^\n]", player_name[i]);   //read the whole line (names with spaces are allowed)
        clearInputBuffer();

        player_position[i] = 0;
        player_credit[i] = 0;
        player_energy[i] = initEnergy;
        player_graduate[i] = 0;
        player_experiment[i] = 0;
        player_threshold[i] = 0;
    }
}

void printPlayerStatus(void)
{
    int i;
    void* boardPtr;

    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        boardPtr = smmdb_getData(LISTNO_NODE, player_position[i]);
        printf("%-12s : credit %3i, energy %3i, position %2i (%s)%s\n",
               player_name[i],
               player_credit[i],
               player_energy[i],
               player_position[i],
               smmObj_getObjectName(boardPtr),
               player_experiment[i] ? " [EXPERIMENT]" : "");
    }
    printf("===================================================================\n");
}


//----------------------------------------------------------------- grade
//find lecture in player grade history (NULL if not found)
void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getObjectName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}

//take lecture : random grade, add to grade history
smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % SMMGRADE_MAX);
    void* gradePtr = smmObj_genObject(lectureName, SMMOBJ_TYPE_GRADE, 0, credit, 0, grade);

    smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);
    player_credit[player] += credit;

    return grade;
}

//credit-weighted average grade point
float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int totalCredit = 0;
    float sum = 0.0f;

    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        int credit = smmObj_getObjectCredit(gradePtr);
        sum += smmObj_getGradePoint(smmObj_getObjectGrade(gradePtr)) * credit;
        totalCredit += credit;
    }

    if (totalCredit == 0)
        return 0.0f;
    return sum / totalCredit;
}

void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n------------- Grade report of %s -------------\n", player_name[player]);
    if (len == 0)
    {
        printf("  (no lectures taken yet)\n");
    }
    for (i = 0; i < len; i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  %-20s credit %2i  grade %s\n",
               smmObj_getObjectName(gradePtr),
               smmObj_getObjectCredit(gradePtr),
               smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
    printf("  Total credit : %i, Average grade : %.2f\n", player_credit[player], calcAverageGrade(player));
    printf("-----------------------------------------------\n");
}


//----------------------------------------------------------------- game play
int rolldie(int player)
{
    int c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getKey();

    if (c == 'g')
    {
        printGrades(player);
        printf(" Press any key to roll a die : ");
        getKey();
    }

    return (rand() % MAX_DIE + 1);
}

//move "step" nodes. passing/arriving home refills energy; graduate if enough credit
void goForward(int player, int step)
{
    int i;
    void* boardPtr;

    printf(" %s : ", player_name[player]);
    for (i = 0; i < step; i++)
    {
        player_position[player] = (player_position[player] + 1) % board_nr;
        boardPtr = smmdb_getData(LISTNO_NODE, player_position[player]);
        printf("%s", smmObj_getObjectName(boardPtr));

        if (smmObj_getObjectType(boardPtr) == SMMNODE_TYPE_HOME)
        {
            player_energy[player] += smmObj_getObjectEnergy(boardPtr);
            printf("(energy +%i)", smmObj_getObjectEnergy(boardPtr));

            if (player_credit[player] >= GRADUATE_CREDIT)
            {
                player_graduate[player] = 1;
                printf("\n -> %s earned enough credits and arrived home!\n", player_name[player]);
                return;
            }
        }

        if (i < step - 1)
            printf(" -> ");
    }
    printf("\n");
}

//turn of a player in experiment : roll die, finish if result >= threshold
void doExperiment(int player)
{
    int die_result;
    void* boardPtr = smmdb_getData(LISTNO_NODE, player_position[player]);
    int energyCost = smmObj_getObjectEnergy(boardPtr);

    printf(" %s is doing an experiment. (success if die >= %i)\n", player_name[player], player_threshold[player]);
    die_result = rolldie(player);
    player_energy[player] -= energyCost;
    printf(" Die result : %i (energy -%i, remaining energy %i)\n", die_result, energyCost, player_energy[player]);

    if (die_result >= player_threshold[player])
    {
        player_experiment[player] = 0;
        printf(" -> Experiment succeeded! You can move from the next turn.\n");
    }
    else
    {
        printf(" -> Experiment failed... staying in the lab.\n");
    }
}

//action code when a player stays at a node
void actionNode(int player)
{
    void* boardPtr = smmdb_getData(LISTNO_NODE, player_position[player]);
    int type = smmObj_getObjectType(boardPtr);
    char* name = smmObj_getObjectName(boardPtr);
    int credit = smmObj_getObjectCredit(boardPtr);
    int energy = smmObj_getObjectEnergy(boardPtr);

    printf(" Arrived at [%s] (%s)\n", name, smmObj_getTypeName(type));

    switch (type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            int c;

            if (findGrade(player, name) != NULL)
            {
                printf(" -> You already took this lecture.\n");
                break;
            }
            if (player_energy[player] < energy)
            {
                printf(" -> Not enough energy to take this lecture. (need %i, have %i)\n", energy, player_energy[player]);
                break;
            }

            do {
                printf(" -> Take %s (credit %i, energy %i)? (y: take / n: drop) : ", name, credit, energy);
                c = getKey();
            } while (c != 'y' && c != 'Y' && c != 'n' && c != 'N');

            if (c == 'y' || c == 'Y')
            {
                smmGrade_e grade;
                player_energy[player] -= energy;
                grade = takeLecture(player, name, credit);
                printf(" -> Lecture taken! Grade %s, credit +%i (total %i), energy -%i (remaining %i)\n",
                       smmObj_getGradeName(grade), credit, player_credit[player],
                       energy, player_energy[player]);
            }
            else
            {
                printf(" -> Lecture dropped.\n");
            }
            break;
        }

        case SMMNODE_TYPE_RESTAURANT:
            player_energy[player] += energy;
            printf(" -> Had a meal. Energy +%i (now %i)\n", energy, player_energy[player]);
            break;

        case SMMNODE_TYPE_LABORATORY:
            printf(" -> Not in an experiment. Nothing happens.\n");
            break;

        case SMMNODE_TYPE_HOME:
            printf(" -> Rested at home. (energy %i)\n", player_energy[player]);
            break;

        case SMMNODE_TYPE_GOTOLAB:
        {
            int i;
            int labPos = -1;

            for (i = 0; i < board_nr; i++)
            {
                if (smmObj_getObjectType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
                {
                    labPos = i;
                    break;
                }
            }
            if (labPos < 0)
            {
                printf(" -> There is no laboratory on the board.\n");
                break;
            }

            player_position[player] = labPos;
            player_experiment[player] = 1;
            player_threshold[player] = rand() % MAX_DIE + 1;
            printf(" -> Experiment time! Moving to %s. Success threshold is %i.\n",
                   smmObj_getObjectName(smmdb_getData(LISTNO_NODE, labPos)),
                   player_threshold[player]);
            break;
        }

        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* foodPtr;
            if (food_nr == 0)
            {
                printf(" -> There are no food cards.\n");
                break;
            }
            printf(" -> Food chance! Press any key to draw a food card : ");
            getKey();
            foodPtr = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            player_energy[player] += smmObj_getObjectEnergy(foodPtr);
            printf(" -> You ate [%s]! Energy %+i (now %i)\n",
                   smmObj_getObjectName(foodPtr), smmObj_getObjectEnergy(foodPtr), player_energy[player]);
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            void* festPtr;
            if (festival_nr == 0)
            {
                printf(" -> There are no festival cards.\n");
                break;
            }
            printf(" -> Festival time! Press any key to draw a mission card : ");
            getKey();
            festPtr = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf(" -> Mission : %s\n", smmObj_getObjectName(festPtr));
            printf(" -> Press any key when you finish the mission : ");
            getKey();
            break;
        }

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int winner;

    (void)argc;     //command line arguments are not used
    (void)argv;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (4 == fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy)) //read a node parameter set
    {
        //store the parameter set
        void* nodePtr = smmObj_genObject(name, SMMOBJ_TYPE_NODE, type, credit, energy, 0);
        smmdb_addTail(LISTNO_NODE, nodePtr);
        printf("  node %2i : %-16s type %i (%s), credit %i, energy %i\n",
               board_nr, name, type, smmObj_getTypeName(type), credit, energy);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    if (board_nr == 0)
    {
        printf("[ERROR] board is empty!\n");
        return -1;
    }


    //1-2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (2 == fscanf(fp, "%199s %i", name, &energy)) //read a food parameter set
    {
        //store the parameter set
        void* foodPtr = smmObj_genObject(name, SMMOBJ_TYPE_FOOD, 0, 0, energy, 0);
        smmdb_addTail(LISTNO_FOODCARD, foodPtr);
        printf("  food %2i : %-12s energy %i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);


    //1-3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fgets(name, MAX_CHARNAME, fp) != NULL) //read a festival card string (one line)
    {
        void* festPtr;
        name[strcspn(name, "\r\n")] = '\0'; //remove newline
        if (name[0] == '\0')
            continue;                       //skip empty line
        //store the parameter set
        festPtr = smmObj_genObject(name, SMMOBJ_TYPE_FESTIVAL, 0, 0, 0, 0);
        smmdb_addTail(LISTNO_FESTCARD, festPtr);
        printf("  festival %2i : %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);


    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        //input player number to player_nr
        printf("\nInput player no.(1~%i) : ", MAX_PLAYER);
        if (scanf("%i", &player_nr) != 1)
            player_nr = 0;
        clearInputBuffer();
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);

    //initial energy = energy of home node (node 0)
    generatePlayers(player_nr, smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    printf("\n\n=================== SM Marble Game Start! (graduation credit : %i) ===================\n", GRADUATE_CREDIT);

    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();
        printf("\n>>> %s's turn\n", player_name[turn]);

        if (player_experiment[turn])
        {
            //in experiment : do not move, only try the experiment
            doExperiment(turn);
        }
        else
        {
            //4-2. die rolling (if not in experiment)
            die_result = rolldie(turn);
            printf(" Die result : %i\n", die_result);

            //4-3. go forward
            goForward(turn, die_result);

            //4-4. take action at the destination node of the board
            if (player_graduate[turn] == 0)
                actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }


    //5. game end ---------------------------------------------------------------------------------------------
    winner = isGraduated();
    printf("\n\n=================== GAME OVER ===================\n");
    printf("%s graduated first!\n", player_name[winner]);
    printGrades(winner);

    return 0;
}
