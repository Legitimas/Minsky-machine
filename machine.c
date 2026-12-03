#include "stdio.h"
#include "string.h"
#include "stdlib.h"

typedef struct {
    int mode;
    int reg;
    int move;
    char* link;
} Line ;

typedef struct {
    Line* prog;
    int count;
} Program ;

void freeProgram(Program* p) {
    for (int i=0; i<p->count; i++) {
        free((p->prog)[i].link);
    }
    free(p->prog);
    free(p);
}

void debugLine(Line* line) {
    if (line->mode==-1) {
        printf("Error line");
    }
    else if (line->mode==0) {
        printf("Program terminates");
    }
    else if (line->mode==1) {
        printf("Reg %d increases by 1", line->reg);
    }
    else if (line->mode==2) {
        printf("If reg %d is 0 then goto line %d, else decrease by 1", line->reg, line->move);
    }
    else { //mode 3
        printf("Call %s and store result in reg %d", line->link, line->reg);
    }
}

void debug(Program* p, int regcount, int* regs, int cursor) {
    debugLine(p->prog + cursor);
    printf("; regs: ");
    for (int i=0; i<regcount; i++) {
        printf("%d, ", regs[i]);
    }
    printf(" cursor: %d\n", cursor+1);
}

Line str2line(char* str, int bound) {
    char* fstDot = strchr(str, '.');
    if (fstDot == NULL) {
        return (Line){-1, 1, 1, NULL};
    }
    char* sndDot = strchr(fstDot + 1, '.');
    if (sndDot == NULL || fstDot == sndDot) {
        return (Line){-1, 1, 1, NULL};
    }
    size_t fstlen = fstDot-str;
    char fst[fstlen+1];
    strncpy(fst, str, fstlen);
    fst[fstlen] = '\0';
    size_t sndlen = sndDot-fstDot-1;
    char snd[sndlen+1];
    strncpy(snd, fstDot+1, sndlen);
    snd[sndlen] = '\0';
    size_t trdlen = strlen(str)-fstlen-sndlen-2;
    char trd[trdlen+1];
    strncpy(trd, sndDot+1, trdlen);
    trd[trdlen] = '\0';
    int mode;
    if (strcmp(fst,"h")==0) {
        mode = 0;
    }
    else if (strcmp(fst,"i")==0) {
        mode = 1;
    }
    else if (strcmp(fst,"j")==0) {
        mode = 2;
    }
    else if (strcmp(fst, "s")==0) {
        mode = 3;
    }
    else mode = -1;
    int reg;
    int move;
    char* link = NULL;
    if (mode <= 2) {
        if (sndlen>0) reg = atoi(snd); else reg = 1;
        if (trdlen>0) move = atoi(trd); else move = 1;
        if (mode<0 || mode>2 || move<1 || move>bound) {
            mode = -1;
            reg = 1;
            move = 1;
        }
    } else {
        reg = atoi(snd);
        move = 1;
        link = malloc(strlen(trd)+1);
        strcpy(link, trd);
    }
    Line result = {mode, reg, move, link};
    return result;
}

Program* file2prog(char* path, int* maxIndex) {
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        perror("fopen failed");
        return NULL;
    }
    int linecount = 0;
    int hasContent = 0;
    int c;
    while ((c = fgetc(file)) != EOF) {
        if (c=='\n') {
            if (hasContent) linecount++;
            hasContent = 0;
        }
        else if (c != ' ' && c != '\t' && c != '\r') {
            hasContent = 1;
        }
    }
    fclose(file);
    if (hasContent) linecount++;
    Program* p = malloc(sizeof(Program));
    p->prog = malloc(sizeof(Line)*linecount);
    if (p->prog == NULL) {
        perror("program body allocation failed");
        free(p);
        return NULL;
    }
    p->count = linecount;
    char buf[256];
    int index = 0;
    file = fopen(path, "r");
    if (file == NULL) {
        perror("fopen failed");
        freeProgram(p);
        return NULL;
    }
    while (fgets(buf, sizeof(buf), file) != NULL) {
        buf[strcspn(buf, " \r\n")] = '\0';
        if (buf[0] == '\0') {
            continue;
        }
        *(p->prog + index) = str2line(buf, linecount);
        *maxIndex = ((p->prog + index)->reg > *maxIndex) ? (p->prog + index)->reg : *maxIndex;
        index++;
    }
    fclose(file); 
    return p;   
}

int subroutine(char* path, int regcount, const int* regs, int** newregs, int isDebug); //forward decl

int execute(Program* p, int regcount, int* regs, int isDebug) {
    int cursor = 0;
    Line* prog = p->prog;
    while ((prog + cursor)->mode > 0) {
        if (isDebug) {
            debug(p, regcount, regs, cursor);
        }
        if ((prog + cursor)->reg-1<0 || (prog + cursor)->reg-1>=regcount) {
            return -1;
        }
        if ((prog + cursor)->mode==1) {
            regs[(prog + cursor)->reg-1]++;
            cursor++;
        } 
        else if ((prog + cursor)->mode==2) {
            if (regs[(prog + cursor)->reg-1]==0) cursor = (prog + cursor)->move-1; else {
                regs[(prog + cursor)->reg-1]--;
                cursor++;
            }
        }
        else { //mode 3
            int* newregs = NULL;
            int subcall = subroutine((prog + cursor)->link, regcount, regs, &newregs, isDebug);
            if (subcall) {
                free(newregs);
                return -1;
            }
            regs[(prog + cursor)->reg-1] = newregs[0];
            free(newregs);
            cursor++;
        }
        if (cursor >= p->count) {
            return -1;
        }
    }
    if (isDebug) {
        debug(p, regcount, regs, cursor);
    }
    if ((prog + cursor)->mode < 0) return -1;
    return regs[0];
}

int subroutine(char* path, int regcount, const int* regs, int** newregs, int isDebug) {
    int maxIndex = 1;
    Program* p = file2prog(path, &maxIndex);
    if (p == NULL) return 1;
    *newregs = malloc(sizeof(int)*maxIndex);
    int mincount = (maxIndex < regcount) ? maxIndex : regcount;
    for (int i=0; i<mincount; i++) {
        (*newregs)[i] = regs[i];
    }
    for (int i=regcount; i<maxIndex; i++) {
        (*newregs)[i] = 0;
    }
    int progVal = execute(p, maxIndex, *newregs, 0);
    if (isDebug) {
        printf("[EXEC] subroutine %s returned %d\n", path, progVal);
    }
    if (progVal<0) {
        freeProgram(p);
        return 1;
    }
    (*newregs)[0] = progVal;
    freeProgram(p);
    return 0;
}

int main(int argc, char* argv[]) {
    if (argc<3) {
        printf("Please provide a source path and at least one register init");
        return 1;
    }
    int* input = malloc((argc-2)*sizeof(int));
    for (int i=0; i<argc-2; i++) {
        *(input+i) = atoi(argv[i+2]);
        if (*(input+i)<0) {
            printf("input must be non-negative");
            free(input);
            return 1;
        }
    } 
    int isDebug = 0;
    char* path;
    if (argv[1][0]=='?') {
        path = argv[1] + 1;
        isDebug = 1;
    } else {
        path = argv[1];
    }
    int maxIndex = 1;
    Program* p = file2prog(path, &maxIndex);
    if (p == NULL) return 1;
    if (argc-2 < maxIndex) {
        freeProgram(p);
        printf("Expect %d registers but got %d", maxIndex, argc-2);
        return 1;
    }
    printf("%d", execute(p, argc-2, input, isDebug));
    free(input);
    freeProgram(p);
}