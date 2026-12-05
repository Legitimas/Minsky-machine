#include "stdio.h"
#include "string.h"
#include "stdlib.h"

typedef struct {
    int mode;
    int reg;
    int isp;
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
    char* indicator = "reg";
    if (line->isp) {
        indicator = "pointer";
    }
    if (line->mode==-1) {
        printf("Error line");
    }
    else if (line->mode==0) {
        printf("Program terminates");
    }
    else if (line->mode==1) {
        printf("%s %d increases by 1", indicator,line->reg);
    }
    else if (line->mode==2) {
        printf("If %s %d is 0 then goto line %d, else decrease by 1", indicator, line->reg, line->move);
    }
    else if (line->mode==3) { //mode 3
        char* path = line->link;
        if (path[0] != '/') {
            printf("Call %s and store result in %s %d", path, indicator, line->reg);
        }
        else {
            printf("Call builtin %s", path);
        }
    }
    else { //mode 4
        printf("Copy %s %d into reg %d", indicator, line->reg, line->move);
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
        return (Line){-1, 1, 0, 1, NULL};
    }
    char* sndDot = strchr(fstDot + 1, '.');
    if (sndDot == NULL || fstDot == sndDot) {
        return (Line){-1, 1, 0, 1, NULL};
    }
    size_t fstlen = fstDot-str;
    char fst[fstlen+1];
    strncpy(fst, str, fstlen);
    fst[fstlen] = '\0';
    size_t sndlen = sndDot-fstDot-1;
    int isp = *(fstDot+1)=='*';
    char snd[sndlen+1-isp];
    strncpy(snd, fstDot+(1+isp), sndlen-isp);
    snd[sndlen-isp] = '\0';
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
    else if (strcmp(fst, "c")==0) {
        mode = 4;
    }
    else mode = -1;
    int reg;
    int move;
    char* link = NULL;
    if (mode <= 2) {
        if (sndlen>0) reg = atoi(snd); else reg = 1;
        if (trdlen>0) move = atoi(trd); else move = 1;
        if (mode<0 || move<1 || move>bound) {
            mode = -1;
            reg = 1;
            move = 1;
        }
    } else if (mode==3) {
        if (sndlen>0) reg = atoi(snd); else reg = 0;
        move = 1;
        link = malloc(strlen(trd)+1);
        strcpy(link, trd);
    } else { //mode 4
        reg = atoi(snd);
        move = atoi(trd);
    }
    Line result = {mode, reg, isp, move, link};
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
        free(p->prog);
        free(p);
        return NULL;
    }
    int delta = 0;
    while (fgets(buf, sizeof(buf), file) != NULL) {
        char* s = buf + strspn(buf, " \t\r");
        s[strcspn(s, " \t\r\n")] = '\0';
        if (s[0] == '\0') {
            continue;
        }
        *(p->prog + index) = str2line(s, linecount);
        if (strstr(s, "/alloc") != NULL) {
            delta += (p->prog + index)->reg;
        }
        else if (strstr(s, "/dealloc") != NULL) {
            delta -= (p->prog + index)->reg;
        }
        else {
            int rel_index = (p->prog + index)->reg - delta;
            *maxIndex = (rel_index > *maxIndex) ? rel_index : *maxIndex;
        }

        index++;
    }
    fclose(file); 
    return p;   
}

int subroutine(char* path, int regcount, const int* regs, int** newregs, int isDebug); //forward decl

int execute(Program* p, int regcount, int** regsp, int isDebug) {
    int* regs = *regsp;
    int cursor = 0;
    Line* prog = p->prog;
    while ((prog + cursor)->mode > 0) {
        if (isDebug) {
            debug(p, regcount, regs, cursor);
        }
        Line* pc = prog + cursor;
        int reg = pc->reg;
        if (reg-1<0 || reg-1>=regcount) {
            if (pc->mode==3 && strcmp(pc->link, "/print")==0) {
                if (isDebug) {
                    printf("[EXEC] New line gets printed\n");
                }
                else {
                    printf("\n");
                }
                cursor++;
                if (cursor >= p->count) return -1;
                continue;
            } else {
                return -1;
            }
        }
        if (pc->isp) {
            int tmp = reg;
            reg = regs[reg-1];
            if (reg-1<0 || reg-1>=regcount) {
                return -1;
            }
            if (isDebug) {
                printf("Reg %d deref to reg %d\n", tmp, reg);
            }
        }
        if (pc->mode==1) {
            regs[reg-1]++;
            cursor++;
        } 
        else if (pc->mode==2) {
            if (regs[reg-1]==0) cursor = pc->move-1; else {
                regs[reg-1]--;
                cursor++;
            }
        }
        else if (pc->mode==3) { 
            char* subpath = pc->link;
            if (subpath[0]!='/') {
                int* newregs = NULL;
                int subcall = subroutine(subpath, regcount, regs, &newregs, isDebug);
                if (subcall) {
                    free(newregs);
                    return -1;
                }
                regs[reg-1] = newregs[0];
                free(newregs);
            } else { //builtin
                if (strcmp(subpath + 1, "print")==0) {
                    if (isDebug) {
                        printf("[EXEC] Register %d gets printed\n",reg);
                    } else {
                        printf("%d  ", regs[reg-1]);
                    }
                }
                else if (strcmp(subpath + 1, "alloc")==0) {
                    int allocnum = reg;
                    if (isDebug) {
                        printf("[EXEC] Allocating extra %d registers...", allocnum);
                    }
                    int* newregs = malloc(sizeof(int)*(allocnum + regcount));
                    if (newregs == NULL) {
                        if (isDebug) {
                            printf("Failed\n");
                        }
                    } else {
                        if (isDebug) {
                            printf("Ok\n");
                        }
                        for (int i=0; i<allocnum + regcount; i++) {
                            if (i<regcount) {
                                newregs[i] = regs[i];
                            } else {
                                newregs[i] = 0;
                            }
                        }
                        free(regs);
                        regs = newregs;
                        *regsp = regs; 
                        int tmp = newregs[0];
                        newregs[regcount] = newregs[0];
                        newregs[0] = regcount+1;
                        regcount += allocnum;
                    }
                }
                else if (strcmp(subpath + 1, "dealloc")==0) {
                    int deallocnum = reg;
                    if (deallocnum >= regcount) {
                        if (isDebug) {
                            printf("[EXEC] Aborted: attempted to dealloc all %d register\n", regcount);
                        }
                        return -1;
                    }
                    if (isDebug) {
                        printf("[EXEC] Deallocating last %d registers...", deallocnum);
                    }
                    int* newregs = realloc(regs,sizeof(int)*(regcount-deallocnum));
                    if (newregs == NULL) {
                        if (isDebug) {
                            printf("Failed\n");
                        }
                    } else {
                        if (isDebug) {
                            printf("Ok\n");
                        }
                        regs = newregs;
                        *regsp = regs; 
                        regcount -= deallocnum;
                    }
                }
            }
            cursor++;
        }
        else { //mode 4
            if (pc->move <= 0 || pc->move > regcount) {
                return -1;
            }
            regs[pc->move-1] = regs[reg-1];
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
    int progVal = execute(p, maxIndex, newregs, 0);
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
    printf("%d", execute(p, argc-2, &input, isDebug));
    free(input);
    freeProgram(p);
    return 0;
}