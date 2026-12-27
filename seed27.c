/* seed27.c —— E0028：加"跨级通道"参数 jump，允许一次跨两层，看能否在不抽干底座的前提下打开跃迁
 *   1) L1 停留年数（过渡带换手，直接测"人留不留得住"）
 *   2) 出生 L4 者死在 L0 的比例（P(生 L4 -> 死 L0)，活性唯一硬指标）
 *   3) L0 中出生于底座(L3+L4)的比例（"只有底层桥接高层"的检验）
 *   其余机制与参数与 seed23 完全相同，便于直接复现 Q5 基线。
 *
 * 原 seed18.c —— E0018：阶梯立体金字塔（三轴 L×Q×R）＋对称纵向回流＋按比例平面回流＋三段损耗账
 *
 * 师父定案（2026-12-27）：
 *   1) 金字塔是立体的，不是平面的；平的是"块"，不是"尖"——每层块数不同（底多顶少），
 *      但顶层至少 2 块，所以塔顶是一个台面（阶梯金字塔），不是一个人。
 *   2) 块数不能照现实人口等比缩放：上限 32768 反推每格人数，先定块数再定层宽。
 *   3) 回路口径：平面（同层块间）按比例；纵向（层间）对称（上缴=回流同值）。
 *   4) 损耗要分段记账：上缴路上、回流路上、层内池子各记一笔——"在哪损耗"必须能回答。
 *   5) 慢采样：每 sample 年记一次，要看过程不要只看结论。
 *
 * 跑法：seed18.exe <ticks> <unit> <bthr> <pb> <land> <tr> <drift> <dist> <balls> <ratchet>
 *                   <gate> <spread> <R_N> <up‰> <flat‰> <uploss‰> <downloss‰> <poolloss‰> <sample> <tag>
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
#define SLOTS         32768
#define MAX_CELLS     32768
#define TICK_PER_YEAR 500

/* ---- 阶梯金字塔的"块"：每层块数不同，底多顶少，顶层 2 块（=台面，不是尖） ---- */
#define NL 5
static const int NBLOCK[NL] = { 2, 3, 4, 6, 8 };   /* L=0 顶 → L=4 底 */
#define MAXG (NL*8*4)                              /* 8 块/层 × 4 区 上限 */
#define MAXGQ (MAX_CELLS/96)                       /* 每格粗下限提示，不强制 */

#define O_ID 0
#define O_PARENT 8
#define O_BORN 16
#define O_GEN 20
#define O_ENERGY 24
#define O_AGE 44
#define O_GQ  72
#define O_ORG 84
#define O_BL  90          /* 出生层（用于流动矩阵） */          /* 家系初代 gq（继承不变，用于测衰减） */
#define O_X   76
#define O_Y   78
#define O_FERT 80
#define O_T1  92          /* 进入 L1 的年份（0=当前不在 L1） */
#define O_G   82     /* 格号 idx（三轴打平：L,Q,R 都编在他里面） */

static unsigned char *A;
static uint32_t slot_of[MAX_CELLS];
static int      n_active = 0;
static unsigned char used[SLOTS];
static uint64_t rng_s = 0x123456789abcdefULL;
static uint64_t rnd(void){ rng_s^=rng_s<<13; rng_s^=rng_s>>7; rng_s^=rng_s<<17; return rng_s; }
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

static int32_t cons_of(int age){
    if(age <= 6)  return 6;
    if(age <= 22) return 9;
    if(age <= 60) return 9;
    return 11;
}
static double hazard_of(int age){
    if(age <= 0) return 0.0060;
    if(age <= 4) return 0.0015;
    double h = 0.0008 + 0.00005 * exp(0.09*(double)age);
    if(h > 0.95) h = 0.95;
    return h;
}
static int      g_ratchet = 0;
static double   g_hprev = 0.0;
static int      g_gate  = 0;
static int      g_press = 0;
static double   g_pressv= 0.0;
#define NEED_REF   9.0
#define GATE_REF  0.25
static int32_t need_eff(int age){
    double m = 1.0 + (double)g_ratchet/1000.0 * g_hprev;
    int32_t r = (int32_t)((double)cons_of(age)*m + 0.5);
    return r < 1 ? 1 : r;
}
static LARGE_INTEGER g_fq, g_c0;
static uint32_t g_ticks = 5000000;
static int32_t  g_unit  = 20;
static int32_t  g_bthr  = 30;
static int      g_pb    = 120;
static long long g_land = 60000;
static int      g_tr   = 500;
static int      g_drift= 150;
static int      g_dist  = 1;
static int      g_balls = 0;
static int      g_spread= 0;
static int      g_RN    = 2;      /* 区数（第三轴） */
static int      g_up    = 500;    /* 纵向对称：上缴与回落同值 */
static int      g_flat  = 300;    /* 平面按比例 */
static int      g_lu    = 0;      /* 上缴损耗‰ */
static int      g_ld    = 0;      /* 回流损耗‰ */
static int      g_lp    = 0;      /* 池子损耗‰ */
static int      g_samp  = 20;     /* 每 N 年记一次 */
static int      g_dep   = 0;      /* 容器深度指数：上层池子更深（‰/层） */
static int      g_alpha = 1000;   /* 能力遗传回归：子代 = alpha*父 + (1000-alpha)*1000，再叠漂移 */
static int      g_driftdn = 0;
static int      g_jump = 0;       /* 跨级通道：每次上迁先抽签，‰ 概率改为跨两层 */
static long     g_jump_ok = 0;    /* 实际跨级成功次数 */
static int      g_jtol = 0;
static long long g_rs = 0;        /* 轨迹号：0=原轨迹，n>0 换一个随机起点（多 seed 复现） */       /* 跨级补缴：跨级者把存粮 jtol‰ 付给被跳过的那一层（保过渡层） */
static int      g_c1    = 0;      /* 能力维持代价（单位/年，按 (gq/1600)^2 计） */
static int      g_pp    = 1000;   /* 产出弹性：产出 = unit*(gq/1000)^(pp/1000) */
static int      g_jit   = 0;      /* 初代能力抖动幅度（±） */
static int      g_kq    = 0;      /* 能力→生育：阈值乘 1+kq*(gq-1250)/1e6 */
static int      g_kh    = 0;      /* 能力→老年死亡 */
static int      g_mig   = 0;      /* 上迁门槛：个人存粮 >= mig 才准往上走（0=关） */
static int      g_capd  = 1200;   /* 每格人均土地（容量=土地/capd+2） */
static int      g_luck  = 0;      /* 年度运气扰动 ‰（每格随机 ±luck） */
static int      g_cap[MAXG];
static long     g_mig_tot = 0;
static int      g_pr    = 0;      /* 位价：上层格人均存粮×pr‰（0=白给） */
static int      g_inh   = 0;      /* 遗产入池‰（死者存粮留给本格） */
static long long g_paid = 0;     /* 买位总支出 */
static int      g_quota = 0;      /* 每年每层向上名额（0=不限） */
static int      g_evict = 0;      /* 超容淘汰：1=穷者下沉 */
static long     g_ev_tot = 0;
/* ---- E0024 三个新指标 ---- */
static long long g_die_mf[NL][NL];        /* 出生层 → 死亡层 */
static long      g_die_n[NL];             /* 死在 L 层的人数 */
static long long g_die_age[NL];           /* 死在 L 层的年龄和 */
static long      g_die4_n = 0, g_die4_L0 = 0;   /* 出生 L4 的死亡总数 / 其中死在 L0 */
static long long g_dw1_sum = 0; static long g_dw1_n = 0;  /* L1 停留年数（离开时结算） */
static long      g_die_in_L1 = 0;         /* 死在 L1 的人数 */
/* ---- E0025 新增：父代能力桶 → 本人结局 ---- */
static long long g_mil_n[11], g_mil_top[11], g_mil_up[11];   /* 千年切片：生L4死亡/其中登顶/上迁次数 */
#define NPQ 4
static long long g_pq_n[NPQ];             /* 成年死亡者，按父代能力桶计数 */
static long long g_pq_top[NPQ];           /* 其中死时在 L0（算登顶） */
static long long g_pq_alive_top[NPQ];     /* 终局活着且人在 L0 */
static long long g_pq_alive_n[NPQ];
#define O_PQ 88          /* 父代能力桶 0..3（出生时写入） */
#define GQREF 1250
static double hazard_eff(int age, uint32_t gq){
    double h = hazard_of(age);
    if(age>=61 && g_kh>0) h *= 1.0 + (double)g_kh/1000.0*(1000.0-(double)gq)/1000.0;
    return h;
}
static char     g_tag[64] = "A";
static FILE *g_log = NULL;
static long g_seq = 0;
static uint64_t g_ph = 0;

/* 三轴打平：区间偏移 */
static int L_off[NL+1];
static int g_GN = 0;              /* 总格数 */
static long long g_wtot = 0;      /* 层宽权重和（用于分地） */
static long long g_cw[MAXG];      /* 每格的土地额度 */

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
static int cell_L(int idx){ for(int l=0;l<NL;l++) if(idx < L_off[l+1]) return l; return NL-1; }
static int cell_Q(int idx){ int l=cell_L(idx); return (idx-L_off[l]) / g_RN; }
static int cell_R(int idx){ int l=cell_L(idx); return (idx-L_off[l]) % g_RN; }
/* 纵向父格（上一层同 Q，Q 夹到上层块数内）；无则 -1 */
static int up_of(int idx){
    int l=cell_L(idx); if(l<=0) return -1;
    int q=cell_Q(idx); if(q > NBLOCK[l-1]-1) q = NBLOCK[l-1]-1;
    int r=cell_R(idx); if(r > g_RN-1) r = g_RN-1;
    return L_off[l-1] + q*g_RN + r;
}
static int down_of(int idx){
    int l=cell_L(idx); if(l>=NL-1) return -1;
    int q=cell_Q(idx); if(q > NBLOCK[l+1]-1) q = NBLOCK[l+1]-1;
    int r=cell_R(idx);
    return L_off[l+1] + q*g_RN + r;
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
    if(argc > 10) g_ratchet = atoi(argv[10]);
    if(argc > 11) g_gate    = atoi(argv[11]);
    if(argc > 12) g_spread  = atoi(argv[12]);
    if(argc > 13) g_RN      = atoi(argv[13]);
    if(argc > 14) g_up      = atoi(argv[14]);
    if(argc > 15) g_flat    = atoi(argv[15]);
    if(argc > 16) g_lu      = atoi(argv[16]);
    if(argc > 17) g_ld      = atoi(argv[17]);
    if(argc > 18) g_lp      = atoi(argv[18]);
    if(argc > 19) g_samp    = atoi(argv[19]);
    if(argc > 20) { strncpy(g_tag, argv[20], 63); g_tag[63]=0; }
    if(argc > 21) g_dep = atoi(argv[21]);
    if(argc > 22) g_alpha = atoi(argv[22]);
    if(argc > 23) g_c1 = atoi(argv[23]);
    if(argc > 24) g_pp = atoi(argv[24]);
    if(argc > 25) g_jit = atoi(argv[25]);
    if(argc > 26) g_kq  = atoi(argv[26]);
    if(argc > 27) g_kh  = atoi(argv[27]);
    if(argc > 28) g_mig = atoi(argv[28]);
    if(argc > 29) g_capd= atoi(argv[29]);
    if(argc > 30) g_luck= atoi(argv[30]);
    if(argc > 31) g_pr  = atoi(argv[31]);
    if(argc > 32) g_inh = atoi(argv[32]);
    if(argc > 33) g_quota= atoi(argv[33]);
    if(argc > 34) g_evict= atoi(argv[34]);
    if(argc > 35) g_driftdn= atoi(argv[35]);
    if(argc > 36) g_jump = atoi(argv[36]);
    if(argc > 37) g_jtol = atoi(argv[37]);
    if(argc > 38){ g_rs = atoll(argv[38]); if(g_rs > 0) rng_s = 0x123456789abcdefULL + (uint64_t)g_rs*0x9E3779B97F4A7C15ULL; }
    if(g_alpha < 0) g_alpha = 0; if(g_alpha > 1000) g_alpha = 1000;
    if(g_RN < 1) g_RN = 1; if(g_RN > 4) g_RN = 4;
    if(g_samp < 1) g_samp = 1;

    /* 三轴打平 + 分地权重：w(L,Q) = (nblock(L) - Q)，块越靠上越小 → 层内也不均 */
    L_off[0]=0;
    for(int l=0;l<NL;l++){
        L_off[l+1] = L_off[l] + NBLOCK[l]*g_RN;
        for(int q=0;q<NBLOCK[l];q++) g_wtot += (long long)(NBLOCK[l]-q);
    }
    g_GN = L_off[NL];
    for(int l=0;l<NL;l++){
        /* 容器深度：越靠上越深（顶层接得住上缴，才不会被"容器口蒸发"抽干）
         * depth(L) = 1000 + g_dep*(NL-1-L)  ‰ */
        long long depth = 1000 + (long long)g_dep*(long long)(NL-1-l);
        for(int q=0;q<NBLOCK[l];q++){
            long long w = (long long)(NBLOCK[l]-q);
            long long base = g_land * w / g_wtot * depth / 1000;
            for(int r=0;r<g_RN;r++){ int gi=L_off[l]+q*g_RN+r; g_cw[gi] = base / g_RN + 1; g_cap[gi] = (int)(g_cw[gi]*(long long)g_capd/1000) + 2;   /* 容量 = 土地额度×比例（‰） */ }
        }
    }

    QueryPerformanceFrequency(&g_fq);
    QueryPerformanceCounter(&g_c0);
    A = (unsigned char*)VirtualAlloc(NULL,(SIZE_T)ARENA_RESERVE,MEM_RESERVE,PAGE_NOACCESS);
    if(!A){ printf("RESERVE failed\n"); return 1; }
    if(!VirtualAlloc(A,(SIZE_T)ARENA_COMMIT,MEM_COMMIT,PAGE_READWRITE)){ printf("COMMIT failed\n"); return 1; }

    /* 每格 4 个成年人起步 */
    static const int init_age[4] = {24, 31, 38, 45};
    static int g_founder[MAXG];
    int nf = 4*g_GN;
    if(nf > MAX_CELLS) nf = MAX_CELLS;
    for(int k=0;k<nf;k++){
        int g = (int)(rnd()%(uint32_t)g_GN);   /* 运气：初代随机落格，谁先到谁占位 */
        uint8_t*c=cellp(k);
        memset(c,0,CELL_SIZE);
        p64(c,O_ID,(uint64_t)(k+1)); p64(c,O_PARENT,(uint64_t)-1);
        p32(c,O_BORN,0); p32(c,O_GEN,0);
        pi32(c,O_ENERGY,30);
        pi32(c,O_AGE,init_age[k%4]);
        { int base = 1000 + 120*(NL-1-cell_L(g));
          if(g_jit>0) base += (int)(rnd()%(uint32_t)(2*g_jit+1)) - g_jit;
          if(base<100) base=100; if(base>1600) base=1600;
          p32(c,O_GQ,(uint32_t)base); p32(c,O_ORG,(uint32_t)base);
          if(k%4==0) g_founder[g]=base; }
        p16(c,O_X,(uint16_t)(rnd()%32));
        p16(c,O_Y,(uint16_t)(rnd()%32));
        p16(c,O_FERT,1000);
        p16(c,O_G,(uint16_t)g);
        p16(c,O_BL,(uint16_t)cell_L(g));
        used[k]=1; slot_of[k]=k;
    }
    n_active=nf;
    uint64_t seed_hash = fnv1a(cellp(0), CELL_SIZE, BASIS);
    g_ph = seed_hash;

    char lname[128], cname[128];
    snprintf(lname,sizeof(lname),"log\\log_E0028_%s.txt",g_tag);
    snprintf(cname,sizeof(cname),"log\\eco_E0028_%s.csv",g_tag);
    g_log = fopen(lname,"wb");
    FILE *csv = fopen(cname,"wb");
    if(!g_log || !csv){ printf("cannot open %s / %s\n",lname,cname); return 1; }
    fprintf(csv,"year,n,work,young,old,pool,births,deaths,mean_age10,energy_avg,starved,mean_gq,max_gq,fert_avg,press10,"
                "up_flow,down_flow,flat_flow,sink,loss_up,loss_down,loss_pool,"
                "s_L0,s_L1,s_L2,s_L3,s_L4,gq_L0,gq_L1,gq_L2,gq_L3,gq_L4,"
                "dwell1,d4l0,l0base\n");

    static long long bp[MAXG];
    static long long prod_b[MAXG], wneed_b[MAXG], needy_b[MAXG], neado_b[MAXG], pn_b[MAXG];
    for(int g=0;g<g_GN;g++){ bp[g]=0; }
    int max_n = 0;
    uint32_t max_gen = 0;
    long long tot_up=0, tot_down=0, tot_flat=0, tot_sink=0;
    long long tot_lu=0, tot_ld=0, tot_lp=0;

    logev(0,0,(uint64_t)-1,'B',30,0,"seed;step-pyramid;3axis;loss-account");

    for(uint32_t t=1; t<g_ticks; t++){
        if((t % TICK_PER_YEAR) != 0) continue;
        int year = (int)(t / TICK_PER_YEAR);

        int work_n=0, young_n=0, old_n=0, n_yr=n_active;
        long sum_age=0, sum_gq=0, sum_fert=0; int max_gq=0; long yb=0, yd=0;
        for(int g=0;g<g_GN;g++){ prod_b[g]=wneed_b[g]=needy_b[g]=neado_b[g]=pn_b[g]=0; }
        for(int k=0;k<n_active;k++){
            uint8_t*c=cellp(slot_of[k]);
            int age = gi32(c,O_AGE);
            int g = (int)g16(c,O_G); if(g<0||g>=g_GN) g=0;
            sum_age += age; sum_gq += g32(c,O_GQ); sum_fert += (long)g16(c,O_FERT);
            if((int)g32(c,O_GQ) > max_gq) max_gq = (int)g32(c,O_GQ);
            int32_t nz = need_eff(age);
            pn_b[g]++;
            if(age <= 22){ young_n++; needy_b[g] += nz; }
            else if(age <= 60){
                work_n++;
                { double r=(double)g32(c,O_GQ)/1000.0;
                  double f=(g_pp==1000? r : pow(r,(double)g_pp/1000.0));
                  prod_b[g] += (long long)((double)g_unit*f + 0.5);
                  double rr=(double)g32(c,O_GQ)/1600.0;
                  long long cost=(long long)((double)g_c1*rr*rr + 0.5);
                  wneed_b[g] += nz + cost; }
            }
            else { old_n++; neado_b[g] += nz; }
        }

        /* 池子：本格盈余；先扣自然损耗（第一段损耗：池内） */
        long long loss_pool = 0;
        for(int g=0;g<g_GN;g++){
            bp[g] += prod_b[g] - wneed_b[g];
            if(bp[g] < 0) bp[g] = 0;
            if(g_lp > 0){ long long x = bp[g]*(long long)g_lp/1000; bp[g] -= x; loss_pool += x; }
            if(bp[g] > g_cw[g]) bp[g] = g_cw[g];
        }

        long long sur[MAXG], recv[MAXG];
        for(int g=0;g<g_GN;g++){
            sur[g] = prod_b[g] - wneed_b[g] - (needy_b[g]+neado_b[g]);
            if(sur[g] < 0) sur[g] = 0;
            recv[g] = 0;
        }

        long long up_flow=0, up_loss=0, down_flow=0, down_loss=0, flat_flow=0;

        /* 纵向：对称——底层往上缴，顶层往下落，同值 up‰；两端都走这一条通道 */
        if(g_up > 0){
            /* 先上缴（自底向上） */
            for(int l=NL-1; l>=1; l--){
                for(int q=0;q<NBLOCK[l];q++) for(int r=0;r<g_RN;r++){
                    int g = L_off[l]+q*g_RN+r;
                    long long u = sur[g]*(long long)g_up/1000;
                    if(u > bp[g]) u = bp[g];
                    if(u <= 0) continue;
                    bp[g] -= u;
                    long long loss = u*(long long)g_lu/1000;      /* 第二段损耗：上缴路上 */
                    long long net = u - loss; up_loss += loss;
                    int p = up_of(g);
                    bp[p] += net; recv[p] += net;
                    if(bp[p] > g_cw[p]){ bp[p] = g_cw[p]; }        /* 容器口溢出（旧问题，这里不记损耗） */
                    up_flow += net;
                }
            }
            /* 再回落（自上向下）：对称口径，顶层/满层把盈余往下送 */
            for(int l=0; l<NL-1; l++){
                for(int q=0;q<NBLOCK[l];q++) for(int r=0;r<g_RN;r++){
                    int g = L_off[l]+q*g_RN+r;
                    long long s = sur[g] + recv[g];
                    if(s <= 0) continue;
                    long long d = s*(long long)g_up/1000;
                    if(d > bp[g]) d = bp[g];
                    if(d <= 0) continue;
                    bp[g] -= d;
                    long long loss = d*(long long)g_ld/1000;       /* 第三段损耗：回流路上 */
                    long long net = d - loss; down_loss += loss;
                    int nx = down_of(g);
                    bp[nx] += net;
                    if(bp[nx] > g_cw[nx]){ bp[nx] = g_cw[nx]; }
                    down_flow += net;
                }
            }
        }

        /* 平面：同层块间按比例——本层缺的块，按缺额权重吃本层盈余的块（flat‰） */
        if(g_flat > 0 && NL>=1){
            for(int l=0;l<NL;l++){
                long long need_tot=0, sur_tot=0;
                for(int q=0;q<NBLOCK[l];q++) for(int r=0;r<g_RN;r++){
                    int g=L_off[l]+q*g_RN+r;
                    long long nd = needy_b[g]+neado_b[g];
                    if(bp[g] < nd) need_tot += (nd - bp[g]);
                    if(sur[g] > 0) sur_tot += sur[g];
                }
                if(need_tot <= 0 || sur_tot <= 0) continue;
                long long tot_move = sur_tot*(long long)g_flat/1000;
                if(tot_move > need_tot) tot_move = need_tot;
                /* 取：从盈余块按 sur 权重扣 */
                long long taken=0;
                for(int q=0;q<NBLOCK[l];q++) for(int r=0;r<g_RN;r++){
                    int g=L_off[l]+q*g_RN+r;
                    if(sur[g] <= 0) continue;
                    long long take = tot_move*sur[g]/sur_tot;
                    if(take > bp[g]) take = bp[g];
                    bp[g] -= take; taken += take;
                }
                /* 给：按缺额权重补 */
                long long given=0;
                for(int q=0;q<NBLOCK[l];q++) for(int r=0;r<g_RN;r++){
                    int g=L_off[l]+q*g_RN+r;
                    long long nd = needy_b[g]+neado_b[g];
                    if(bp[g] >= nd) continue;
                    long long give = taken*(nd-bp[g])/need_tot;
                    if(give > tot_move-given) give = tot_move-given;
                    if(give <= 0) continue;
                    bp[g] += give;
                    if(bp[g] > g_cw[g]) bp[g] = g_cw[g];
                    given += give;
                }
                flat_flow += given;
            }
        }

        /* 每格分额：幼儿/老人（与 seed13 同语义） */
        long long py[MAXG], po[MAXG];
        for(int g=0;g<g_GN;g++){
            long long tot = needy_b[g]+neado_b[g];
            if(g_dist == 1 && tot > 0){ py[g] = bp[g]*needy_b[g]/tot; po[g] = bp[g]-py[g]; }
            else { py[g]=bp[g]; po[g]=0; }
        }

        int starved_now=0; long sum_e=0; yb=0; yd=0;
        int i=0;
        while(i < n_active){
            int s = slot_of[i]; uint8_t*c = cellp(s);
            int age = gi32(c,O_AGE);
            int g = (int)g16(c,O_G); if(g<0||g>=g_GN) g=0;
            int32_t unit_g = (int32_t)((long long)g_unit*(long long)g32(c,O_GQ)/1000);
            int32_t need = need_eff(age);
            int32_t got = 0;
            if(age >= 23 && age <= 60){
                got = need;
                pi32(c,O_ENERGY, gi32(c,O_ENERGY)+unit_g-need);
            } else if(g_dist == 1){
                long long *seg = (age <= 22) ? &py[g] : &po[g];
                if(*seg >= need){ got=need; *seg-=need; } else { got=(int32_t)*seg; *seg=0; }
                pi32(c,O_ENERGY, gi32(c,O_ENERGY)+got-need);
            } else {
                long long *seg = &bp[g];
                if(*seg >= need){ got=need; *seg-=need; } else { got=(int32_t)*seg; *seg=0; }
                pi32(c,O_ENERGY, gi32(c,O_ENERGY)+got-need);
            }
            if(got < need){ starved_now++; }

            int32_t e = gi32(c,O_ENERGY);
            char why[128]; int dead=0;
            if(e <= 0){
                snprintf(why,sizeof(why),"died;starved;age=%d;gen=%u;g=%d,L=%d",age,(unsigned)g32(c,O_GEN),g,cell_L(g));
                dead=1;
            } else if(rnd01() < hazard_eff(age, g32(c,O_GQ))){
                snprintf(why,sizeof(why),"died;hazard;age=%d;gen=%u;g=%d,L=%d",age,(unsigned)g32(c,O_GEN),g,cell_L(g));
                dead=1;
            }
            if(dead){
                if(g_inh>0 && e>0) bp[g] += (long long)e*(long long)g_inh/1000;
                { int bl=(int)g16(c,O_BL); int dl=cell_L(g);
                  if(bl<0||bl>=NL) bl = dl;
                  g_die_mf[bl][dl]++; g_die_n[dl]++; g_die_age[dl]+=age;
                  if(bl==NL-1){ g_die4_n++; if(dl==0) g_die4_L0++;
                     { int mi=year/1000; if(mi>10) mi=10; g_mil_n[mi]++; if(dl==0) g_mil_top[mi]++; } }
                  if(dl==1){ g_die_in_L1++;
                    if(g16(c,O_T1)>0){ g_dw1_sum += (long long)(year-(int)g16(c,O_T1)); g_dw1_n++; } }
                  if(age>=18){ int pb=(int)g16(c,O_PQ); if(pb<0||pb>=NPQ) pb=0;
                    g_pq_n[pb]++; if(dl==0) g_pq_top[pb]++; }
                }
                logev(t, g64(c,O_ID), g64(c,O_PARENT), 'D', e, 0, why);
                used[s]=0; slot_of[i]=slot_of[n_active-1]; n_active--; yd++;
                continue;
            }
            i++;
        }

        /* 运气：年度扰动（每格 ±luck‰ 的丰歉），作用在格内存粮上 */
        if(g_luck > 0){
            for(int g=0;g<g_GN;g++){
                int dv = (int)(rnd()%(uint32_t)(2*g_luck+1)) - g_luck;
                long long x = bp[g]*(long long)(1000+dv)/1000;
                if(x < 0) x = 0;
                bp[g] = x;
            }
        }

        /* 买位：上层的空位有价（该格人均存粮×pr‰）。谁存粮够，谁买；钱付给上层住户（进该格池） */
        long mig_now = 0; long long paid_now = 0;
        if((g_mig > 0 || g_pr > 0 || g_quota > 0) && NL>1){
            int qc[NL]; for(int l=0;l<NL;l++) qc[l]=0;
            static long long price[MAXG];
            for(int g=0;g<g_GN;g++){
                if(pn_b[g] > 0 && bp[g] > 0) price[g] = bp[g]/pn_b[g]*(long long)g_pr/1000 + 1;
                else price[g] = (long long)g_pr > 0 ? 50 : 1;
            }
            int n_snap = n_active;
            for(int k=0;k<n_snap;k++){
                int s=slot_of[k]; uint8_t*c=cellp(s);
                int age=gi32(c,O_AGE);
                if(age<16 || age>60) continue;
                int g=(int)g16(c,O_G); if(g<0||g>=g_GN) continue;
                int pw=up_of(g); if(pw<0) continue;
                if(g_jump > 0){
                    if((rnd()%1000) < (uint32_t)g_jump){
                        int p2 = up_of(pw);
                        if(p2 >= 0){
                            if(g_jtol > 0){
                                int32_t en2 = gi32(c,O_ENERGY);
                                long long toll = (long long)en2*(long long)g_jtol/1000;
                                if(toll > en2) toll = en2;
                                pi32(c,O_ENERGY, en2-(int32_t)toll);
                                bp[pw] += toll;          /* 补缴给被跳过的中间层 */
                            }
                            pw = p2;                     /* 跨两级 */
                        }
                    }
                }
                if(pn_b[pw] >= g_cap[pw]) continue;
                if(g_quota > 0){ int lv=cell_L(pw); if(qc[lv] >= g_quota) continue; }
                long long px = price[pw];
                int32_t en = gi32(c,O_ENERGY);
                if((long long)en < (long long)g_mig + px) continue;
                pi32(c,O_ENERGY, en - (int32_t)px);
                bp[pw] += px;                    /* 卖方收钱 */
                paid_now += px;
                pn_b[g]--; pn_b[pw]++;
                p16(c,O_G,(uint16_t)pw);
                { int src=cell_L(g), dst=cell_L(pw);
                  if(src==1 && g16(c,O_T1)>0){ g_dw1_sum += (long long)(year-(int)g16(c,O_T1)); g_dw1_n++; }
                  p16(c,O_T1, dst==1 ? (uint16_t)year : 0); }
                mig_now++; if(g_quota > 0){ int lv=cell_L(pw); qc[lv]++; }
                if(g_jump > 0 && cell_L(pw) < cell_L(g)-1) g_jump_ok++;
                { int mi=year/1000; if(mi>10) mi=10; g_mil_up[mi]++; }
            }
            g_mig_tot += mig_now; g_paid += paid_now;
        }
        /* 淘汰：格内超容时，存粮见底的往下沉一层——位置不是永久的，塔才不会被焊死 */
        long evict_now = 0;
        if(g_evict && NL>1){
            for(int k=0;k<n_active;k++){
                int s=slot_of[k]; uint8_t*c=cellp(s);
                int g=(int)g16(c,O_G); if(g<0||g>=g_GN) continue;
                if(pn_b[g] <= g_cap[g]) continue;
                if(gi32(c,O_ENERGY) > 120) continue;
                int dn=down_of(g); if(dn<0) continue;
                if(pn_b[dn] >= g_cap[dn]) continue;
                pn_b[g]--; pn_b[dn]++;
                p16(c,O_G,(uint16_t)dn);
                { int src=cell_L(g);
                  if(src==1 && g16(c,O_T1)>0){ g_dw1_sum += (long long)(year-(int)g16(c,O_T1)); g_dw1_n++; }
                  p16(c,O_T1, cell_L(dn)==1 ? (uint16_t)year : 0); }
                evict_now++;
            }
            g_ev_tot += evict_now;
        }
        /* 最底层剩余 = sink（沉底，不入账） */
        long long sink_now = 0;
        if(g_dist == 1){
            for(int g=L_off[NL-1]; g<g_GN; g++) sink_now += py[g]+po[g];
        } else {
            for(int g=L_off[NL-1]; g<g_GN; g++) sink_now += bp[g];
        }

        /* 生育 */
        {
            double gf = 1.0 - (double)g_gate/1000.0 * g_pressv;
            if(gf < 0.0) gf = 0.0;
            int n_now = n_active;
            for(int k=0;k<n_now && n_active<MAX_CELLS;k++){
                int s = slot_of[k]; uint8_t*c = cellp(s);
                int age = gi32(c,O_AGE);
                if(age < 23 || age > 38) continue;
                if(gi32(c,O_ENERGY) < g_bthr) continue;
                uint16_t fw = g16(c,O_FERT);
                { int32_t pgq=(int32_t)g32(c,O_GQ); double mf = 1.0 + (double)g_kq/1000.0*((double)pgq-(double)GQREF)/1000.0; if(mf<0.05) mf=0.05;
                int thr = (int)((double)g_pb*(double)fw/1000.0*gf*mf + 0.5);
                if(thr <= 0) continue; if(thr > 1000) thr = 1000;
                if((int)(rnd()%1000) >= thr) continue; }
                int ns = find_free_slot();
                if(ns < 0) continue;
                uint8_t *dst = cellp(ns);
                memset(dst,0,CELL_SIZE);
                p64(dst,O_ID,(uint64_t)t*10000ULL+(uint64_t)n_active);
                p64(dst,O_PARENT,g64(c,O_ID));
                p32(dst,O_BORN,t);
                pi32(dst,O_AGE,0);
                p16(dst,O_X,(uint16_t)(rnd()%32));
                p16(dst,O_Y,(uint16_t)(rnd()%32));
                p32(dst,O_GEN,g32(c,O_GEN)+1);
                p16(dst,O_G,(uint16_t)g16(c,O_G));
                p16(dst,O_BL,(uint16_t)cell_L((int)g16(c,O_G)));   /* 本人出生层 */
                {
                    int32_t pe = gi32(c,O_ENERGY);
                    int32_t tochild = (int32_t)((long long)pe*(long long)g_tr/1000);
                    if(tochild > pe) tochild = pe;
                    pi32(dst,O_ENERGY,tochild);
                    pi32(c,O_ENERGY,pe-tochild);
                }
                {
                    int32_t pg = (int32_t)g32(c,O_GQ);
                    int32_t dmax = (g_drift>0? g_drift:1);
                    int32_t nq = (int32_t)((long long)pg*(long long)g_alpha/1000 + (long long)1000*(1000-g_alpha)/1000);
                    nq += (int32_t)(rnd()%(uint32_t)dmax) - g_driftdn;
                    p16(dst,O_PQ,(uint16_t)(pg<1000?0:(pg<1250?1:(pg<1450?2:3))));
                    if(nq < 100) nq = 100;
                    if(nq > 1600) nq = 1600;
                    p32(dst,O_GQ,(uint32_t)nq);
                    p32(dst,O_ORG,g32(c,O_ORG));
                }
                {
                    int32_t fwi = (int32_t)fw;
                    if(g_spread>0){
                        int32_t dv = (int32_t)(rnd()%(uint32_t)(2*g_spread+1)) - g_spread;
                        fwi += dv; if(fwi<0) fwi=0; if(fwi>1000) fwi=1000;
                    }
                    p16(dst,O_FERT,(uint16_t)fwi);
                }
                used[ns]=1; slot_of[n_active]=ns; n_active++; yb++;
                logev(t, g64(dst,O_ID), g64(c,O_ID), 'B', gi32(dst,O_ENERGY), 0, "born;age=0");
                if(g32(dst,O_GEN)>max_gen) max_gen=g32(dst,O_GEN);
                if(n_active>max_n) max_n=n_active;
            }
        }

        for(int k=0;k<n_active;k++){
            uint8_t*c=cellp(slot_of[k]);
            if(g32(c,O_BORN)==t) continue;
            pi32(c,O_AGE, gi32(c,O_AGE)+1);
        }

        tot_up+=up_flow; tot_down+=down_flow; tot_flat+=flat_flow; tot_sink+=sink_now;
        tot_lu+=up_loss; tot_ld+=down_loss; tot_lp+=loss_pool;

        if((year % g_samp) == 0){
            long long pool_all=0; for(int g=0;g<g_GN;g++) pool_all += bp[g];
            int mean_age10 = n_active ? (int)((sum_age*10)/n_active) : -1;
            double sh[NL]; double gqL[NL]; int cntL[NL]; for(int l=0;l<NL;l++){ sh[l]=0.0; gqL[l]=0.0; cntL[l]=0; }
            for(int g=0;g<g_GN;g++){ sh[cell_L(g)] += (double)pn_b[g]; }
            long l0n2=0, l0b2=0;
            for(int k2=0;k2<n_active;k2++){ uint8_t*c2=cellp(slot_of[k2]); int g2=(int)g16(c2,O_G); if(g2<0||g2>=g_GN) g2=0; int l2=cell_L(g2); gqL[l2]+=(double)g32(c2,O_GQ); cntL[l2]++;
                if(l2==0){ l0n2++; if((int)g16(c2,O_BL)>=3) l0b2++; } }
            for(int l=0;l<NL;l++){ sh[l] = n_active? sh[l]*100.0/(double)n_active : 0.0; gqL[l] = cntL[l]? gqL[l]/(double)cntL[l] : 0.0; }
            fprintf(csv,"%d,%d,%d,%d,%d,%lld,%ld,%ld,%d,%lld,%d,%d,%d,%d,%d,"
                        "%lld,%lld,%lld,%lld,%lld,%lld,%lld,"
                        "%.2f,%.2f,%.2f,%.2f,%.2f,%.0f,%.0f,%.0f,%.0f,%.0f,%.2f,%.2f,%.2f\n",
                year,n_active,work_n,young_n,old_n,pool_all,yb,yd,
                mean_age10, n_active? (long long)(sum_e/n_active):0, starved_now,
                n_active? (int)(sum_gq/n_active):0, max_gq,
                n_active? (int)(sum_fert/n_active):0,
                (int)(g_pressv*1000.0),
                up_flow,down_flow,flat_flow,sink_now,up_loss,down_loss,loss_pool,
                sh[0],sh[1],sh[2],sh[3],sh[4],gqL[0],gqL[1],gqL[2],gqL[3],gqL[4],
                g_dw1_n? (double)g_dw1_sum/(double)g_dw1_n : -1.0,
                g_die4_n? (double)g_die4_L0*100.0/(double)g_die4_n : -1.0,
                l0n2? (double)l0b2*100.0/(double)l0n2 : -1.0);
            fflush(csv);
        }

        {
            long long prod_all=0; for(int g=0;g<g_GN;g++) prod_all += prod_b[g];
            g_hprev = (double)prod_all / ((double)(n_yr>0?n_yr:1)*NEED_REF);
            if(g_hprev < 0.0) g_hprev=0.0; if(g_hprev > 3.0) g_hprev=3.0;
        }
        { double press = n_yr>0 ? (double)starved_now/((double)n_yr*GATE_REF) : 0.0;
          if(press>1.0) press=1.0; g_pressv = press; }
    }
    fclose(g_log); fclose(csv);

    int years = (int)(g_ticks/TICK_PER_YEAR);
    printf("=== E0028 RESULT (step pyramid, 3-axis L%d x Q x R%d = %d cells, tag=%s) ===\n",
           NL, g_RN, g_GN, g_tag);
    printf("ticks/years    : %u / %d   sample every %d y\n",(unsigned)g_ticks,years,g_samp);
    printf("unit/bthr/pb   : %d / %d / %d‰\n",g_unit,g_bthr,g_pb);
    printf("land/up/flat   : %lld / %d‰ / %d‰\n",g_land,g_up,g_flat);
    printf("loss up/down/pool : %d‰ / %d‰ / %d‰\n",g_lu,g_ld,g_lp);
    printf("final_n/max_n  : %d / %d  (cap 32768, cap-hit=%s)\n",n_active,max_n,
           (n_active>=MAX_CELLS||max_n>=MAX_CELLS)?"YES":"no");
    printf("flow totals    : up=%lld down=%lld flat=%lld sink=%lld\n",tot_up,tot_down,tot_flat,tot_sink);
    printf("loss totals    : up=%lld down=%lld pool=%lld  (total=%lld)\n",
           tot_lu,tot_ld,tot_lp,tot_lu+tot_ld+tot_lp);
    printf("max_gen        : %u\n",max_gen);

    int cn[MAXG]; long long ce[MAXG], ca[MAXG], cg[MAXG], cgen[MAXG]; int cg12[MAXG];
    for(int g=0;g<g_GN;g++){ cn[g]=0; ce[g]=0; ca[g]=0; cg[g]=0; cgen[g]=0; cg12[g]=0; }
    long gbn[6]={0,0,0,0,0,0}; long long gbgq[6]={0,0,0,0,0,0};
    for(int k=0;k<n_active;k++){
        uint8_t*c=cellp(slot_of[k]);
        int g=(int)g16(c,O_G); if(g<0||g>=g_GN) g=0;
        cn[g]++; ce[g]+=gi32(c,O_ENERGY); ca[g]+=gi32(c,O_AGE);
        int gq=(int)g32(c,O_GQ);
        cg[g]+=gq; cgen[g]+=g32(c,O_GEN);
        if(gq>=1200) cg12[g]++;
        uint32_t gen=g32(c,O_GEN);
        int bi=5;
        if(gen<3) bi=0; else if(gen<10) bi=1; else if(gen<30) bi=2; else if(gen<60) bi=3; else if(gen<100) bi=4;
        gbn[bi]++; gbgq[bi]+=gq;
    }
    /* 流动矩阵：出生层（行）→ 当前层（列） */
    {
        long mf[NL][NL]; for(int a=0;a<NL;a++) for(int b=0;b<NL;b++) mf[a][b]=0;
        for(int k=0;k<n_active;k++){
            uint8_t*c=cellp(slot_of[k]);
            int bl=(int)g16(c,O_BL); int gl=cell_L((int)g16(c,O_G));
            if(bl<0||bl>=NL) bl=bl<0?0:NL-1; if(gl<0||gl>=NL) gl=NL-1;
            mf[bl][gl]++;
        }
        printf("\nmobility: birth->current, moves=%ld paid=%lld evicted=%ld (quota=%d evict=%d)\n", g_mig_tot, g_paid, g_ev_tot, g_quota, g_evict);
    if(g_jump > 0) printf("jump channel: prob=%d per-mille   successful two-level moves=%ld\n", g_jump, g_jump_ok);
        printf("        "); for(int b=0;b<NL;b++) printf("  L%-4d",b); printf("   rowN\n");
        for(int a=0;a<NL;a++){
            long row=0; printf("from L%d ",a);
            for(int b=0;b<NL;b++){ printf(" %5ld",mf[a][b]); row+=mf[a][b]; }
            printf("  %5ld\n",row);
        }
        long stay=0, upc=0, downc=0;
        for(int a=0;a<NL;a++) for(int b=0;b<NL;b++){ if(b==a) stay+=mf[a][b]; else if(b<a) upc+=mf[a][b]; else downc+=mf[a][b]; }
        printf("same-layer=%.1f%%  up=%.1f%%  down=%.1f%%\n",
            n_active? (double)stay*100.0/n_active:0.0, n_active? (double)upc*100.0/n_active:0.0,
            n_active? (double)downc*100.0/n_active:0.0);
        long top_from_bottom=0; for(int a=1;a<NL;a++) top_from_bottom+=mf[a][0];
        long n0=0; for(int b=0;b<NL;b++) n0+=mf[b][0];
        printf("now-in-L0 but born-below: %ld (%.2f%% of L0)\n", top_from_bottom,
            n0? (double)top_from_bottom*100.0/(double)n0 : 0.0);
        long base3=0; for(int a=3;a<NL;a++) base3+=mf[a][0];
        printf("now-in-L0 born-in-base(L3+L4)=%ld (%.2f%% of L0)  <- only-base-bridges\n",
            base3, n0? (double)base3*100.0/(double)n0 : 0.0);
    }
    long die_tot=0; for(int b=0;b<NL;b++) die_tot+=g_die_n[b];
    printf("\nbirth-layer -> death-layer (E0028, N=%ld)\n", die_tot);
    printf("        "); for(int b=0;b<NL;b++) printf("  dieL%-2d",b); printf("   rowN  meanDeathAge\n");
    for(int a=0;a<NL;a++){
        long row=0; printf("from L%d ",a);
        for(int b=0;b<NL;b++){ printf(" %7lld",g_die_mf[a][b]); row+=g_die_mf[a][b]; }
        printf("  %6ld  %6.1f\n", row, g_die_n[a]? (double)g_die_age[a]/(double)g_die_n[a] : 0.0);
    }
    printf("P(born L4 -> die L0) = %ld / %ld = %.2f%%\n",
        g_die4_L0, g_die4_n, g_die4_n? (double)g_die4_L0*100.0/(double)g_die4_n : 0.0);
    printf("L1 dwell (completed exits) = %.2f y  (n=%ld)   died-in-L1 = %ld\n",
        g_dw1_n? (double)g_dw1_sum/(double)g_dw1_n : 0.0, g_dw1_n, g_die_in_L1);

    for(int k2=0;k2<n_active;k2++){ uint8_t*c2=cellp(slot_of[k2]);
        int pb2=(int)g16(c2,O_PQ); if(pb2<0||pb2>=NPQ) pb2=0;
        g_pq_alive_n[pb2]++; if(cell_L((int)g16(c2,O_G))==0) g_pq_alive_top[pb2]++; }
    printf("\nparent-GQ bucket -> own fate   (A:<1000  B:1000-1249  C:1250-1449  D:>=1450)\n");
    printf("bucket  adultDeaths   diedAtL0   rate      aliveNow  aliveAtL0   rate\n");
    static const char *PB[4] = {"A","B","C","D"};
    for(int b=0;b<NPQ;b++){
        printf("%-6s  %-13lld %-10lld %6.2f%%   %-9lld %-10lld %6.2f%%\n",
            PB[b],
            g_pq_n[b], g_pq_top[b], g_pq_n[b]? (double)g_pq_top[b]*100.0/(double)g_pq_n[b]:0.0,
            g_pq_alive_n[b], g_pq_alive_top[b], g_pq_alive_n[b]? (double)g_pq_alive_top[b]*100.0/(double)g_pq_alive_n[b]:0.0);
    }

    printf("\nmillennium slice: born-in-L4 deaths / of which died at L0 / climbed (all levels)\n");
    printf("years        d4deaths   d4atL0    rate      upMoves   upPer1000y\n");
    for(int m=0;m<=10;m++){
        int y0=m*1000, y1=(m==10? 10000 : m*1000+999);
        printf("%4d-%4d  %-10lld %-9lld %6.2f%%   %-9lld %6.1f\n",
            y0,y1,g_mil_n[m],g_mil_top[m],
            g_mil_n[m]? (double)g_mil_top[m]*100.0/(double)g_mil_n[m]:0.0,
            g_mil_up[m],(double)g_mil_up[m]/10.0);
    }

    printf("\nlayer  blocks  n      share   meanE   meanAge  meanGQ  meanGen  gq>=1200%%\n");
    for(int l=0;l<NL;l++){
        int n=0; long long e=0,a=0;
        for(int g=L_off[l]; g<L_off[l+1]; g++){ n+=cn[g]; e+=ce[g]; a+=ca[g]; }
        int n12=0; for(int g=L_off[l]; g<L_off[l+1]; g++) n12+=cg12[g];
        long long gq=0, gn=0; for(int g=L_off[l]; g<L_off[l+1]; g++){ gq+=cg[g]; gn+=cgen[g]; }
        printf("L%-2d    %-6d  %-6d  %5.1f%%  %-7lld %-7lld %-7lld %-7lld %5.1f%%\n",
               l, NBLOCK[l]*g_RN, n, n_active? (double)n*100.0/n_active:0.0,
               n? e/n:0LL, n? a/n:0LL, n? gq/n:0LL, n? gn/n:0LL,
               n? (double)n12*100.0/n:0.0);
    }
    /* 家系衰减表：每层 —— 初代 gq / 当前 gq / 衰减 / 初代强弱与人数相关 / 当前能力与人数相关 */
    printf("\nlayer  cells  founderGQ  curGQ  decay%  corr(org,n)  corr(cur,n)  low<1000%%\n");
    for(int l=0;l<NL;l++){
        double sx=0,sy=0,sxy=0,sxx=0,syy=0; int m=0;
        double px=0,py=0,pxy=0,pxx=0,pyy=0; int mm=0; long lowc=0, totc=0;
        for(int g=L_off[l]; g<L_off[l+1]; g++){
            int n=cn[g]; if(n==0) continue;
            double x=(double)g_founder[g], y=(double)n;
            sx+=x; sy+=y; sxy+=x*y; sxx+=x*x; syy+=y*y; m++;
            double cur=(double)(cg[g]/n);
            px+=cur; py+=y; pxy+=cur*y; pxx+=cur*cur; pyy+=y*y; mm++;
            totc+=n; long q=0; for(int k=0;k<n_active;k++){ uint8_t*c=cellp(slot_of[k]); if((int)g16(c,O_G)==g && (int)g32(c,O_GQ)<1000) q++; } lowc+=q;
        }
        double fx = m? sx/m : 0.0, fy = m? sy/m : 0.0;
        double r1 = m>1? (sxy/m - fx*fy)/sqrt((sxx/m-fx*fx)*(syy/m-fy*fy) + 1e-12) : 0.0;
        double pcx = mm? px/mm : 0.0, pcy = mm? py/mm : 0.0;
        double r2 = mm>1? (pxy/mm - pcx*pcy)/sqrt((pxx/mm-pcx*pcx)*(pyy/mm-pcy*pcy) + 1e-12) : 0.0;
        long long curq=0, curn=0; for(int g=L_off[l]; g<L_off[l+1]; g++){ curq+=cg[g]; curn+=cn[g]; }
        double cur = curn? (double)curq/(double)curn : 0.0;
        printf("L%-2d    %-5d  %-9.0f  %-5.0f  %5.1f%%  %11.3f  %10.3f  %7.1f%%\n",
            l, m, fx, cur, fx>0? (fx-cur)*100.0/fx : 0.0, r1, r2,
            totc? (double)lowc*100.0/(double)totc : 0.0);
    }
    printf("\nblock  n      share    land     meanE\n");
    for(int l=0;l<NL;l++) for(int q=0;q<NBLOCK[l];q++){
        int n=0; long long e=0; int r0=L_off[l]+q*g_RN;
        for(int r=0;r<g_RN;r++){ n+=cn[r0+r]; e+=ce[r0+r]; }
        printf("L%d.Q%d  %-6d %5.1f%%  %-8lld %lld\n", l,q,n,
               n_active? (double)n*100.0/n_active:0.0, g_cw[r0], n? e/n:0LL);
    }
    printf("\ngen-bucket  n      meanGQ\n");
    const char* gbl[6]={"0-2    ","3-9    ","10-29  ","30-59  ","60-99  ","100+   "};
    for(int i=0;i<6;i++) printf("%s  %-6ld %lld\n", gbl[i], gbn[i], gbn[i]? (long long)(gbgq[i]/gbn[i]):0LL);
    printf("\nseed_hash      : %016llx\n",(unsigned long long)seed_hash);
    printf("last_chain     : %016llx\n",(unsigned long long)g_ph);
    return 0;
}
