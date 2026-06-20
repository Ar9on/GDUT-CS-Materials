#include "mainwindow.h"
#include <QLineEdit>
#include <QTextEdit>
#include <cstring>
#include <iostream>
#include <QInputDialog>
#include <QRadioButton>
#include <QMessageBox>

using namespace std;

//---------------------------------------------------------------------------
const  int AL    =  10;  /* LENGTH OF IDENTIFIERS */
const  int NORW  =  21;  /* # OF RESERVED WORDS */
const  int TXMAX = 100;  /* LENGTH OF IDENTIFIER TABLE */
const  int NMAX  =  14;  /* MAX NUMBER OF DEGITS IN NUMBERS */
const  int AMAX  =2047;  /* MAXIMUM ADDRESS */
const  int LEVMAX=   3;  /* MAX DEPTH OF BLOCK NESTING */
const  int CXMAX = 200;  /* SIZE OF CODE ARRAY */

const int SYMNUM = 48;  // SYM个数

typedef enum  { NUL, IDENT, NUMBER, PLUS, MINUS, TIMES,
               SLASH, ODDSYM, EQL, NEQ, LSS, LEQ, GTR, GEQ,
               LPAREN, RPAREN, COMMA, SEMICOLON, PERIOD,
               BECOMES, BEGINSYM, ENDSYM, IFSYM, THENSYM,
               WHILESYM, WRITESYM, READSYM, DOSYM, CALLSYM,
               CONSTSYM, VARSYM, PROCSYM, PROGSYM,
               ELSESYM, FORSYM, STEPSYM, UNTILSYM, RETURNSYM,
               TIMESE, SLASHE, AND, OR, NOT, INCSYM, DECSYM,
               CHARSYM, CHARTYPE, FUNCSYM,

} SYMBOL;


//typedef  int *SYMSET; // SET OF SYMBOL;
//typedef  char ALFA[11];
//typedef  enum { CONSTANT, VARIABLE, PROCEDUR } OBJECTS ;
//typedef  enum { LIT, OPR, LOD, STO, CAL, INI, JMP, JPC } FCT;
typedef struct {
    FCT F;     /*FUNCTION CODE*/
    int L; 	/*0..LEVMAX  LEVEL*/
    int A;     /*0..AMAX    DISPLACEMENT ADDR*/
} INSTRUCTION;
/* LIT O A -- LOAD CONSTANT A             */
/* OPR 0 A -- EXECUTE OPR A               */
/* LOD L A -- LOAD VARIABLE L,A           */
/* STO L A -- STORE VARIABLE L,A          */
/* CAL L A -- CALL PROCEDURE A AT LEVEL L */
/* INI 0 A -- INCREMET T-REGISTER BY A    */
/* JMP 0 A -- JUMP TO A                   */
/* JPC 0 A -- JUMP CONDITIONAL TO A       */
char   CH;  /*LAST CHAR READ*/
SYMBOL SYM; /*LAST SYMBOL READ*/
ALFA   ID;  /*LAST IDENTIFIER READ*/
int    NUM; /*LAST NUMBER READ*/
int    CC;  /*CHARACTER COUNT*/
int    LL;  /*LINE LENGTH*/
int    CX;  /*CODE ALLOCATION INDEX*/
char   LINE[81];
INSTRUCTION  CODE[CXMAX];
ALFA    KWORD[NORW+1];
SYMBOL  WSYM[NORW+1];
SYMBOL  SSYM['^'+1];
ALFA    MNEMONIC[13];
SYMSET  DECLBEGSYS, STATBEGSYS, FACBEGSYS;

typedef enum { TYPE_INT, TYPE_CHAR } VARTYPE;

struct {
    ALFA NAME;
    OBJECTS KIND;
    VARTYPE TYPE;
    union {
        int VAL;   /*CONSTANT*/
        struct { int LEVEL,ADR,SIZE,RETADR; } vp;  /*VARIABLE,PROCEDUR,FUNCTION:*/
    };
} TABLE[TXMAX];

FILE *FIN,*FOUT;
int ERR;
bool EOFERROR;
VARTYPE DECLTYPE;
int CURRENT_FUNCTION;

void EXPRESSION(SYMSET FSYS, int LEV, int &TX);
void TERM(SYMSET FSYS, int LEV, int &TX);
//---------------------------------------------------------------------------
int SymIn(SYMBOL SYM, SYMSET S1) {
    return S1[SYM];
}
//---------------------------------------------------------------------------

SYMSET SymSetUnion(SYMSET S1, SYMSET S2) {
    SYMSET S=(SYMSET)malloc(sizeof(int)*SYMNUM);
    for (int i=0; i<SYMNUM; i++)
        if (S1[i] || S2[i]) S[i]=1;
        else S[i]=0;
    return S;
}
//---------------------------------------------------------------------------
SYMSET SymSetAdd(SYMBOL SY, SYMSET S) {
    SYMSET S1;
    S1=(SYMSET)malloc(sizeof(int)*SYMNUM);
    for (int i=0; i<SYMNUM; i++) S1[i]=S[i];
    S1[SY]=1;
    return S1;
}
//---------------------------------------------------------------------------
SYMSET SymSetNew(SYMBOL a) {
    SYMSET S; int i,k;
    S=(SYMSET)malloc(sizeof(int)*SYMNUM);
    for (i=0; i<SYMNUM; i++) S[i]=0;
    S[a]=1;
    return S;
}
//---------------------------------------------------------------------------
SYMSET SymSetNew(SYMBOL a, SYMBOL b) {
    SYMSET S; int i,k;
    S=(SYMSET)malloc(sizeof(int)*SYMNUM);
    for (i=0; i<SYMNUM; i++) S[i]=0;
    S[a]=1;  S[b]=1;
    return S;
}
//---------------------------------------------------------------------------
SYMSET SymSetNew(SYMBOL a, SYMBOL b, SYMBOL c) {
    SYMSET S; int i,k;
    S=(SYMSET)malloc(sizeof(int)*SYMNUM);
    for (i=0; i<SYMNUM; i++) S[i]=0;
    S[a]=1;  S[b]=1; S[c]=1;
    return S;
}
//---------------------------------------------------------------------------
SYMSET SymSetNew(SYMBOL a, SYMBOL b, SYMBOL c, SYMBOL d) {
    SYMSET S; int i,k;
    S=(SYMSET)malloc(sizeof(int)*SYMNUM);
    for (i=0; i<SYMNUM; i++) S[i]=0;
    S[a]=1;  S[b]=1; S[c]=1; S[d]=1;
    return S;
}
//---------------------------------------------------------------------------
SYMSET SymSetNew(SYMBOL a, SYMBOL b, SYMBOL c, SYMBOL d,SYMBOL e) {
    SYMSET S; int i,k;
    S=(SYMSET)malloc(sizeof(int)*SYMNUM);
    for (i=0; i<SYMNUM; i++) S[i]=0;
    S[a]=1;  S[b]=1; S[c]=1; S[d]=1; S[e]=1;
    return S;
}
//---------------------------------------------------------------------------
SYMSET SymSetNew(SYMBOL a, SYMBOL b, SYMBOL c, SYMBOL d,SYMBOL e, SYMBOL f) {
    SYMSET S; int i,k;
    S=(SYMSET)malloc(sizeof(int)*SYMNUM);
    for (i=0; i<SYMNUM; i++) S[i]=0;
    S[a]=1;  S[b]=1; S[c]=1; S[d]=1; S[e]=1; S[f]=1;
    return S;
}
//---------------------------------------------------------------------------
SYMSET SymSetNULL() {
    SYMSET S; int i,n,k;
    S=(SYMSET)malloc(sizeof(int)*SYMNUM);
    for (i=0; i<SYMNUM; i++) S[i]=0;
    return S;
}
//---------------------------------------------------------------------------
void MainWindow::Error(int n) {
    QString qs = QString("***");
    for(int i=0;i<CC-1;i++){
        qs.append(" ");
    }
    qs.append("^");
    string s = qs.toStdString();
    // BCB API:static AnsiString StringOfChar(char ch, int count)  返回一个包含count个字符ch的字符串。
    //string s = "***"+AnsiString::StringOfChar(' ', CC-1)+"^";
    //  Form1->printls(s.c_str(),n);   fprintf(FOUT,"%s%d\n", s.c_str(), n);
    printls(s.c_str(),n);   fprintf(FOUT,"%s%d\n", s.c_str(), n);
    ERR++;
} /*Error*/
//---------------------------------------------------------------------------
void MainWindow::GetCh() {
    if (CC==LL) {
        if (feof(FIN)) {
            //Form1->printfs("PROGRAM INCOMPLETE");
            if (!EOFERROR) {
                printfs("PROGRAM INCOMPLETE");
                if (FOUT) fprintf(FOUT,"PROGRAM INCOMPLETE\n");
                ERR++;
                EOFERROR = true;
            }
            LINE[0]='.';
            LINE[1]=0;
            LL=1;
            CC=0;
        }
        else {
            LL=0; CC=0;
            CH=' ';
            while (!feof(FIN) && CH!=10 && LL<80)
            { CH=fgetc(FIN);  LINE[LL++]=CH; }
            LINE[LL-1]=' ';  LINE[LL]=0;
            string s=to_string(CX);
            while(s.length()<3) s=" "+s;
            s=s+" "+LINE;
            //    Form1->printfs(s.c_str());
            printfs(s.c_str());
            fprintf(FOUT,"%s\n",s.c_str());
        }
    }
    CH=LINE[CC++];
} /*GetCh()*/
//---------------------------------------------------------------------------
void MainWindow::SkipLineComment() {
    while (CH!=' ' || CC<LL) GetCh();
}
//---------------------------------------------------------------------------
void MainWindow::SkipBlockComment() {
    char prev=0;
    while (true) {
        if (prev=='*' && CH=='/') {
            GetCh();
            break;
        }
        if (CH=='.' && LINE[0]=='.' && LL==1) {
            Error(49);
            break;
        }
        prev=CH;
        GetCh();
    }
}
//---------------------------------------------------------------------------
void MainWindow::GetSym() {
    int i,J,K;   ALFA  A;
    do {
        while (CH<=' ') GetCh();
        if (CH=='/') {
            GetCh();
            if (CH=='/') {
                SkipLineComment();
                continue;
            }
            if (CH=='*') {
                GetCh();
                SkipBlockComment();
                continue;
            }
            if (CH=='=') { SYM=SLASHE; GetCh(); return; }
            SYM=SLASH;
            return;
        }
        break;
    } while (true);
    if (CH>='A' && CH<='Z') { /*ID OR RESERVED WORD*/
        K=0;
        do {
            if (K<AL) A[K++]=CH;
            GetCh();
        }while((CH>='A' && CH<='Z')||(CH>='0' && CH<='9'));
        A[K]='\0';
        strcpy(ID,A); i=1; J=NORW;
        do {
            K=(i+J) / 2;
            if (strcmp(ID,KWORD[K])<=0) J=K-1;
            if (strcmp(ID,KWORD[K])>=0) i=K+1;
        }while(i<=J);
        if (i-1 > J) SYM=WSYM[K];
        else SYM=IDENT;
    }
    else
        if (CH=='\'') {
            GetCh();
            if (CH=='\\') {
                GetCh();
                switch (CH) {
                case 'N': NUM='\n'; break;
                case 'T': NUM='\t'; break;
                case '\'': NUM='\''; break;
                case '\\': NUM='\\'; break;
                default: NUM=CH; break;
                }
            }
            else NUM=CH;
            GetCh();
            if (CH=='\'') GetCh();
            else Error(50);
            SYM=CHARSYM;
        }
    else
        if (CH>='0' && CH<='9') { /*NUMBER*/
            K=0; NUM=0; SYM=NUMBER;
            do {
                NUM=10*NUM+(CH-'0');
                K++; GetCh();
            }while(CH>='0' && CH<='9');
            if (K>NMAX) Error(30);
        }
        else
            if (CH==':') {
                GetCh();
                if (CH=='=') { SYM=BECOMES; GetCh(); }
                else SYM=NUL;
            }
            else /* THE FOLLOWING TWO CHECK WERE ADDED
             BECAUSE ASCII DOES NOT HAVE A SINGLE CHARACTER FOR <= OR >= */
                if (CH=='<') {
                    GetCh();
                    if (CH=='=') { SYM=LEQ; GetCh(); }
                    else if (CH=='>') { SYM=NEQ; GetCh(); }
                    else SYM=LSS;
                }
                else
                    if (CH=='>') {
                        GetCh();
                        if (CH=='=') { SYM=GEQ; GetCh(); }
                        else SYM=GTR;
                    }
                    else if(CH=='+') {		// 运算符：++
                        GetCh();
                        if(CH=='+') { SYM=INCSYM; GetCh(); }
                        else SYM=PLUS;
                    } else if(CH=='-') {	// 运算符：--
                        GetCh();
                        if(CH=='-') { SYM=DECSYM; GetCh(); }
                        else SYM=MINUS;
                    } else if(CH=='*') {		// 运算符：*=
                        GetCh();
                        if(CH=='=') { SYM=TIMESE; GetCh(); }
                        else SYM=TIMES;
                    } else if(CH=='&') {	// 运算符：&
                        GetCh();
                        SYM=AND;
                    } else if(CH=='|') {	// 运算符：|
                        GetCh();
                        if(CH=='|') GetCh();
                        SYM=OR;
                    } else if(CH=='!') {	// 运算符：!
                        GetCh();
                        SYM=NOT;
                    }
                    else { SYM=SSYM[CH]; GetCh(); }
} /*GetSym()*/
//---------------------------------------------------------------------------
void MainWindow::GEN(FCT X, int Y, int Z) {
    if (CX>CXMAX) {
        //    Form1->printfs("PROGRAM TOO LONG");
        printfs("PROGRAM TOO LONG");
        if (FOUT) fprintf(FOUT,"PROGRAM TOO LONG\n");
        ERR++;
        return;
    }
    CODE[CX].F=X; CODE[CX].L=Y; CODE[CX].A=Z;
    CX++;
} /*GEN*/
//---------------------------------------------------------------------------
void MainWindow::TEST(SYMSET S1, SYMSET S2, int N) {
    if (!SymIn(SYM,S1)) {
        Error(N);
        while (!SymIn(SYM,SymSetUnion(S1,S2))) GetSym();
    }
} /*TEST*/
//---------------------------------------------------------------------------
void MainWindow::ENTER(OBJECTS K, int LEV, int &TX, int &DX) { /*ENTER OBJECT INTO TABLE*/
    TX++;
    strcpy(TABLE[TX].NAME,ID); TABLE[TX].KIND=K;
    TABLE[TX].TYPE=TYPE_INT;
    switch (K) {
    case CONSTANT:
        if (SYM==CHARSYM) TABLE[TX].TYPE=TYPE_CHAR;
        if (NUM>AMAX) { Error(31); NUM=0; }
        TABLE[TX].VAL=NUM;
        break;
    case VARIABLE:
        TABLE[TX].TYPE=DECLTYPE;
        TABLE[TX].vp.LEVEL=LEV; TABLE[TX].vp.ADR=DX; DX++;
        break;
    case PROCEDUR:
        TABLE[TX].vp.LEVEL=LEV;
        break;
    case FUNCTION:
        TABLE[TX].vp.LEVEL=LEV;
        TABLE[TX].vp.RETADR=DX;
        DX++;
        break;
    }
} /*ENTER*/
//---------------------------------------------------------------------------
int MainWindow::POSITION(ALFA ID, int TX) { /*FIND IDENTIFIER IN TABLE*/
    int i=TX;
    strcpy(TABLE[0].NAME,ID);
    while (strcmp(TABLE[i].NAME,ID)!=0) i--;
    return i;
} /*POSITION*/
//---------------------------------------------------------------------------
void MainWindow::ConstDeclaration(int LEV,int &TX,int &DX) {
    if (SYM==IDENT) {
        GetSym();
        if (SYM==EQL||SYM==BECOMES) {
            if (SYM==BECOMES) Error(1);
            GetSym();
            if (SYM==NUMBER || SYM==CHARSYM) { ENTER(CONSTANT,LEV,TX,DX); GetSym(); }
            else Error(2);
        }
        else Error(3);
    }
    else Error(4);
} /*ConstDeclaration()*/
//---------------------------------------------------------------------------
void MainWindow::VarDeclaration(int LEV,int &TX,int &DX) {
    if (SYM==IDENT) { ENTER(VARIABLE,LEV,TX,DX); GetSym(); }
    else Error(4);
} /*VarDeclaration()*/
//---------------------------------------------------------------------------
void MainWindow::ListCode(int CX0) {  /*LIST CODE GENERATED FOR THIS Block*/
    if(visibleRadioButton->isChecked())
        for (int i=CX0; i<CX; i++) {
            string s=to_string(i);
            while(s.length()<3)s=" "+s;
            s=s+" "+MNEMONIC[CODE[i].F]+" "+to_string(CODE[i].L)+" "+to_string(CODE[i].A);
            //      Form1->printfs(s.c_str());
            printfs(s.c_str());
            //      fprintf(FOUT,"%3d%5s%4d%4d\n",i,MNEMONIC[CODE[i].F],CODE[i].L,CODE[i].A);
            fprintf(FOUT,"%s\n",s.c_str());
        }
} /*ListCode()*/
//---------------------------------------------------------------------------
void MainWindow::FACTOR(SYMSET FSYS, int LEV, int &TX) {
    int i;
    TEST(FACBEGSYS,FSYS,24);
    while (SymIn(SYM,FACBEGSYS)) {

        if (SYM==IDENT) {
            i=POSITION(ID,TX);
            if (i==0) Error(11);
            else
                switch (TABLE[i].KIND) {
                case CONSTANT:
                    GEN(LIT,0,TABLE[i].VAL);
                    break;
                case VARIABLE:
                    GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                    break;
                case PROCEDUR:
                    Error(21);
                    break;
                case FUNCTION:
                    GEN(CAL,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                    GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.RETADR);
                    break;
                }
            GetSym();

            if(i!=0 && TABLE[i].KIND==VARIABLE && (SYM==INCSYM || SYM==DECSYM)) {
                GEN(LIT,0,1);
                if(SYM==INCSYM) {
                    GEN(OPR,0,2);
                    GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                    GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                    GEN(LIT,0,1);
                    GEN(OPR,0,3);
                }
                else {
                    GEN(OPR,0,3);
                    GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                    GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                    GEN(LIT,0,1);
                    GEN(OPR,0,2);
                }
                GetSym();
            }
            else if(SYM==INCSYM || SYM==DECSYM) {
                Error(12);
                GetSym();
            }
        }
        else if (SYM==NUMBER || SYM==CHARSYM) {
            if (NUM>AMAX) { Error(31); NUM=0; }
            GEN(LIT,0,NUM); GetSym();
        }
        else if (SYM==LPAREN) {
            GetSym(); EXPRESSION(SymSetAdd(RPAREN,FSYS),LEV,TX);
            if (SYM==RPAREN) GetSym();
            else Error(22);
        }
        TEST(FSYS,FACBEGSYS,23);
    }
}/*FACTOR*/
//---------------------------------------------------------------------------
void MainWindow::TERM(SYMSET FSYS, int LEV, int &TX) {  /*TERM*/
    SYMBOL MULOP;
    FACTOR(SymSetUnion(FSYS,SymSetNew(TIMES,SLASH,INCSYM,DECSYM)), LEV,TX);
    while (SYM==TIMES || SYM==SLASH) {
        MULOP=SYM;  GetSym();
        FACTOR(SymSetUnion(FSYS,SymSetNew(TIMES,SLASH,INCSYM,DECSYM)),LEV,TX);
        if (MULOP==TIMES) GEN(OPR,0,4);
        else GEN(OPR,0,5);
    }
} /*TERM*/
//---------------------------------------------------------------------------
void MainWindow::EXPRESSION(SYMSET FSYS, int LEV, int &TX) {
    SYMBOL ADDOP;
    int i;
    if (SYM==PLUS || SYM==MINUS) {
        ADDOP=SYM; GetSym();
        TERM(SymSetUnion(FSYS,SymSetNew(PLUS,MINUS,INCSYM,DECSYM)),LEV,TX);
        if (ADDOP==MINUS) GEN(OPR,0,1);
    }
    else if(SYM==INCSYM) {
        GetSym();
        if(SYM==IDENT) {
            i=POSITION(ID,TX);
            if(i==0) Error(11);
            else if(TABLE[i].KIND!=VARIABLE) {
                Error(12);
                i=0;
            }
            if(i!=0) {
                GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                GEN(LIT,0,1);
                GEN(OPR,0,2);
                GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
            }
            GetSym();
        }
        else Error(45);
    }
    else if(SYM==DECSYM) {
        GetSym();
        if(SYM==IDENT) {
            i=POSITION(ID,TX);
            if(i==0) Error(11);
            else if(TABLE[i].KIND!=VARIABLE) {
                Error(12);
                i=0;
            }
            if(i!=0) {
                GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                GEN(LIT,0,1);
                GEN(OPR,0,3);
                GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
            }
            GetSym();
        }
        else Error(45);
    }
    else TERM(SymSetUnion(FSYS,SymSetNew(PLUS,MINUS,INCSYM,DECSYM)),LEV,TX);
    while (SYM==PLUS || SYM==MINUS) {
        ADDOP=SYM; GetSym();
        TERM(SymSetUnion(FSYS,SymSetNew(PLUS,MINUS,INCSYM,DECSYM)),LEV,TX);
        if (ADDOP==PLUS) GEN(OPR,0,2);
        else GEN(OPR,0,3);
    }
} /*EXPRESSION*/
//---------------------------------------------------------------------------
void MainWindow::CONDITION(SYMSET FSYS,int LEV,int &TX) {
    SYMBOL RELOP;
    if (SYM==ODDSYM) { GetSym(); EXPRESSION(FSYS,LEV,TX); GEN(OPR,0,6); }
    else {
        EXPRESSION(SymSetUnion(SymSetNew(EQL,NEQ,LSS,LEQ,GTR,GEQ),FSYS),LEV,TX);
        if (!SymIn(SYM,SymSetNew(EQL,NEQ,LSS,LEQ,GTR,GEQ))) Error(20);
        else {
            RELOP=SYM; GetSym(); EXPRESSION(FSYS,LEV,TX);
            switch (RELOP) {
            case EQL: GEN(OPR,0,8);  break;
            case NEQ: GEN(OPR,0,9);  break;
            case LSS: GEN(OPR,0,10); break;
            case GEQ: GEN(OPR,0,11); break;
            case GTR: GEN(OPR,0,12); break;
            case LEQ: GEN(OPR,0,13); break;
            default:break;
            }
        }
    }
} /*CONDITION*/
void MainWindow::STATEMENT(SYMSET FSYS,int LEV,int &TX) {   /*STATEMENT*/
    int i,CX1,CX2,CX3;
    switch (SYM) {
    case IDENT:
        i=POSITION(ID,TX);
        if (i==0) Error(11);
        else
            if (TABLE[i].KIND!=VARIABLE) { /*ASSIGNMENT TO NON-VARIABLE*/
                Error(12); i=0;
            }

        GetSym();

        if (SYM==BECOMES) {
            GetSym();
            EXPRESSION(FSYS,LEV,TX);
            if (i!=0) GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
        }
        else if (SYM==TIMESE) {
            if (i!=0) GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
            GetSym();
            EXPRESSION(FSYS,LEV,TX);
            GEN(OPR,0,4);
            if (i!=0) GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
        }
        else if (SYM==SLASHE) {
            if (i!=0) GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
            GetSym();
            EXPRESSION(FSYS,LEV,TX);
            GEN(OPR,0,5);
            if (i!=0) GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
        }
        else if(SYM==INCSYM) {
            if(i!=0) {
                GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                GEN(LIT,0,1);
                GEN(OPR,0,2);
                GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
            }
            GetSym();
        }
        else if(SYM==DECSYM) {
            if(i!=0) {
                GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                GEN(LIT,0,1);
                GEN(OPR,0,3);
                GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
            }
            GetSym();
        }
        else {
            Error(13);
        }
        break;

    case INCSYM:
        GetSym();
        if(SYM==IDENT){
            i=POSITION(ID,TX);
            if(i==0) Error(11);
            else if(TABLE[i].KIND!=VARIABLE){
                Error(12);
                i=0;
            }
            if(i!=0) {
                GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                GEN(LIT,0,1);
                GEN(OPR,0,2);
                GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
            }
            GetSym();
        }
        else Error(45);
        break;

    case DECSYM:
        GetSym();
        if(SYM==IDENT){
            i=POSITION(ID,TX);
            if(i==0) Error(11);
            else if(TABLE[i].KIND!=VARIABLE){
                Error(12);
                i=0;
            }
            if(i!=0) {
                GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                GEN(LIT,0,1);
                GEN(OPR,0,3);
                GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
            }
            GetSym();
        }
        else Error(45);
        break;

    case READSYM:
        GetSym();
        if (SYM!=LPAREN) Error(34);
        else
            do {
                GetSym();
                if (SYM==IDENT) i=POSITION(ID,TX);
                else i=0;
                if (i==0) Error(35);
                else {
                    if (TABLE[i].TYPE==TYPE_CHAR) GEN(OPR,0,18);
                    else GEN(OPR,0,16);
                    GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                }
                GetSym();
            }while(SYM==COMMA);
        if (SYM!=RPAREN) {
            Error(33);
            while (!SymIn(SYM,FSYS)) GetSym();
        }
        else GetSym();
        break; /* READSYM */

    case WRITESYM:
        GetSym();
        if (SYM==LPAREN) {
            do {
                GetSym();
                if (SYM==CHARSYM) {
                    GEN(LIT,0,NUM);
                    GEN(OPR,0,17);
                    GetSym();
                }
                else if (SYM==IDENT && (i=POSITION(ID,TX))!=0 &&
                         ((TABLE[i].KIND==VARIABLE && TABLE[i].TYPE==TYPE_CHAR) ||
                          (TABLE[i].KIND==CONSTANT && TABLE[i].TYPE==TYPE_CHAR))) {
                    EXPRESSION(SymSetUnion(SymSetNew(RPAREN,COMMA),FSYS),LEV,TX);
                    GEN(OPR,0,17);
                }
                else {
                    EXPRESSION(SymSetUnion(SymSetNew(RPAREN,COMMA),FSYS),LEV,TX);
                    GEN(OPR,0,14);
                }
            }while(SYM==COMMA);
            if (SYM!=RPAREN) Error(33);
            else GetSym();
        }
        GEN(OPR,0,15);
        break; /*WRITESYM*/

    case CALLSYM:
        GetSym();
        if (SYM!=IDENT) Error(14);
        else {
            i=POSITION(ID,TX);
            if (i==0) Error(11);
            else
                if (TABLE[i].KIND==PROCEDUR || TABLE[i].KIND==FUNCTION)
                    GEN(CAL,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
                else Error(15);
            GetSym();
        }
        break;

    case IFSYM:
    {
        GetSym();
        CONDITION(SymSetUnion(SymSetNew(THENSYM),FSYS),LEV,TX);

        if (SYM==THENSYM) GetSym();
        else Error(16);

        int jpc_index = CX;
        GEN(JPC,0,0);

        STATEMENT(SymSetUnion(SymSetNew(ELSESYM),FSYS),LEV,TX);

        if(SYM == ELSESYM)
        {
            GetSym();

            int jmp_index = CX;
            GEN(JMP,0,0);

            CODE[jpc_index].A = CX;

            STATEMENT(FSYS,LEV,TX);

            CODE[jmp_index].A = CX;
        }
        else
        {
            CODE[jpc_index].A = CX;
        }
    }
    break;

    case BEGINSYM:
        GetSym();
        STATEMENT(SymSetUnion(SymSetNew(SEMICOLON,ENDSYM),FSYS),LEV,TX);
        while (SymIn(SYM, SymSetAdd(SEMICOLON,STATBEGSYS))) {
            if (SYM==SEMICOLON) GetSym();
            else Error(10);
            STATEMENT(SymSetUnion(SymSetNew(SEMICOLON,ENDSYM),FSYS),LEV,TX);
        }
        if (SYM==ENDSYM) GetSym();
        else Error(17);
        break;

    case WHILESYM:
        CX1=CX; GetSym(); CONDITION(SymSetAdd(DOSYM,FSYS),LEV,TX);
        CX2=CX; GEN(JPC,0,0);
        if (SYM==DOSYM) GetSym();
        else Error(18);
        STATEMENT(FSYS,LEV,TX);
        GEN(JMP,0,CX1);
        CODE[CX2].A=CX;
        break;

    case FORSYM:
        GetSym();
        i=0;
        if(SYM!=IDENT) Error(47);
        else i=POSITION(ID,TX);
        if(i==0) Error(11);
        else if(TABLE[i].KIND!=VARIABLE){
            Error(12); i=0;
        }
        GetSym();
        if(SYM==BECOMES) GetSym();
        else Error(13);

        EXPRESSION(SymSetUnion(SymSetNew(STEPSYM),FSYS),LEV,TX);
        if(i!=0) GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
        if(SYM==STEPSYM) GetSym();
        else Error(46);
        CX1=CX;
        GEN(JMP,0,0);
        CX3=CX;

        EXPRESSION(SymSetUnion(SymSetNew(UNTILSYM),FSYS),LEV,TX);
        if(i!=0) {
            GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
            GEN(OPR,0,2);
            GEN(STO,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
        }
        if(SYM==UNTILSYM) GetSym();
        else Error(47);
        CODE[CX1].A=CX;

        EXPRESSION(SymSetUnion(SymSetNew(DOSYM),FSYS),LEV,TX);
        if(i!=0) {
            GEN(LOD,LEV-TABLE[i].vp.LEVEL,TABLE[i].vp.ADR);
            GEN(OPR,0,11);
        }
        CX2=CX;
        GEN(JPC,0,0);
        if(SYM==DOSYM) GetSym();
        else Error(48);

        STATEMENT(FSYS,LEV,TX);
        GEN(JMP,0,CX3);
        CODE[CX2].A=CX;
        break;
    case STEPSYM:
        GetSym();
        printfs("保留字：STEPSYM");
        break;
    case UNTILSYM:
        GetSym();
        printfs("保留字：UNTILSYM");
        break;
    case RETURNSYM:
        GetSym();
        if (CURRENT_FUNCTION!=0) {
            EXPRESSION(FSYS,LEV,TX);
            GEN(STA,LEV-TABLE[CURRENT_FUNCTION].vp.LEVEL,TABLE[CURRENT_FUNCTION].vp.RETADR);
            GEN(RET,0,0);
        }
        else {
            Error(51);
        }
        break;
    case DOSYM:
        GetSym();
        printfs("保留字：DOSYM");
        break;
    case AND:
        GetSym();
        printfs("运算符：& ");
        break;
    case OR:
        GetSym();
        printfs("运算符：|");
        break;
    case NOT:
        GetSym();
        printfs("运算符：!");
        break;
    default:break;
    }
    TEST(FSYS,SymSetNULL(),19);
} /*STATEMENT*/
//---------------------------------------------------------------------------
void MainWindow::Block(int LEV, int TX, SYMSET FSYS) {
    int DX=3;    /*DATA ALLOCATION INDEX*/
    int TX0=TX;  /*INITIAL TABLE INDEX*/
    int CX0=CX;  /*INITIAL CODE INDEX*/
    TABLE[TX].vp.ADR=CX; GEN(JMP,0,0);
    if (LEV>LEVMAX) Error(32);
    do {
        if (SYM==CONSTSYM) {
            GetSym();
            do {
                ConstDeclaration(LEV,TX,DX);
                while (SYM==COMMA) {
                    GetSym();  ConstDeclaration(LEV,TX,DX);
                }
                if (SYM==SEMICOLON) GetSym();
                else Error(5);
            }while(SYM==IDENT);
        }
        if (SYM==VARSYM) {
            GetSym();
            do {
                DECLTYPE=TYPE_INT;
                VarDeclaration(LEV,TX,DX);
                while (SYM==COMMA) { GetSym(); VarDeclaration(LEV,TX,DX); }
                if (SYM==SEMICOLON) GetSym();
                else Error(5);
            }while(SYM==IDENT);
        }
        if (SYM==CHARTYPE) {
            GetSym();
            do {
                DECLTYPE=TYPE_CHAR;
                VarDeclaration(LEV,TX,DX);
                while (SYM==COMMA) { GetSym(); VarDeclaration(LEV,TX,DX); }
                if (SYM==SEMICOLON) GetSym();
                else Error(5);
            }while(SYM==IDENT);
            DECLTYPE=TYPE_INT;
        }
        while ( SYM==PROCSYM || SYM==FUNCSYM) {
            bool isFunction = (SYM==FUNCSYM);
            int savedFunction=CURRENT_FUNCTION;
            GetSym();
            if (SYM==IDENT) {
                ENTER(isFunction ? FUNCTION : PROCEDUR,LEV,TX,DX);
                int declared=TX;
                GetSym();
                CURRENT_FUNCTION=isFunction ? declared : 0;
            }
            else Error(4);
            if (SYM==SEMICOLON) GetSym();
            else Error(5);
            Block(LEV+1,TX,SymSetAdd(SEMICOLON,FSYS));
            CURRENT_FUNCTION=savedFunction;
            if (SYM==SEMICOLON) {
                GetSym();
                TEST(SymSetUnion(SymSetNew(IDENT,PROCSYM,FUNCSYM),STATBEGSYS),FSYS,6);
            }
            else Error(5);
        }
        TEST(SymSetAdd(IDENT,STATBEGSYS), DECLBEGSYS,7);
    }while(SymIn(SYM,DECLBEGSYS));
    CODE[TABLE[TX0].vp.ADR].A=CX;
    TABLE[TX0].vp.ADR=CX;   /*START ADDR OF CODE*/
    TABLE[TX0].vp.SIZE=DX;  /*SIZE OF DATA SEGMENT*/
    GEN(INI,0,DX);
    STATEMENT(SymSetUnion(SymSetNew(SEMICOLON,ENDSYM),FSYS),LEV,TX);
    GEN(OPR,0,0);  /*RETURN*/
    TEST(FSYS,SymSetNULL(),8);
    ListCode(CX0);
} /*Block*/
//---------------------------------------------------------------------------
int MainWindow::BASE(int L,int B,int S[]) {
    int B1=B; /*FIND BASE L LEVELS DOWN*/
    while (L>0) { B1=S[B1]; L=L-1; }
    return B1;
} /*BASE*/
//---------------------------------------------------------------------------
void MainWindow::Interpret() {
    const int STACKSIZE = 500;
    int P,B,T; 		/*PROGRAM BASE TOPSTACK REGISTERS*/
    INSTRUCTION I;
    int S[STACKSIZE];  	/*DATASTORE*/
    //  Form1->printfs("~~~ RUN PL0 ~~~");
    printfs("~~~ RUN PL0 ~~~");
    fprintf(FOUT,"~~~ RUN PL0 ~~~\n");
    T=0; B=1; P=0;
    S[1]=0; S[2]=0; S[3]=0;
    do {
        I=CODE[P]; P=P+1;
        switch (I.F) {
        case LIT: T++; S[T]=I.A; break;
        case OPR:
            switch (I.A) { /*OPERATOR*/
            case 0: /*RETURN*/ T=B-1; P=S[T+3]; B=S[T+2]; break;
            case 1: S[T]=-S[T];  break;
            case 2: T--; S[T]=S[T]+S[T+1];   break;
            case 3: T--; S[T]=S[T]-S[T+1];   break;
            case 4: T--; S[T]=S[T]*S[T+1];   break;
            case 5: T--; S[T]=S[T]/S[T+1]; break;
            case 6: S[T]=(S[T]%2!=0);        break;
            case 8: T--; S[T]=S[T]==S[T+1];  break;
            case 9: T--; S[T]=S[T]!=S[T+1];  break;
            case 10: T--; S[T]=S[T]<S[T+1];   break;
            case 11: T--; S[T]=S[T]>=S[T+1];  break;
            case 12: T--; S[T]=S[T]>S[T+1];   break;
            case 13: T--; S[T]=S[T]<=S[T+1];  break;
            case 14: printls("",S[T]); fprintf(FOUT,"%d\n",S[T]); T--;
                break;
            case 15: /*Form1->printfs(""); fprintf(FOUT,"\n"); */ break;
            case 16: T++;  //S[T]=InputBox("输入","请键盘输入：", 0).ToInt();
            {
                bool ok;
                int in=QInputDialog::getInt(this,tr(" 输入"),tr("请键盘输入："),0,0,200,2,&ok);
                if(ok){
                    S[T]=in;
                }else{
                    S[T]=0;
                }
                printls("? ",S[T]); fprintf(FOUT,"? %d\n",S[T]);
                break;
            }
            case 17:
                printcs((char)S[T]);
                fprintf(FOUT,"%c\n",(char)S[T]);
                T--;
                break;
            case 18:
            {
                bool ok;
                QString in=QInputDialog::getText(this,tr(" 输入"),tr("请输入字符："),QLineEdit::Normal,"",&ok);
                T++;
                if(ok && !in.isEmpty()) S[T]=in.at(0).toLatin1();
                else S[T]=0;
                printcs((char)S[T]);
                fprintf(FOUT,"? %c\n",(char)S[T]);
                break;
            }
            }
            break;
        case LOD: T++; S[T]=S[BASE(I.L,B,S)+I.A]; break;
        case STO: S[BASE(I.L,B,S)+I.A]=S[T]; T--; break;
        case CAL: /*GENERAT NEW Block MARK*/
            S[T+1]=BASE(I.L,B,S); S[T+2]=B; S[T+3]=P;
            B=T+1; P=I.A; break;
        case INI: T=T+I.A;  break;
        case JMP: P=I.A; break;
        case JPC: if (S[T]==0) P=I.A;  T--;  break;
        case LDA: T++; S[T]=BASE(I.L,B,S)+I.A; break;
        case STA: S[BASE(I.L,B,S)+I.A]=S[T]; T--; break;
        case RET: T=B-1; P=S[T+3]; B=S[T+2]; break;
        case FRC: break;
        } /*switch*/
    }while(P!=0);
    //  Form1->printfs("~~~ END PL0 ~~~");
    printfs("~~~ END PL0 ~~~");
    fprintf(FOUT,"~~~ END PL0 ~~~\n");
} /*Interpret*/
//---------------------------------------------------------------------------

void MainWindow::runClicked(){
    for (CH=' '; CH< '^' + 1; CH++) SSYM[CH]=NUL;
    strcpy(KWORD[ 1],"BEGIN");    strcpy(KWORD[ 2],"CALL");
    strcpy(KWORD[ 3],"CHAR");     strcpy(KWORD[ 4],"CONST");
    strcpy(KWORD[ 5],"DO");       strcpy(KWORD[ 6],"ELSE");
    strcpy(KWORD[ 7],"END");      strcpy(KWORD[ 8],"FOR");
    strcpy(KWORD[ 9],"FUNCTION"); strcpy(KWORD[10],"IF");
    strcpy(KWORD[11],"ODD");      strcpy(KWORD[12],"PROCEDURE");
    strcpy(KWORD[13],"PROGRAM");  strcpy(KWORD[14],"READ");
    strcpy(KWORD[15],"RETURN");   strcpy(KWORD[16],"STEP");
    strcpy(KWORD[17],"THEN");     strcpy(KWORD[18],"UNTIL");
    strcpy(KWORD[19],"VAR");      strcpy(KWORD[20],"WHILE");
    strcpy(KWORD[21],"WRITE");
    WSYM[ 1]=BEGINSYM;   WSYM[ 2]=CALLSYM;
    WSYM[ 3]=CHARTYPE;   WSYM[ 4]=CONSTSYM;
    WSYM[ 5]=DOSYM;      WSYM[ 6]=ELSESYM;
    WSYM[ 7]=ENDSYM;     WSYM[ 8]=FORSYM;
    WSYM[ 9]=FUNCSYM;    WSYM[10]=IFSYM;
    WSYM[11]=ODDSYM;     WSYM[12]=PROCSYM;
    WSYM[13]=PROGSYM;    WSYM[14]=READSYM;
    WSYM[15]=RETURNSYM;  WSYM[16]=STEPSYM;
    WSYM[17]=THENSYM;    WSYM[18]=UNTILSYM;
    WSYM[19]=VARSYM;     WSYM[20]=WHILESYM;
    WSYM[21]=WRITESYM;
    SSYM['+']=PLUS;      SSYM['-']=MINUS;
    SSYM['*']=TIMES;     SSYM['/']=SLASH;
    SSYM['(']=LPAREN;    SSYM[')']=RPAREN;
    SSYM['=']=EQL;       SSYM[',']=COMMA;
    SSYM['.']=PERIOD;    //SSYM['#']=NEQ;
    SSYM[';']=SEMICOLON; SSYM['&']=AND;
    SSYM['!']=NOT;

    strcpy(MNEMONIC[LIT],"LIT");   strcpy(MNEMONIC[OPR],"OPR");
    strcpy(MNEMONIC[LOD],"LOD");   strcpy(MNEMONIC[STO],"STO");
    strcpy(MNEMONIC[CAL],"CAL");   strcpy(MNEMONIC[INI],"INI");
    strcpy(MNEMONIC[JMP],"JMP");   strcpy(MNEMONIC[JPC],"JPC");
    strcpy(MNEMONIC[LDA],"LDA");   strcpy(MNEMONIC[STA],"STA");
    strcpy(MNEMONIC[RET],"RET");   strcpy(MNEMONIC[FRC],"FRC");

    DECLBEGSYS=(int*)malloc(sizeof(int)*SYMNUM);
    STATBEGSYS=(int*)malloc(sizeof(int)*SYMNUM);
    FACBEGSYS =(int*)malloc(sizeof(int)*SYMNUM);
    for(int j=0; j<SYMNUM; j++) {
        DECLBEGSYS[j]=0;  STATBEGSYS[j]=0;  FACBEGSYS[j] =0;
    }
    DECLBEGSYS[CONSTSYM]=1;
    DECLBEGSYS[VARSYM]=1;
    DECLBEGSYS[PROCSYM]=1;
    DECLBEGSYS[CHARTYPE]=1;
    DECLBEGSYS[FUNCSYM]=1;
    STATBEGSYS[BEGINSYM]=1;
    STATBEGSYS[CALLSYM]=1;
    STATBEGSYS[IFSYM]=1;
    STATBEGSYS[IFSYM]=1;
    STATBEGSYS[WHILESYM]=1;
    STATBEGSYS[WRITESYM]=1;
    FACBEGSYS[IDENT] =1;
    FACBEGSYS[NUMBER]=1;
    FACBEGSYS[LPAREN]=1;
    FACBEGSYS[CHARSYM]=1;
    STATBEGSYS[FORSYM] = 1;
    STATBEGSYS[STEPSYM] = 1;
    STATBEGSYS[UNTILSYM] = 1;
    STATBEGSYS[RETURNSYM] = 1;
    STATBEGSYS[DOSYM] = 1;
    STATBEGSYS[TIMESE] = 1;
    STATBEGSYS[SLASHE] = 1;
    STATBEGSYS[AND] = 1;
    STATBEGSYS[OR] = 1;
    STATBEGSYS[NOT] = 1;
    STATBEGSYS[INCSYM] = 1;
    STATBEGSYS[DECSYM] = 1;
    STATBEGSYS[RETURNSYM] = 1;

    DECLTYPE=TYPE_INT;
    CURRENT_FUNCTION=0;

    string filename = sourceLineEdit->text().trimmed().toStdString();
    if (filename.empty()) {
        QMessageBox::warning(this, tr("PL0"), tr("请输入源程序名？"));
        return;
    }
    if (filename.length()<4 || filename.substr(filename.length()-4)!=".PL0") filename += ".PL0";

    string pl0name = filename;
    FIN=fopen(pl0name.c_str(),"r");
    if (!FIN) {
        pl0name = string(__FILE__);
        size_t slash = pl0name.find_last_of("\\/");
        if (slash != string::npos) pl0name = pl0name.substr(0,slash+1) + filename;
        else pl0name = filename;
        FIN=fopen(pl0name.c_str(),"r");
    }
    if (!FIN) {
        QString msg = tr("找不到源程序文件：%1").arg(QString::fromStdString(filename));
        printfs(msg.toLocal8Bit().constData());
        QMessageBox::warning(this, tr("PL0"), msg);
        return;
    }

    string codname = pl0name;
    size_t dot = codname.find_last_of('.');
    if (dot != string::npos) codname = codname.substr(0,dot);
    codname += ".COD";
    {
        FOUT=fopen(codname.c_str(),"w");
        if (!FOUT) {
            fclose(FIN);
            FIN = nullptr;
            QString msg = tr("鏃犳硶鍐欏叆鐩爣浠ｇ爜鏂囦欢锛?1").arg(QString::fromStdString(codname));
            printfs(msg.toLocal8Bit().constData());
            QMessageBox::warning(this, tr("PL0"), msg);
            return;
        }
        //Form1->printfs("=== COMPILE PL0 ===");
        printfs("=== COMPILE PL0 ===");
        fprintf(FOUT,"=== COMPILE PL0 ===\n");
        ERR=0;
        EOFERROR=false;
        CC=0; CX=0; LL=0; CH=' '; GetSym();
        if (SYM!=PROGSYM) Error(0);
        else {
            GetSym();
            if (SYM!=IDENT) Error(0);
            else {
                GetSym();
                if (SYM!=SEMICOLON) Error(5);
                else GetSym();
            }
        }
        Block(0,0,SymSetAdd(PERIOD,SymSetUnion(DECLBEGSYS,STATBEGSYS)));
        if (SYM!=PERIOD) Error(9);
        if (ERR==0) Interpret();
        else {
            //Form1->printfs("ERROR IN PL/0 PROGRAM");
            printfs("ERROR IN PL/0 PROGRAM");
            fprintf(FOUT,"ERROR IN PL/0 PROGRAM");
        }
        fprintf(FOUT,"\n"); fclose(FOUT); fclose(FIN);
        FOUT = nullptr;
        FIN = nullptr;
    }
}


