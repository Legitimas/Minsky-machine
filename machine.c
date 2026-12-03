#include "stdio.h"
#include "string.h"
#include "stdlib.h"

typedef struct {
    int mode;
    int reg;
    int move;
} Line ;

typedef struct {
    Line* prog;
    int count;
} Program ;

Line str2line(char* str, int bound) {
    char* fstDot = strchr(str, '.');
    char* sndDot = strrchr(str, '.');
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
    else mode = -1;
    int reg;
    if (sndlen>0) reg = atoi(snd); else reg = 1;
    int move;
    if (trdlen>0) move = atoi(trd); else move = 1;
    if (mode<0 || mode>2 || reg<1 || reg>2 || move<1 || move>bound) {
        mode = -1;
        reg = 1;
        move = 1;
    }
    Line result = {mode, reg, move};
    return result;
}

int execute(Program* p, int regcount, int* regs, int isDebug) {
    int cursor = 0;
    Line* prog = p->prog;
    while ((prog + cursor)->mode > 0) {
        if (isDebug) {
            printf("regs: ");
            for (int i=0; i<regcount; i++) {
                printf("%d, ", regs[i]);
            }
            printf(" cursor: %d\n", cursor+1);
        }
        if ((prog + cursor)->reg-1<0 || (prog + cursor)->reg-1>=regcount) {
            return -1;
        }
        if ((prog + cursor)->mode==1) {
            regs[(prog + cursor)->reg-1]++;
            cursor++;
        } 
        else {
            if (regs[(prog + cursor)->reg-1]==0) cursor = (prog + cursor)->move-1; else {
                regs[(prog + cursor)->reg-1]--;
                cursor++;
            }
        }
    }
    if (isDebug) {
        printf("regs: ");
        for (int i=0; i<regcount; i++) {
            printf("%d, ", regs[i]);
        }
        printf(" cursor: %d\n", cursor+1);
    }
    if ((prog + cursor)->mode < 0) return -1;
    return regs[0];
}

int main(int argc, char* argv[]) {
    char* path;
    if (argc<3) {
        printf("Please provide a source path and at least one register init");
        return 1;
    }
    int* input = malloc((argc-2)*sizeof(int));
    for (int i=0; i<argc-2; i++) {
        *(input+i) = atoi(argv[i+2]);
        if (*(input+i)<0) {
            printf("input must be non-negative");
            return 1;
        }
    } 
    int isDebug = 0;
    if (argv[1][0]=='?') {
        path = argv[1] + 1;
        isDebug = 1;
    } else {
        path = argv[1];
    }
    FILE *file = fopen(path, "r");
    if (file == NULL) {
        perror("fopen failed");
        return 1;
    }
    int linecount = 0;
    char c;
    while ((c = fgetc(file)) != EOF) {
        if (c=='\n') {
            linecount++;
        }
    }
    fclose(file);
    linecount++;
    Program* p = malloc(sizeof(Program));
    p->prog = malloc(sizeof(Line)*linecount);
    p->count = linecount;
    char buf[256];
    int index = 0;
    file = fopen(path, "r");
    while (fgets(buf, sizeof(buf), file) != NULL) {
        buf[strcspn(buf, " \r\n")] = '\0';
        *(p->prog + index) = str2line(buf, linecount);
        index++;
    }
    fclose(file);
    printf("%d", execute(p, argc-2, input, isDebug));
    free(input);
    free(p->prog);
    free(p);
}