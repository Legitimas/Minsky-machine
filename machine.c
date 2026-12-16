#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static const int FREE_INDEX = 5;
const int moveIsReg[] = {4, 8, 9, 10, 11, 12};

int isSpecial(const int arr[], int size, int target) {
    for (int i=0; i<size; i++) {
        if (arr[i] == target) {
            return 1;
        }
    }
    return 0;
}

typedef struct {
    int mode;
    int reg;
    int isp;
    int ispr;
    int move;
    char* link;
} Line ;

typedef struct {
    Line* prog;
    int count;
    int startDebug;
    int endDebug;
} Program ;

char* append(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    char *r = malloc(la + lb + 1);
    if (!r) return NULL;
    memcpy(r, a, la);
    memcpy(r + la, b, lb + 1);
    return r;
}

void freeProgram(Program* p) {
    for (int i=0; i<p->count; i++) {
        free((p->prog)[i].link);
    }
    free(p->prog);
    free(p);
}

void debugLine(Line* line) {
    char* indicator1 = "reg";
    char* indicator2 = "reg";
    if (line->isp) {
        indicator1 = "pointer";
    }
    if (line->ispr) {
        indicator2 = "pointer";
    }
    if (line->mode==-1) {
        printf("Error line");
    }
    else if (line->mode==0) {
        printf("Program terminates");
    }
    else if (line->mode==1) {
        printf("%s %d increases by 1", indicator1,line->reg);
    }
    else if (line->mode==2) {
        printf("If %s %d is 0 then goto line %d, else decrease by 1", indicator1, line->reg, line->move);
    }
    else if (line->mode==3) { 
        char* path = line->link;
        if (path[0] != '/') {
            printf("Call %s and store result in %s %d", path, indicator1, line->reg);
        }
        else {
            printf("Call builtin %s", path);
        }
    }
    else if (line->mode==4) { 
        printf("Copy %s %d into %s %d", indicator1, line->reg, indicator2, line->move);
    } else if (line->mode==5) {
        printf("Set %s %d into %d", indicator1, line->reg, line->move);
    } else if (line->mode==6) { 
        printf("Call %s by %s %d", line->link, indicator1, line->reg);
    } else if (line->mode==7) {
        printf("Get sign of %s %d", indicator1, line->reg);
    } else if (line->mode==8) {
        printf("Add %s %d with %s %d", indicator1, line->reg, indicator2, line->move);
    } else if (line->mode==9) {
        printf("Subtract %s %d by %s %d", indicator1, line->reg, indicator2, line->move);
    } else if (line->mode==10) {
        printf("Muliply %s %d with %s %d", indicator1, line->reg, indicator2, line->move);
    } else if (line->mode==11) {
        printf("Check if %s %d is equal to %s %d", indicator1, line->reg, indicator2, line->move);
    } else {  //mode 12
        printf("Divide %s %d by %s %d", indicator1, line->reg, indicator2, line->move);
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

int is_debug(int isDebug, const Program* p, int cursor) {
    if (isDebug) {
        if (p->startDebug < 0) {
            return 1;
        }
        if (p->endDebug >=0) {
            return (cursor <= p->endDebug) && (cursor >= p->startDebug);
        }
        else {
            return cursor == p->startDebug;
        }
    }
    return 0;
}

Line str2line(char* str, int bound) {
    char* fstDot = strchr(str, '.');
    if (fstDot == NULL) {
        return (Line){-1, 1, 0, 0, 1, NULL};
    }
    char* sndDot = strchr(fstDot + 1, '.');
    if (sndDot == NULL || fstDot == sndDot) {
        return (Line){-1, 1, 0, 0, 1, NULL};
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
    int ispr = *(sndDot+1)=='*';
    char trd[trdlen+1-ispr];
    strncpy(trd, sndDot+(1+ispr), trdlen-ispr);
    trd[trdlen-ispr] = '\0';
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
    else if (strcmp(fst, "v")==0) {
        mode = 5;
    }
    else if (strcmp(fst, "x")==0) {
        mode = 6;
    }
    else if (strcmp(fst, "not")==0) {
        mode = 7;
    }
    else if (strcmp(fst, "add")==0) {
        mode = 8;
    }
    else if (strcmp(fst, "sub")==0) {
        mode = 9;
    }
    else if (strcmp(fst, "mul")==0) {
        mode = 10;
    }
    else if (strcmp(fst, "eql")==0) {
        mode = 11;
    }
    else if (strcmp(fst, "div")==0) {
        mode = 12;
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
    } else if (mode==3 || mode==6) {
        if (sndlen>0) reg = atoi(snd); else reg = 0; 
        move = 1;
        link = malloc(strlen(trd)+1);
        strcpy(link, trd);
    } else if (mode==7) {
        reg = atoi(snd);
        if (trdlen>0) move = atoi(trd); else move = 1;
    } else { //mode 4,5,8 -> 12
        reg = atoi(snd);
        move = atoi(trd);
    }
    Line result = {mode, reg, isp, ispr, move, link};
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
        else if (c != ' ' && c != '\t' && c != '\r' && c != '>') {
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
    p->startDebug = -1;
    p->endDebug = -1;
    while (fgets(buf, sizeof(buf), file) != NULL) {
        if (buf[0]=='>') {
            if (p->startDebug<0) {
                p->startDebug = index;
            } else if (p->endDebug<0) {
                p->endDebug = index; 
            }
        }
        char* s = buf + strspn(buf, " >\t\r");
        s[strcspn(s, " >\t\r\n")] = '\0';
        if (s[0] == '\0') {
            continue;
        }
        *(p->prog + index) = str2line(s, linecount);
        if (strstr(s, "/alloc") != NULL && !(p->prog+index)->isp) {
            delta += (p->prog + index)->reg;
        }
        else if (strstr(s, "/dealloc") != NULL && !(p->prog+index)->isp) {
            delta -= (p->prog + index)->reg;
        }
        else {
            int rel_index = (p->prog + index)->reg - delta;
            *maxIndex = (rel_index > *maxIndex) ? rel_index : *maxIndex;  
            if (isSpecial(moveIsReg, 6, (p->prog + index)->mode)) {
                rel_index = (p->prog + index)->move - delta;
                *maxIndex = (rel_index > *maxIndex) ? rel_index : *maxIndex;
            }
        }

        index++;
    }
    fclose(file); 
    return p;   
}

int preprocessLine(int snd, int regcount, const int* regs, int ispr, int isDebugg) {
    if (snd <= 0 || snd > regcount) {
        return -1;
    }
    int tmp = snd;
    int mov = snd;
    if (ispr) {
        mov = regs[snd-1];
        if (mov <= 0 || mov > regcount) {
            return -1;
        }
        if (isDebugg) {
            printf("Reg %d deref to reg %d\n", tmp, mov);
        }
    }
    return mov;
}

int subroutine(char* path, int regcount, const int* regs, int** newregs, int isDebug, char* dir, int argcount); //forward decl

int execute(Program* p, int regcount, int** regsp, int isDebug, char* dir) {
    int* regs = *regsp;
    int cursor = 0;
    Line* prog = p->prog;
    while ((prog + cursor)->mode > 0) {
        int isDebugg = is_debug(isDebug,p,cursor);
        if (isDebugg) {
            debug(p, regcount, regs, cursor);
        }
        Line* pc = prog + cursor;
        int reg = pc->reg;
        if (reg-1<0 || reg-1>=regcount) {
            if (pc->mode==3 && strcmp(pc->link, "/print")==0) {
                if (isDebugg) {
                    printf("[EXEC] New line gets printed\n");
                }
                else if (!isDebug) {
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
            int isAlloc = pc->mode==3 && (strcmp(pc->link,"/alloc")==0 || strcmp(pc->link,"/dealloc")==0);
            if (!isAlloc) {
                if (reg-1<0 || reg-1>=regcount) {
                    return -1;
                }
            }
            if (isDebugg) {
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
                int argcount = FREE_INDEX-1;
                char* tmp = malloc(strlen(subpath)+1);
                strcpy(tmp, subpath);
                char *sep = strchr(tmp, ':');
                if (sep != NULL) {
                    *sep = '\0';   
                    char *number = sep + 1;
                    argcount = atoi(number);
                }
                int* newregs = NULL;
                char* totalpath = append(dir,tmp);
                int subcall = subroutine(totalpath, regcount, regs, &newregs, isDebugg, dir, argcount);
                free(tmp);
                free(totalpath);
                if (subcall) {
                    free(newregs);
                    return -1;
                }
                regs[reg-1] = newregs[0];
                free(newregs);
            } else { //builtin
                if (strcmp(subpath + 1, "print")==0) {
                    if (isDebugg) {
                        printf("[EXEC] Register %d gets printed\n",reg);
                    } else if (!isDebug) {
                        printf("%d  ", regs[reg-1]);
                    }
                }
                else if (strcmp(subpath + 1, "alloc")==0) {
                    int allocnum = reg;
                    if (isDebugg) {
                        printf("[EXEC] Allocating extra %d registers...", allocnum);
                    }
                    int* newregs = malloc(sizeof(int)*(allocnum + regcount));
                    if (newregs == NULL) {
                        if (isDebugg) {
                            printf("Failed\n");
                        }
                    } else {
                        if (isDebugg) {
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
                        newregs[0] = regcount+1;
                        regcount += allocnum;
                    }
                }
                else if (strcmp(subpath + 1, "dealloc")==0) {
                    int deallocnum = reg;
                    if (deallocnum >= regcount) {
                        if (isDebugg) {
                            printf("[EXEC] Aborted: attempted to dealloc all %d register\n", regcount);
                        }
                        return -1;
                    }
                    if (isDebugg) {
                        printf("[EXEC] Deallocating last %d registers...", deallocnum);
                    }
                    int* newregs = realloc(regs,sizeof(int)*(regcount-deallocnum));
                    if (newregs == NULL) {
                        if (isDebugg) {
                            printf("Failed\n");
                        }
                    } else {
                        if (isDebugg) {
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
        else if (pc->mode==4) {
            int mov = preprocessLine(pc->move, regcount, regs, pc->ispr, isDebugg);
            if (mov<0) return -1;
            regs[mov-1] = regs[reg-1];
            cursor++;
        }
        else if (pc->mode == 5) {
            if (pc->move < 0) return -1;
            regs[reg-1] = pc->move;
            cursor++;
        } 
        else if (pc->mode == 6) {
            char* subpath = pc->link;
            int arglen = 2;
            char* tmp = malloc(strlen(subpath)+1);
            strcpy(tmp, subpath);
            char *sep = strchr(tmp, ':');
            if (sep != NULL) {
                *sep = '\0';   
                char *number = sep + 1;
                int thisindex = atoi(number);
                if (thisindex < 1 || thisindex > regcount) return -1;
                arglen = regs[thisindex-1] + 2;
            }
            char* totalpath = append(dir,tmp);

            int maxIndex = 1;
            Program* subprog = file2prog(totalpath, &maxIndex);
            if (subprog == NULL) return -1;
            int n = arglen - 2;
            int start = regs[pc->reg-1] - 1;
            if (n < 0 || start < 0 || start + n > regcount) return -1;
            int base = (maxIndex > FREE_INDEX+1 ? maxIndex : FREE_INDEX+1);
            int* sub = calloc(base + n, sizeof(int));
            sub[FREE_INDEX-1] = n;        
            sub[FREE_INDEX] = base + 1;    
            memcpy(sub+base, regs+start, n*sizeof(int));                 
            int r = execute(subprog, base + n, &sub, isDebug, dir);
            if (r >= 0) memcpy(regs+start, sub+base, n*sizeof(int));  
            regs[0] = r; 
            free(sub);
            if (isDebug) printf("[EXEC] action %s done\n", subpath);
            cursor++;
            freeProgram(subprog);
            free(tmp);
            free(totalpath);
            if (r < 0) return -1;
        }
        else if (pc->mode == 7) {
            regs[0] = regs[reg-1] == 0;
            cursor++;
        }
        else if (pc->mode == 8) {
            int mov = preprocessLine(pc->move, regcount, regs, pc->ispr, isDebugg);
            if (mov<0) return -1;
            regs[0] = regs[reg-1] + regs[mov-1];
            cursor++; 
        }
        else if (pc->mode == 9) {
            int mov = preprocessLine(pc->move, regcount, regs, pc->ispr, isDebugg);
            if (mov<0) return -1;
            int subtracted = regs[reg-1] - regs[mov-1];
            if (subtracted>=0) {
                regs[0] = subtracted;
            } else {
                regs[0] = 0;
            }
            cursor++; 
        }
        else if (pc->mode == 10) {
            int mov = preprocessLine(pc->move, regcount, regs, pc->ispr, isDebugg);
            if (mov<0) return -1;
            regs[0] = regs[mov-1]*regs[reg-1];
            cursor++; 
        }
        else if (pc->mode == 11) { 
            int mov = preprocessLine(pc->move, regcount, regs, pc->ispr, isDebugg);
            if (mov<0) return -1;
            regs[0] = regs[reg-1] == regs[mov-1];
            cursor++; 
        }
        else { //mode 12
            int mov = preprocessLine(pc->move, regcount, regs, pc->ispr, isDebugg);
            if (mov<0) return -1;
            if (regs[mov-1] == 0) {
                perror("Runtime error: Division by 0");
                return -1;
            }
            regs[0] = regs[reg-1] / regs[mov-1];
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

int subroutine(char* path, int regcount, const int* regs, int** newregs, int isDebug, char* dir, int argcount) {
    int maxIndex = 1;
    Program* p = file2prog(path, &maxIndex);
    if (p == NULL) return 1;
    if (argcount < 0) {
        freeProgram(p);
        return 1;
    }
    if (argcount > maxIndex) maxIndex = argcount;
    *newregs = malloc(sizeof(int)*maxIndex);
    int mincount = (argcount < regcount) ? argcount : regcount;
    for (int i=0; i<mincount; i++) {
        (*newregs)[i] = regs[i];
    }
    for (int i=mincount; i<maxIndex; i++) {
        (*newregs)[i] = 0;
    }
    int progVal = execute(p, maxIndex, newregs, 0, dir);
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
        if (argc==2 && argv[1][strlen(argv[1])-1]=='/') {
            int isDebug = 0;
            char* dir = argv[1];
            if (dir[0]=='?') {
                dir = dir + 1;
                isDebug = 1;
            }
            char* path = append(dir, "main");
            char* inputpath = append(dir, "1nput.txt");
            FILE* inputfile = fopen(inputpath, "r");
            if (inputfile==NULL) {
                free(path);
                free(inputpath);
                perror("fopen failed");
                return 1;
            }
            char buffer[512];
            if (fgets(buffer, sizeof(buffer), inputfile) == NULL) {
                fclose(inputfile);
                printf("empty input\n");
                free(inputpath);
                free(path);
                return 1;
            }
            fclose(inputfile);
            int counting = 0;
            int* input = malloc(256*sizeof(int));
            char* token = strtok(buffer, " \t\r\n");
            while (token != NULL) {
                *(input+counting) = atoi(token);
                if (input[counting] < 0) {
                    printf("input must be non-negative\n");
                    free(input);
                    free(path);
                    free(inputpath);
                    return 1;
                }
                counting++;
                token = strtok(NULL, " \t\r\n");
            }
            int maxIndex = 1;
            Program* p = file2prog(path, &maxIndex);
            if (p == NULL) {
                free(input);
                free(path);
                free(inputpath);
                return 1;
            }
            if (counting < maxIndex) {
                for (int i=0; i<maxIndex-counting; i++) {
                    *(input + (counting + i)) = 0;
                }
                counting = maxIndex;
            }
            execute(p, counting, &input, isDebug, dir);
            free(input);
            free(path);
            free(inputpath);
            freeProgram(p);
            return 0;
        }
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
        free(input);
        freeProgram(p);
        printf("Expect %d registers but got %d", maxIndex, argc-2);
        return 1;
    }
    printf("%d", execute(p, argc-2, &input, isDebug, ""));
    free(input);
    freeProgram(p);
    return 0;
}