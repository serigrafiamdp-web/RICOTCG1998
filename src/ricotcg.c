/* RICO TCG 1998 - original, small C64 card-battle engine.
 * Build: cl65 -t c64 -Oirs -o RICOTCG.PRG src/ricotcg.c
 * Test:  cc -std=c89 -Wall -Wextra -DHOST_TEST src/ricotcg.c -o test && ./test
 */
#include <stdio.h>
#include <string.h>
#ifdef HOST_TEST
#include <assert.h>
#else
#include <c64.h>
#include <conio.h>
#endif

typedef unsigned char U8;
typedef unsigned int U16;
#define NONE 255
#define DECK_N 16
#define HAND_N 8
#define CREATURE 0
#define CHARGE 1
#define REPAIR 2
#define GOAL 3

typedef struct { const char *name; U8 kind,hp,cost,damage; } Card;
static const Card cards[] = {
    {"COAL MOTH",CREATURE,7,1,2},
    {"BRASS JACKAL",CREATURE,9,2,4},
    {"EMBER CRAB",CREATURE,11,2,3},
    {"FROST NEWT",CREATURE,8,1,2},
    {"GLASS HERON",CREATURE,9,2,4},
    {"REEF GOLEM",CREATURE,12,2,3},
    {"POWER CELL",CHARGE,0,0,0},
    {"FIELD KIT",REPAIR,0,0,0}
};
static const U8 decks[2][DECK_N] = {
    {0,1,2,0,1,2,6,6,6,6,6,6,6,6,7,7},
    {3,4,5,3,4,5,6,6,6,6,6,6,6,6,7,7}
};
typedef struct { U8 id,hp,charge; } Fighter;
typedef struct {
    U8 deck[DECK_N], hand[HAND_N], n, h, score, charged, repaired;
    Fighter active,reserve;
} Player;
static Player p[2];
static U16 rng;
static U8 turn, winner;

static U16 random16(void) {
    rng = (U16)((rng ^ (rng << 7)) & 0xffffU);
    rng = (U16)((rng ^ (rng >> 9)) & 0xffffU);
    rng = (U16)((rng ^ (rng << 8)) & 0xffffU);
    return rng;
}
static void fighter(Fighter *f,U8 id) {
    f->id=id; f->hp=id==NONE?0:cards[id].hp; f->charge=0;
}
static U8 take(Player *a,U8 i) {
    U8 id=a->hand[i];
    --a->h; for(;i<a->h;++i) a->hand[i]=a->hand[i+1];
    return id;
}
static U8 find(Player *a,U8 kind) {
    U8 i;
    for(i=0;i<a->h;++i) if(cards[a->hand[i]].kind==kind) return i;
    return NONE;
}
static void draw(Player *a) {
    if(a->n && a->h<HAND_N) a->hand[a->h++]=a->deck[--a->n];
}
static void setup(U16 seed) {
    U8 side,i,j,tmp;
    memset(p,0,sizeof(p)); rng=seed?seed:1;
    turn=0; winner=NONE;
    for(side=0;side<2;++side) {
        Player *a=&p[side];
        fighter(&a->active,decks[side][0]);
        fighter(&a->reserve,decks[side][1]);
        a->n=DECK_N-2;
        memcpy(a->deck,decks[side]+2,a->n);
        for(i=a->n-1;i>0;--i) {
            j=(U8)(random16()%(i+1));
            tmp=a->deck[i];a->deck[i]=a->deck[j];a->deck[j]=tmp;
        }
        for(i=0;i<4;++i) draw(a);
    }
}
static void begin(U8 side) {
    p[side].charged=0;p[side].repaired=0;
    draw(&p[side]);
}
static U8 attach(Player *a,U8 i,U8 reserve) {
    Fighter *f=reserve?&a->reserve:&a->active;
    if(a->charged || f->id==NONE || i>=a->h ||
       cards[a->hand[i]].kind!=CHARGE || f->charge>=9) return 0;
    take(a,i);++f->charge;a->charged=1;return 1;
}
static U8 deploy(Player *a,U8 i) {
    if(a->reserve.id!=NONE || i>=a->h || cards[a->hand[i]].kind!=CREATURE) return 0;
    fighter(&a->reserve,take(a,i));return 1;
}
static U8 repair(Player *a,U8 i) {
    U8 hp;
    if(a->repaired || a->active.id==NONE || i>=a->h ||
       cards[a->hand[i]].kind!=REPAIR || a->active.hp==cards[a->active.id].hp) return 0;
    take(a,i);hp=a->active.hp+3;
    a->active.hp=hp>cards[a->active.id].hp?cards[a->active.id].hp:hp;
    a->repaired=1;return 1;
}
static U8 swap(Player *a) {
    Fighter f;
    if(a->active.id==NONE || a->reserve.id==NONE || !a->active.charge) return 0;
    --a->active.charge;f=a->active;a->active=a->reserve;a->reserve=f;
    return 1;
}
static U8 attack(U8 side) {
    Player *a=&p[side],*b=&p[side^1];
    const Card *c;
    U8 i;
    if(a->active.id==NONE || b->active.id==NONE) return 0;
    c=&cards[a->active.id];
    if(a->active.charge<c->cost) return 0;
    if(b->active.hp>c->damage) b->active.hp-=c->damage;
    else {
        ++a->score;
        if(a->score>=GOAL) {fighter(&b->active,NONE);winner=side;return 1;}
        if(b->reserve.id!=NONE) {
            b->active=b->reserve;fighter(&b->reserve,NONE);
        } else {
            i=find(b,CREATURE);
            if(i!=NONE) fighter(&b->active,take(b,i));
            else {fighter(&b->active,NONE);winner=side;}
        }
    }
    return 1;
}
static void ai(U8 side) {
    Player *a=&p[side];
    U8 i;
    i=find(a,CREATURE);if(i!=NONE) deploy(a,i);
    i=find(a,REPAIR);if(i!=NONE && a->active.hp+2<=cards[a->active.id].hp) repair(a,i);
    i=find(a,CHARGE);
    if(i!=NONE) {
        if(a->active.charge<cards[a->active.id].cost) attach(a,i,0);
        else if(a->reserve.id!=NONE) attach(a,i,1);
    }
    if(a->reserve.id!=NONE && a->active.hp<3 &&
       a->reserve.charge>=cards[a->reserve.id].cost) swap(a);
    attack(side);
}

#ifdef HOST_TEST
static void validate(void) {
    U8 i,j;
    for(i=0;i<2;++i) {
        assert(p[i].h<=HAND_N && p[i].n<=DECK_N && p[i].score<=GOAL);
        for(j=0;j<p[i].h;++j) assert(p[i].hand[j]<8);
        for(j=0;j<p[i].n;++j) assert(p[i].deck[j]<8);
        if(p[i].active.id!=NONE) {
            assert(p[i].active.id<6);
            assert(p[i].active.hp>0 && p[i].active.hp<=cards[p[i].active.id].hp);
        }
        if(p[i].reserve.id!=NONE) {
            assert(p[i].reserve.id<6);
            assert(p[i].reserve.hp>0 && p[i].reserve.hp<=cards[p[i].reserve.id].hp);
        }
    }
}
int main(void) {
    unsigned seed,t,decisions=0,draws=0;
    setup(1);begin(0);
    assert(!attach(&p[0],NONE,0));assert(!deploy(&p[0],NONE));
    assert(!attack(0));
    for(seed=1;seed<=500;++seed) {
        setup((U16)seed);
        for(t=0;t<100 && winner==NONE;++t) {
            turn=(U8)(t&1);begin(turn);ai(turn);validate();
        }
        if(winner==NONE) ++draws; else ++decisions;
    }
    printf("PASS: 500 deterministic duels; %u wins, %u turn-limit draws\n",decisions,draws);
    return 0;
}
#else

static const char *art[6][3]={
    {" /\\/\\ ","( OO )"," \\__/ "},
    {" /\\_/\\","( o o)"," /===\\"},
    {" _/\\_ ","<o==o>"," /||\\ "},
    {"  __  "," /oo\\ ","<____>"},
    {"  /\\  "," /o > ","/_/\\  "},
    {"[====]","[o  o]","|_==_|"}
};
static void line(U8 x,U8 y,const char *s) {gotoxy(x,y);cputs(s);}
static void panel(U8 x,U8 y,Fighter *f,U8 col) {
    U8 i;
    textcolor(col);
    if(f->id==NONE) {line(x,y,"-- EMPTY --");return;}
    line(x,y,cards[f->id].name);
    for(i=0;i<3;++i) line(x+2,y+1+i,art[f->id][i]);
    gotoxy(x,y+4);cprintf("HP:%2u  PWR:%u",(unsigned)f->hp,(unsigned)f->charge);
    gotoxy(x,y+5);cprintf("ATK:%u REQ:%u",(unsigned)cards[f->id].damage,(unsigned)cards[f->id].cost);
}
static void screen(const char *msg) {
    U8 i;
    clrscr();textcolor(COLOR_YELLOW);
    line(0,0,"RICO TCG 1998   |   ARENA TEST 01");
    gotoxy(0,1);cprintf("YOU %u/%u    CPU %u/%u",(unsigned)p[0].score,GOAL,(unsigned)p[1].score,GOAL);
    textcolor(COLOR_WHITE);line(0,3,"YOUR CREW");line(20,3,"RIVAL CREW");
    panel(0,4,&p[0].active,COLOR_LIGHTBLUE);
    panel(20,4,&p[1].active,COLOR_LIGHTRED);
    textcolor(COLOR_GRAY3);gotoxy(0,10);cprintf("RES: %-12s",p[0].reserve.id==NONE?(const char *)"EMPTY":cards[p[0].reserve.id].name);
    gotoxy(20,10);cprintf("RES: %s",p[1].reserve.id==NONE?(const char *)"EMPTY":cards[p[1].reserve.id].name);
    textcolor(COLOR_WHITE);
    gotoxy(0,11);cprintf("HAND:%u  DECK:%u",(unsigned)p[0].h,(unsigned)p[0].n);
    for(i=0;i<p[0].h;++i) {
        gotoxy((i&1)*20,12+i/2);
        cprintf("%u.%-14s",(unsigned)(i+1),cards[p[0].hand[i]].name);
    }
    textcolor(COLOR_CYAN);line(0,17,"A POWER    D DEPLOY    F FIELD KIT");
    line(0,18,"S SWAP     X ATTACK    P PASS");
    line(0,19,"Q QUIT");
    textcolor(COLOR_YELLOW);line(0,22,msg);
}
static U8 pick(U8 kind) {
    U8 key,i;
    if(find(&p[0],kind)==NONE) return NONE;
    line(0,23,"SELECT HAND CARD 1-8 / Q CANCEL");
    for(;;) {
        key=cgetc();
        if(key=='q'||key=='Q') return NONE;
        if(key>='1'&&key<='8') {
            i=key-'1';
            if(i<p[0].h&&cards[p[0].hand[i]].kind==kind) return i;
        }
    }
}
int main(void) {
    U8 key,i,round,seed=1;
    const char *msg;
    bgcolor(COLOR_BLACK);bordercolor(COLOR_BLUE);
    for(;;) {
        clrscr();textcolor(COLOR_YELLOW);
        line(5,6,"RICO TCG 1998");
        line(5,8,"ORIGINAL CARD BATTLE");
        line(5,11,"PRESS RETURN TO START");
        while(!kbhit()) ++seed;
        cgetc();setup(seed);round=0;
        while(winner==NONE && round<100) {
            ++round;begin(0);msg="YOUR TURN: CHOOSE AN ACTION";
            for(;;) {
                screen(msg);key=cgetc();
                if(key=='A') key='a'; if(key=='D') key='d';
                if(key=='F') key='f'; if(key=='S') key='s';
                if(key=='X') key='x'; if(key=='P') key='p'; if(key=='Q') key='q';
                if(key=='q') {winner=1;break;}
                if(key=='a') {
                    i=pick(CHARGE);
                    if(i==NONE) {msg="NO POWER CELL SELECTED";continue;}
                    line(0,23,"A ACTIVE / R RESERVE           ");
                    key=cgetc();
                    msg=attach(&p[0],i,(U8)(key=='r'||key=='R'))?"POWER ATTACHED":"CANNOT ATTACH POWER";
                } else if(key=='d') {
                    i=pick(CREATURE);msg=deploy(&p[0],i)?"RESERVE DEPLOYED":"CANNOT DEPLOY";
                } else if(key=='f') {
                    i=pick(REPAIR);msg=repair(&p[0],i)?"HP RESTORED":"CANNOT REPAIR";
                } else if(key=='s') msg=swap(&p[0])?"CREW SWAPPED":"CANNOT SWAP";
                else if(key=='x') {
                    if(attack(0)) {screen("ATTACK COMPLETE - PRESS ANY KEY");cgetc();break;}
                    msg="NOT ENOUGH POWER";
                } else if(key=='p') break;
                else msg="CHOOSE A VALID ACTION";
            }
            if(winner!=NONE) break;
            begin(1);ai(1);screen("RIVAL TURN OVER - PRESS ANY KEY");cgetc();
        }
        screen(winner==0?"YOU WIN!":winner==1?"RIVAL WINS!":"DRAW - TURN LIMIT");
        line(0,24,"RETURN FOR NEW MATCH");cgetc();++seed;
    }
    return 0;
}
#endif
