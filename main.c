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
#define FESTFILEPATH2 "marbleFestConfig.txt"   //문제 정의서 표기 이름


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;


//player
typedef struct {
    char name[MAX_CHARNAME];
    int pos;                //현재 위치 (보드 칸 index)
    int energy;
    int accumCredit;        //누적 학점
    int flag_graduate;      //졸업 여부
    int flag_experiment;    //실험중 상태
    int exp_threshold;      //실험 성공 기준값
} player_t;

static player_t* cur_player;   //플레이어 수 입력 후 동적 할당
static int player_nr;


//function prototypes
int isGraduated(void);
void generatePlayers(int n, int initEnergy);
void goForward(int player, int step);
void printPlayerStatus(void);
void actionNode(int player);
int rolldie(int player);
void printGrades(int player);
float calcAverageGrade(int player);
void* findGrade(int player, char* lectureName);
smmGrade_e takeLecture(int player, char* lectureName, int credit);


//입력 버퍼 비우기 (fflush(stdin) 대신)
static void clearInputBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}

//입력 스트림이 끊기면(EOF) 무한루프 방지를 위해 종료
static void checkEOF(void)
{
    if (feof(stdin))
    {
        printf("\n[ERROR] input stream is closed. exit the game.\n");
        exit(-1);
    }
}

//아무 키나 누를 때까지 대기
static void waitKey(void)
{
    int c = getchar();
    checkEOF();
    if (c != '\n' && c != EOF)
        clearInputBuffer();
}

//객체 생성 실패 처리 (smm_object.c는 출력 금지라 여기서 출력)
static void* checkObject(void* obj)
{
    if (obj == NULL)
    {
        printf("[ERROR] failed to create an object!\n");
        exit(-1);
    }
    return obj;
}

//보드에서 실험실 노드 위치 찾기
static int findLabNode(void)
{
    int i;
    for (i = 0; i < board_nr; i++)
    {
        if (smmObj_getObjectType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
            return i;
    }
    return -1;
}


int rolldie(int player)
{
    int c;
    printf(" Press any key to roll a die (press g to see grade): ");
    c = getchar();
    checkEOF();
    if (c != '\n' && c != EOF)
        clearInputBuffer();

    if (c == 'g')
        printGrades(player);

    return (rand()%MAX_DIE + 1);
}


//성적 평균 (학점 가중 평균)
float calcAverageGrade(int player)
{
    int i;
    int list_nr = LISTNO_OFFSET_GRADE + player;
    int creditSum = 0;
    float scoreSum = 0;
    void* gradePtr;

    for (i = 0; i < smmdb_len(list_nr); i++)
    {
        gradePtr = smmdb_getData(list_nr, i);
        scoreSum  += smmObj_getGradeScore(smmObj_getObjectGrade(gradePtr)) * smmObj_getObjectCredit(gradePtr);
        creditSum += smmObj_getObjectCredit(gradePtr);
    }

    if (creditSum == 0)
        return 0;
    return scoreSum / creditSum;
}


//성적 출력 : LISTNO_OFFSET_GRADE+player 리스트에서 하나씩 꺼내서 출력
void printGrades(int player)
{
    int i;
    void* gradePtr;
    int list_nr = LISTNO_OFFSET_GRADE + player;

    printf("--> Printing player %s's grade (average %f) ::::\n", cur_player[player].name, calcAverageGrade(player));
    for (i = 0; i < smmdb_len(list_nr); i++)
    {
        gradePtr = smmdb_getData(list_nr, i);
        printf("  => %s (credit:%i) : %s\n",
               smmObj_getObjectName(gradePtr),
               smmObj_getObjectCredit(gradePtr),
               smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
}


//성적 이력 검색 : 같은 이름의 강의를 들었으면 그 성적 구조체 반환, 없으면 NULL
void* findGrade(int player, char* lectureName)
{
    int i;
    void* gradePtr;
    int list_nr = LISTNO_OFFSET_GRADE + player;

    for (i = 0; i < smmdb_len(list_nr); i++)
    {
        gradePtr = smmdb_getData(list_nr, i);
        if (strcmp(smmObj_getObjectName(gradePtr), lectureName) == 0)
            return gradePtr;
    }
    return NULL;
}


//수강 : 랜덤 성적 생성 후 플레이어 성적 리스트에 저장
smmGrade_e takeLecture(int player, char* lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % SMMGRADE_NR);
    void* gradePtr = checkObject(smmObj_genObject(lectureName, SMMOBJ_TYPE_GRADE, SMMNODE_TYPE_LECTURE, credit, 0, grade));

    smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);
    return grade;
}


void generatePlayers(int n, int initEnergy)
{
    int i;
    for (i = 0; i < n; i++)
    {
        printf("Input player %i name : ", i);
        if (scanf("%s", cur_player[i].name) != 1)
            checkEOF();
        clearInputBuffer();

        cur_player[i].pos = 0;
        cur_player[i].energy = initEnergy;
        cur_player[i].accumCredit = 0;
        cur_player[i].flag_graduate = 0;
        cur_player[i].flag_experiment = 0;
        cur_player[i].exp_threshold = 0;
    }
}


//턴 시작 시 모든 플레이어 상태 출력 (위치, 실험중 상태, 누적 학점, 현재 에너지)
void printPlayerStatus(void)
{
    int i;
    void* boardPtr;

    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i = 0; i < player_nr; i++)
    {
        boardPtr = smmdb_getData(LISTNO_NODE, cur_player[i].pos);
        printf("%s at %i.%s%s, credit: %i, energy: %i\n",
               cur_player[i].name,
               cur_player[i].pos,
               smmObj_getObjectName(boardPtr),
               cur_player[i].flag_experiment ? "(exp.)" : "",
               cur_player[i].accumCredit,
               cur_player[i].energy);
    }
    printf("===================================================================\n");
}


//한 칸씩 이동하면서 거치는 노드 이름 출력 (집을 지나면 에너지 보충)
void goForward(int player, int step)
{
    int i;
    void* boardPtr;

    for (i = 0; i < step; i++)
    {
        cur_player[player].pos = (cur_player[player].pos + 1) % board_nr;
        boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].pos);
        printf("  => Jump to %s\n", smmObj_getObjectName(boardPtr));

        if (smmObj_getObjectType(boardPtr) == SMMNODE_TYPE_HOME)
        {
            cur_player[player].energy += smmObj_getObjectEnergy(boardPtr);
            printf("   -> returned to HOME! energy charged by %i (total : %i)\n",
                   smmObj_getObjectEnergy(boardPtr), cur_player[player].energy);

            //졸업 학점 채우고 집으로 이동하면 즉시 종료
            if (cur_player[player].accumCredit >= GRADUATE_CREDIT)
            {
                cur_player[player].flag_graduate = 1;
                return;
            }
        }
    }
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].pos);
    void* cardPtr;
    char* name = smmObj_getObjectName(boardPtr);
    int type   = smmObj_getObjectType(boardPtr);
    int credit = smmObj_getObjectCredit(boardPtr);
    int energy = smmObj_getObjectEnergy(boardPtr);
    char answer[MAX_CHARNAME];
    smmGrade_e grade;
    int die_result;
    int labPos;

    switch(type)
    {
        //강의 : 에너지 충분 + 안 들은 강의면 join/drop 선택
        case SMMNODE_TYPE_LECTURE:
            if (findGrade(player, name) != NULL)
            {
                printf("   -> %s has already taken the lecture %s!!\n", cur_player[player].name, name);
            }
            else if (cur_player[player].energy < energy)
            {
                printf("   -> %s is too hungry to take the lecture %s (remained:%i, required:%i)\n",
                       cur_player[player].name, name, cur_player[player].energy, energy);
            }
            else
            {
                while (1)
                {
                    printf("   -> Lecture %s (credit:%i, energy:%i) starts! are you going to join? or drop? : ",
                           name, credit, energy);
                    if (scanf("%s", answer) != 1)
                        checkEOF();
                    clearInputBuffer();

                    if (strcmp(answer, "join") == 0)
                    {
                        cur_player[player].accumCredit += credit;
                        cur_player[player].energy -= energy;
                        grade = takeLecture(player, name, credit);
                        printf("   -> %s successfully takes the lecture %s with grade %s (average : %f), remained energy : %i)\n",
                               cur_player[player].name, name, smmObj_getGradeName(grade),
                               calcAverageGrade(player), cur_player[player].energy);
                        break;
                    }
                    else if (strcmp(answer, "drop") == 0)
                    {
                        printf("   -> Player %s drops the lecture %s!\n", cur_player[player].name, name);
                        break;
                    }
                    else
                    {
                        printf("   -> invalid input! input \"drop\" or \"join\"!\n");
                    }
                }
            }
            break;

        //식당 : 보충 에너지만큼 더함
        case SMMNODE_TYPE_RESTAURANT:
            cur_player[player].energy += energy;
            printf("   -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   name, energy, cur_player[player].energy);
            break;

        //실험실 : 실험중 상태일 때만 실험 (시도마다 에너지 소요, 음수 가능)
        case SMMNODE_TYPE_LABORATORY:
            if (cur_player[player].flag_experiment)
            {
                printf("   -> Experiment time! Let's see if you can satisfy professor (threshold: %i)\n",
                       cur_player[player].exp_threshold);
                cur_player[player].energy -= energy;
                die_result = rolldie(player);
                printf("   -> Experiment result : %i, ", die_result);

                if (die_result >= cur_player[player].exp_threshold)
                {
                    printf("success! %s can exit this lab!\n", cur_player[player].name);
                    cur_player[player].flag_experiment = 0;
                }
                else
                {
                    printf("fail T_T. %s needs more experiment......\n", cur_player[player].name);
                }
            }
            else
            {
                printf("   -> This is not experiment time. You can go through this lab.\n");
            }
            break;

        //실험 : 기준값 랜덤 지정 + 실험중 상태로 실험실 이동
        case SMMNODE_TYPE_GOTOLAB:
            labPos = findLabNode();
            if (labPos < 0)
                break;
            cur_player[player].flag_experiment = 1;
            cur_player[player].exp_threshold = rand() % MAX_DIE + 1;
            cur_player[player].pos = labPos;
            printf("   -> OMG! This is experiment time!! Player %s goes to the lab.\n", cur_player[player].name);
            printf("  => Jump to %s\n", smmObj_getObjectName(smmdb_getData(LISTNO_NODE, labPos)));
            break;

        //보충 찬스 : 음식카드 랜덤 1장
        case SMMNODE_TYPE_FOODCHANCE:
            printf("   -> %s gets a food chance! press any key to pick a food card: ", cur_player[player].name);
            waitKey();
            cardPtr = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            cur_player[player].energy += smmObj_getObjectEnergy(cardPtr);
            printf("   -> %s picks %s and charges %i (remained energy : %i)\n",
                   cur_player[player].name, smmObj_getObjectName(cardPtr),
                   smmObj_getObjectEnergy(cardPtr), cur_player[player].energy);
            break;

        //축제 : 축제카드 랜덤 1장, 미션 수행
        case SMMNODE_TYPE_FESTIVAL:
            printf("   -> %s participates to Snow Festival! press any key to pick a festival card: ", cur_player[player].name);
            waitKey();
            cardPtr = smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr);
            printf("   -> MISSION : %s !!\n", smmObj_getObjectName(cardPtr));
            printf("   (Press any key when mission is ended.)");
            waitKey();
            break;

        default:
            break;
    }
}


int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (cur_player[i].flag_graduate == 1)
            return 1;
    }
    return 0;
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int i;
    void* objPtr;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand(time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        objPtr = checkObject(smmObj_genObject(name, SMMOBJ_TYPE_NODE, type, credit, energy, 0));
        smmdb_addTail(LISTNO_NODE, objPtr);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    for (i = 0; i < board_nr; i++)
    {
        objPtr = smmdb_getData(LISTNO_NODE, i);
        printf(" => %i. %s (%s), credit:%i, energy:%i\n",
               i, smmObj_getObjectName(objPtr), smmObj_getTypeName(smmObj_getObjectType(objPtr)),
               smmObj_getObjectCredit(objPtr), smmObj_getObjectEnergy(objPtr));
    }



    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%s %i", name, &energy) == 2) //read a food parameter set
    {
        objPtr = checkObject(smmObj_genObject(name, SMMOBJ_TYPE_FOOD, 0, 0, energy, 0));
        smmdb_addTail(LISTNO_FOODCARD, objPtr);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);

    for (i = 0; i < food_nr; i++)
    {
        objPtr = smmdb_getData(LISTNO_FOODCARD, i);
        printf(" => %i. %s, charge:%i\n", i, smmObj_getObjectName(objPtr), smmObj_getObjectEnergy(objPtr));
    }



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL &&
        (fp = fopen(FESTFILEPATH2,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%s", name) == 1) //read a festival card string
    {
        objPtr = checkObject(smmObj_genObject(name, SMMOBJ_TYPE_FEST, 0, 0, 0, 0));
        smmdb_addTail(LISTNO_FESTCARD, objPtr);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);

    for (i = 0; i < festival_nr; i++)
    {
        objPtr = smmdb_getData(LISTNO_FESTCARD, i);
        printf(" => %i. %s\n", i, smmObj_getObjectName(objPtr));
    }



    //2. Player configuration ---------------------------------------------------------------------------------
    printf("\n\n================================================================\n");
    printf("        Sookmyung Marble !! Let's Graduate (total credit : %i)!!\n", GRADUATE_CREDIT);
    printf("================================================================\n\n");

    do
    {
        printf("Input No. of players (1 ~ %i) : ", MAX_PLAYER);
        if (scanf("%d", &player_nr) != 1)
        {
            checkEOF();
            player_nr = 0;
        }
        clearInputBuffer();
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);

    cur_player = (player_t*)malloc(player_nr * sizeof(player_t));
    if (cur_player == NULL)
    {
        printf("[ERROR] failed to allocate players!\n");
        return -1;
    }

    objPtr = smmdb_getData(LISTNO_NODE, 0);
    generatePlayers(player_nr, smmObj_getObjectEnergy(objPtr));   //집 노드의 보충 에너지 = 초기 에너지


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();
        printf("\nThis is %s's turn ::::\n", cur_player[turn].name);

        if (cur_player[turn].flag_experiment)
        {
            //실험중 : 이동 없이 실험실에서 실험 시도
            actionNode(turn);
        }
        else
        {
            //4-2. die rolling (if not in experiment)
            die_result = rolldie(turn);
            printf("--> result : %i\n", die_result);

            //4-3. go forward
            goForward(turn, die_result);

            //4-4. take action at the destination node of the board
            if (cur_player[turn].flag_graduate == 0)
                actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }

    //졸업한 플레이어의 수강 강의 이름, 학점, 성적 출력
    for (i = 0; i < player_nr; i++)
    {
        if (cur_player[i].flag_graduate == 1)
        {
            printf("\nCongraturation!!!! %s graduates with credits %i (grade:%f)!\n",
                   cur_player[i].name, cur_player[i].accumCredit, calcAverageGrade(i));
            printGrades(i);
        }
    }

    free(cur_player);

    return 0;
}
