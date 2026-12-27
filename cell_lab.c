/* cell_lab.c — Cell Fission Lab, stage 9
 *
 * A toy model: a population of cells, each carrying a full life-course script
 * (0..100 years), feeding from one shared pool, governed by a resource
 * allocation table. Twelve tiny luck/doom balls wander a 32x32 grid; whoever
 * they hit gets a gift or a blow.
 *
 * Authors: Yves Myn (hypotheses) & Ruolin (implementation, data)
 * License: MIT
 *
 * Build (Windows): gcc -O2 -static -o cell_lab cell_lab.c -lpsapi -lm
 * Build (Linux/macOS): gcc -O2 -o cell_lab cell_lab.c -lm
 * Run: ./cell_lab <ticks> <unit> <birth_thr> <birth_permille> <land> \
 *                 <transfer_permille> <drift_permille> <dist_mode> <balls>
 *      dist_mode: 0=array order, 1=even share, 2=children first
 *      balls:     0=off, 1=on
 *
 * 落地：每个细胞背着一整条命程（0..100 岁，每岁一格），不是背一个随机数
 *   幼年(0-6)   纯消耗，无产出
 *   求学(7-22)  消耗，无产出
 *   工作(23-60) 产出 unit，自己留下盈余
 *   老年(61+)   产出归零，消耗上升（医疗）
 *   死亡：按真实生命表的年龄别风险掷骰（Gompertz-Makeham + 婴儿期）
 *   生育：23-38 岁、家底够、公共池有余 → 生一个，父子分摊
 *
 * 关键：模型里没有任何"调参出来的平衡"，平衡是命程算出来的
 *   工作人口产出 → 供养非工作人口 → 抚养比决定能不能活 → 谁能活改变年龄结构 → 又改变抚养比
 *
 * 跑法：seed7.exe <ticks> <unit产出> <生育门槛能量> <生育概率千分>
 */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#define MULT  1099511628211ULL
#define BASIS 0xcbf29ce484222325ULL
static uint64_t fnv1a(const void *d, size_t n, uint64_t h){
    const unsigned char *p=(const unsigned char*)d;
    for(size_t i=0;i<n;i++){ h ^= (uint64_t)p[i]; h *= MULT; }
    return h;
}

#define ARENA_RESERVE (512ULL*1024*1024)
#define ARENA_COMMIT  (16ULL*1024*1024)
#define CELL_SIZE     128
#define SLOTS         8192
#define MAX_CELLS     6000
#define TICK_PER_YEAR 500
#define MAX_AGE       100

#define O_ID 0
#define O_PARENT 8
#define O_BORN 16
#define O_GEN 20
#define O_ENERGY 24
#define O_CONN 28
#define O_WAKE 32
#define O_RULE 36
#define O_PHASE 38
#define O_NINSTR 40
#define O_FLAGS 42
#define O_AGE 44      /* 当前年龄（岁） */
#define O_GQ  72      /* 产出系数（千分，1000=标准；可遗传、向上漂） */
#define O_X   76      /* 所在格 x（0..31） */
#define O_Y   78      /* 所在格 y（0..31） */

static unsigned char *A;
static uint32_t slot_of[MAX_CELLS];
static int      n_active = 0;
static unsigned char used[SLOTS];

static uint64_t rng_s = 0x123456789abcdefULL;
static uint64_t rnd(void){ rng_s^=rng_s<<13; rng_s^=rng_s>>7; rng_s^=rng_s<<17; return rng_s; }
/* 0..1 的均匀数 */
static double rnd01(void){ return (double)(rnd()>>11) / 9007199254740992.0; }

static uint8_t* cellp(int slot){ return A + (size_t)slot*CELL_SIZE; }
static uint64_t g64(uint8_t*c,int o){ uint64_t v; memcpy(&v,c+o,8); return v; }
static void     p64(uint8_t*c,int o,uint64_t v){ memcpy(c+o,&v,8); }
static uint32_t g32(uint8_t*c,int o){ uint32_t v; memcpy(&v,c+o,4); return v; }
static void     p32(uint8_t*c,int o,uint32_t v){ memcpy(c+o,&v,4); }
static int32_t  gi32(uint8_t*c,int o){ int32_t v; memcpy(&v,c+o,4); return v; }
static void     pi32(uint8_t*c,int o,int32_t v){ memcpy(c+o,&v,4); }
static uint16_t g16(uint8_t*c,int o){ uint16_t v; memcpy(&v,c+o,2); return v; }
static void     p16(uint8_t*c,int o,uint16_t v){ memcpy(c+o,&v,2); }

/* ==== 命程档案：人类 0..100 岁 ==== */
/* 每年消耗（口粮 / 医疗） */
static int32_t cons_of(int age){
    if(age <= 6)  return 6;
    if(age <= 22) return 9;
    if(age <= 60) return 9;
    return 11;                      /* 老年：医疗开销上升 */
}
/* 每年产出（只有工作年龄有） */
static int32_t prod_of(int age, int32_t unit){
    if(age >= 23 && age <= 60) return unit;
    return 0;
}
/* 年龄别死亡风险（Gompertz-Makeham + 婴儿期补贴） */
static double hazard_of(int age){
    if(age <= 0) return 0.0060;
    if(age <= 4) return 0.0015;
    double h = 0.0008 + 0.00005 * exp(0.09*(double)age);
    if(h > 0.95) h = 0.95;
    return h;
}

static LARGE_INTEGER g_fq, g_c0;
static uint32_t g_ticks = 50000000;   /* 1 万"年" */
static int32_t  g_unit  = 14;
static int32_t  g_bthr  = 30;
static int      g_pb    = 120;        /* 生育概率（千分/年） */
static long long g_land = 30000;      /* 土地年度产出上限：真正的承载力天花板 */
static int      g_tr   = 500;         /* 生育时家底转给子代的比例（千分）：500=均分，800=精英剥离 */
static int      g_drift= 150;         /* 子代产出系数向上漂移的上限（千分增量上限） */

/* ==== 幸运球 / 灾难球：极小量级的东西在空间里来回撞 ==== */
#define GRIDW 32
#define GRIDN (GRIDW*GRIDW)
static int g_dist  = 0;      /* 0=按数组顺序  1=池均摊  2=幼儿优先（老人拣剩） */
static int g_balls = 0;      /* 1=球开 */
static int g_nluck = 6, g_ndoom = 6;
static int ball_pos[16], ball_kind[16], ball_n = 0;   /* kind: 1=幸运 0=灾难 */
static int grid[GRIDN];       /* 存球下标，-1 空 */
static long luck_hits = 0, doom_hits = 0;

static FILE *g_log = NULL;
static long g_seq = 0;
static uint64_t g_ph = 0;

static void logev(uint32_t t, uint64_t who, uint64_t parent, char what, int32_t e, int32_t conn, const char* why){
    if(!g_log) return;
    LARGE_INTEGER c; QueryPerformanceCounter(&c);
    uint64_t us = (uint64_t)((c.QuadPart-g_c0.QuadPart)*1000000LL/g_fq.QuadPart);
    char payload[400];
    snprintf(payload,sizeof(payload),"%ld|%u|%llu|%llu|%lld|%c|%d|%d|%016llx|%s",
        g_seq, t, (unsigned long long)us, (unsigned long long)who, (long long)parent,
        what, e, conn, (unsigned long long)rng_s, why);
    uint64_t h = fnv1a(payload, strlen(payload), g_ph);
    fprintf(g_log, "%s|%016llx\n", payload, (unsigned long long)h);
    g_ph = h; g_seq++;
    if((g_seq % 500)==0) fflush(g_log);
}

static int find_free_slot(void){
    for(int s=0;s<SLOTS;s++) if(!used[s]) return s;
    return -1;
}

int main(int argc, char** argv){
    if(argc > 1) g_ticks = (uint32_t)atoi(argv[1]);
    if(argc > 2) g_unit  = atoi(argv[2]);
    if(argc > 3) g_bthr  = atoi(argv[3]);
    if(argc > 4) g_pb    = atoi(argv[4]);
    if(argc > 5) g_land  = atoll(argv[5]);
    if(argc > 6) g_tr    = atoi(argv[6]);
    if(argc > 7) g_drift = atoi(argv[7]);
    if(argc > 8) g_dist  = atoi(argv[8]);
    if(argc > 9) g_balls = atoi(argv[9]);

    QueryPerformanceFrequency(&g_fq);
    QueryPerformanceCounter(&g_c0);

    A = (unsigned char*)VirtualAlloc(NULL,(SIZE_T)ARENA_RESERVE,MEM_RESERVE,PAGE_NOACCESS);
    if(!A){ printf("RESERVE failed\n"); return 1; }
    if(!VirtualAlloc(A,(SIZE_T)ARENA_COMMIT,MEM_COMMIT,PAGE_READWRITE)){ printf("COMMIT failed\n"); return 1; }

    /* 种子：6 个成年人，年龄错开（一个村子起步，不是一个人） */
    static const int init_age[6] = {23,28,33,38,43,48};
    for(int q=0;q<6;q++){
        uint8_t*c=cellp(q);
        memset(c,0,CELL_SIZE);
        p64(c,O_ID,(uint64_t)(q+1)); p64(c,O_PARENT,(uint64_t)-1);
        p32(c,O_BORN,0);
        p32(c,O_GEN,0);
        pi32(c,O_ENERGY,30);
        p16(c,O_RULE,7);
        pi32(c,O_AGE,init_age[q]);
        p32(c,O_GQ,1000);
        p16(c,O_X,(uint16_t)(rnd()%GRIDW));
        p16(c,O_Y,(uint16_t)(rnd()%GRIDW));
        used[q]=1; slot_of[q]=q;
    }
    n_active=6;

    uint64_t seed_hash = fnv1a(cellp(0), CELL_SIZE, BASIS);
    g_ph = seed_hash;

    g_log = fopen("log_cell.txt","wb");
    FILE *csv = fopen("eco_cell.csv","wb");
    if(!g_log || !csv){ printf("cannot open\n"); return 1; }
    /* 球初始化：极小量级的东西，撒在 32×32 的空间里 */
    for(int b=0;b<GRIDN;b++) grid[b] = -1;
    if(g_balls){
        for(int q=0;q<g_nluck && ball_n<16;q++){
            int p; do { p = (int)(rnd()%GRIDN); } while(grid[p]>=0);
            ball_pos[ball_n]=p; ball_kind[ball_n]=1; grid[p]=ball_n; ball_n++;
        }
        for(int q=0;q<g_ndoom && ball_n<16;q++){
            int p; do { p = (int)(rnd()%GRIDN); } while(grid[p]>=0);
            ball_pos[ball_n]=p; ball_kind[ball_n]=0; grid[p]=ball_n; ball_n++;
        }
    }
    fprintf(csv,"year,n,work,young,old,pool,births,deaths,mean_age10,energy_avg,starved,mean_gq,max_gq,luck,doom\n");

    long births=0, deaths_h=0, deaths_s=0, starve_events=0;
    long long pool = 0;
    int max_n = 0;
    uint32_t max_gen = 0;

    logev(0,0,(uint64_t)-1,'B',30,0,"seed;6 adults;age=23..48;unit=14");

    for(uint32_t t=1; t<g_ticks; t++){
        /* 球在空间里来回撞：极小量级、慢、谁被命中谁就是幸运或灾难 */
        if(ball_n && (t % 50) == 0){
            for(int b=0;b<ball_n;b++){
                int old = ball_pos[b];
                if(grid[old]==b) grid[old] = -1;
                int x = old % GRIDW, y = old / GRIDW;
                int nx = (x + (int)(rnd()%3) - 1 + GRIDW) % GRIDW;
                int ny = (y + (int)(rnd()%3) - 1 + GRIDW) % GRIDW;
                int np = ny*GRIDW + nx;
                if(grid[np] >= 0){ grid[old]=b; ball_pos[b]=old; continue; }
                ball_pos[b] = np; grid[np] = b;
            }
        }
        if((t % TICK_PER_YEAR) != 0) continue;
        int year = (int)(t / TICK_PER_YEAR);

        /* --- 年龄统计 --- */
        int work_n=0, young_n=0, old_n=0;
        long sum_age=0, sum_gq=0; int max_gq=0;
        long long prod_sum=0, worker_need=0, need_y=0, need_o=0;
        for(int k=0;k<n_active;k++){
            uint8_t*c=cellp(slot_of[k]);
            int age = gi32(c,O_AGE);
            sum_age += age;
            sum_gq += g32(c,O_GQ);
            if((int)g32(c,O_GQ) > max_gq) max_gq = (int)g32(c,O_GQ);
            int32_t nz = cons_of(age);
            if(age <= 22){ young_n++; need_y += nz; }
            else if(age <= 60){ work_n++; prod_sum += (long long)g_unit * (long long)g32(c,O_GQ) / 1000; worker_need += nz; }
            else { old_n++; need_o += nz; }
        }

        /* --- 毛产出进池；工作者先吃掉自己那份，剩下的才是给非工作者的 --- */
        pool += prod_sum - worker_need;
        if(pool < 0) pool = 0;
        if(pool > g_land) pool = g_land;

        /* --- 分配表：这张表就是"情"的插槽 --- */
        long long pool_y = 0, pool_o = 0;
        if(g_dist == 1){                                     /* 按需均摊 */
            long long tot = need_y + need_o;
            if(tot > 0){ pool_y = pool * need_y / tot; pool_o = pool * need_o / tot; }
        } else if(g_dist == 2){                              /* 幼儿优先，老人拣剩 */
            pool_y = (pool >= need_y) ? need_y : pool;
            pool_o = pool - pool_y;
        }

        /* --- 一年消耗：工作者自留盈余，非工作者从池里领 --- */
        int starved_now = 0;
        long sum_e = 0;
        int i = 0;
        while(i < n_active){
            int s = slot_of[i]; uint8_t*c = cellp(s);
            int age = gi32(c,O_AGE);
            int32_t unit_g = (int32_t)((long long)g_unit * (long long)g32(c,O_GQ) / 1000);
            int32_t need = cons_of(age);
            int32_t got  = 0;
            if(age >= 23 && age <= 60){
                /* 工作者：自给自足，产出已进公池，口粮从自己那份里扣 */
                got = need;
                pi32(c,O_ENERGY, gi32(c,O_ENERGY) + unit_g - need);
            } else if(g_dist == 0){
                if(pool >= need){ got = need; pool -= need; }
                else { got = (int32_t)pool; pool = 0; }
                pi32(c,O_ENERGY, gi32(c,O_ENERGY) + got - need);
            } else {
                long long *seg = (age <= 22) ? &pool_y : &pool_o;
                if(*seg >= need){ got = need; *seg -= need; }
                else { got = (int32_t)*seg; *seg = 0; }
                pi32(c,O_ENERGY, gi32(c,O_ENERGY) + got - need);
            }
            if(got < need){ starved_now++; starve_events++; }

            /* --- 死亡：两条路，命程风险 / 家底耗尽 --- */
            int32_t e = gi32(c,O_ENERGY);
            char why[96]; int dead = 0;
            if(ball_n){
                int celli = (int)g16(c,O_Y)*GRIDW + (int)g16(c,O_X);
                int b = grid[celli];
                if(b >= 0){
                    if(ball_kind[b]==1){ e += 200; pi32(c,O_ENERGY,e); luck_hits++; }
                    else { e -= 500; pi32(c,O_ENERGY,e); doom_hits++; }
                    /* 撞了就穿过去：球立刻换位置，不在原地反复收割 */
                    grid[ball_pos[b]] = -1;
                    int np2; do { np2 = (int)(rnd()%GRIDN); } while(grid[np2]>=0);
                    ball_pos[b] = np2; grid[np2] = b;
                }
            }
            if(!dead){
                if(e <= 0){
                    snprintf(why,sizeof(why),"died;starved;age=%d;gen=%u",age,(unsigned)g32(c,O_GEN));
                    dead = 1; deaths_s++;
                } else if(rnd01() < hazard_of(age)){
                    snprintf(why,sizeof(why),"died;hazard;age=%d;gen=%u",age,(unsigned)g32(c,O_GEN));
                    dead = 1; deaths_h++;
                }
            }
            if(dead){
                logev(t, g64(c,O_ID), g64(c,O_PARENT), 'D', e, 0, why);
                used[s]=0; slot_of[i]=slot_of[n_active-1]; n_active--;
                continue;
            }
            i++;
        }

        /* --- 一年生育：工作初期、家底够、池有余 --- */
        int n_now = n_active;
        for(int k=0;k<n_now && n_active<MAX_CELLS;k++){
            int s = slot_of[k]; uint8_t*c = cellp(s);
            int age = gi32(c,O_AGE);
            if(age < 23 || age > 38) continue;
            if(gi32(c,O_ENERGY) < g_bthr) continue;       /* 家底不够就不生（独身的那种） */
            if((int)(rnd()%1000) >= g_pb) continue;       /* 不是每年都生 */
            int ns = find_free_slot();
            if(ns < 0) continue;
            uint8_t *dst = cellp(ns);
            memset(dst,0,CELL_SIZE);
            uint64_t newid = (uint64_t)t*10000ULL + (uint64_t)n_active;
            p64(dst,O_ID,newid); p64(dst,O_PARENT,g64(c,O_ID));
            p32(dst,O_BORN,t);
            pi32(dst,O_AGE,0);
            p16(dst,O_X,(uint16_t)(rnd()%GRIDW));
            p16(dst,O_Y,(uint16_t)(rnd()%GRIDW));
            uint32_t gen = g32(c,O_GEN)+1; p32(dst,O_GEN,gen);
            {
                int32_t pe = gi32(c,O_ENERGY);
                int32_t tochild = (int32_t)((long long)pe * (long long)g_tr / 1000);
                if(tochild > pe) tochild = pe;
                pi32(dst,O_ENERGY, tochild);      /* 子代拿走的那一份 */
                pi32(c,O_ENERGY, pe - tochild);   /* 母体剩下的：tr 越高，母体越薄 */
            }
            {
                int32_t pg = (int32_t)g32(c,O_GQ);
                int32_t dmax = (g_drift>0? g_drift : 1);
                int32_t nq = pg + (int32_t)(rnd() % (uint32_t)dmax);
                if(nq > 1600) nq = 1600;
                p32(dst,O_GQ, (uint32_t)nq);      /* 精英提纯：只往上漂，不往下 */
            }
            used[ns]=1; slot_of[n_active]=ns; n_active++;
            births++;
            logev(t, newid, g64(c,O_ID), 'B', gi32(dst,O_ENERGY), 0, "born;age=0");
            if(gen>max_gen) max_gen=gen;
            if(n_active>max_n) max_n=n_active;
        }

        /* 一年过去：所有活体长一岁（当年出生的不算） */
        for(int k=0;k<n_active;k++){
            uint8_t*c=cellp(slot_of[k]);
            if(g32(c,O_BORN)==t) continue;
            pi32(c,O_AGE, gi32(c,O_AGE)+1);
        }

        /* --- 年度采样 --- */
        int mean_age10 = n_active ? (int)((sum_age*10)/n_active) : -1;
        fprintf(csv,"%d,%d,%d,%d,%d,%lld,%ld,%ld,%d,%lld,%d,%d,%d,%ld,%ld\n",
                year,n_active,work_n,young_n,old_n,pool,births,deaths_h+deaths_s,
                mean_age10, n_active? (long long)(sum_e/n_active) : 0, starved_now,
                n_active? (int)(sum_gq/n_active) : 0, max_gq, luck_hits, doom_hits);
        fflush(csv);
        {
            char why[220];
            snprintf(why,sizeof(why),"y=%d;n=%d;w=%d;yng=%d;old=%d;pool=%lld;b=%ld;dh=%ld;ds=%ld",
                     year,n_active,work_n,young_n,old_n,pool,births,deaths_h,deaths_s);
            logev(t, n_active? g64(cellp(slot_of[0]),O_ID):0, 0, 'T', n_active, 0, why);
        }
    }

    fclose(g_log); fclose(csv);

    int hist[11]; for(int q=0;q<11;q++) hist[q]=0;
    long sum_age=0;
    for(int k=0;k<n_active;k++){
        uint8_t*c=cellp(slot_of[k]);
        int age=gi32(c,O_AGE);
        hist[age/10]++; sum_age+=age;
    }

    printf("=== STEP10 RESULT (E0009) 分配表 + 幸运球 ===\n");
    printf("ticks/years  : %u / %d\n",(unsigned)g_ticks,(int)(g_ticks/TICK_PER_YEAR));
    printf("unit/bthr/pb : %d / %d / %d‰\n",g_unit,g_bthr,g_pb);
    printf("transfer/land: tr=%d‰ drift=%d‰ land=%lld\n",g_tr,g_drift,g_land);
    printf("dist_mode    : %d (0=数组顺序 1=均摊 2=幼儿优先)\n",g_dist);
    printf("balls        : %d (luck=%d doom=%d)\n",ball_n,g_nluck,g_ndoom);
    printf("hits luck/doom : %ld / %ld\n",luck_hits,doom_hits);
    printf("log_lines    : %ld\n",g_seq);
    printf("final_n/max_n: %d / %d\n",n_active,max_n);
    printf("births       : %ld\n",births);
    printf("deaths hazard/starve : %ld / %ld\n",deaths_h,deaths_s);
    printf("starve_events: %ld\n",starve_events);
    printf("max_gen      : %u\n",max_gen);
    printf("overall death rate = %.4f /yr\n", (double)(deaths_h+deaths_s)/(double)(g_ticks/TICK_PER_YEAR));
    printf("final_age_mean: %ld\n", n_active? sum_age/n_active : 0);
    printf("age_hist(0-9,10-19,...,100+): ");
    for(int q=0;q<11;q++) printf("%d ",hist[q]);
    printf("\nseed_hash    : %016llx\n",(unsigned long long)seed_hash);
    printf("last_chain   : %016llx\n",(unsigned long long)g_ph);
    return 0;
}
