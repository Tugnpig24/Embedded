#include "rtos.h"

/* Thanh ghi hệ thống Cortex-M3 */
#define SYST_CSR        (*(volatile uint32_t *)0xE000E010U)
#define SYST_RVR        (*(volatile uint32_t *)0xE000E014U)
#define SYST_CVR        (*(volatile uint32_t *)0xE000E018U)
#define SCB_ICSR        (*(volatile uint32_t *)0xE000ED04U)
#define SCB_SCR         (*(volatile uint32_t *)0xE000ED10U)
#define SCB_SHPR3       (*(volatile uint32_t *)0xE000ED20U)

#define ICSR_PENDSVSET  (1U << 28)

extern void rtos_svc_start(void);

volatile rtos_tcb_t  *g_current_tcb = 0;
rtos_tcb_t            g_tcbs[RTOS_MAX_TASKS];
volatile rtos_stats_t g_rtos_stats;

static uint8_t  s_started = 0;
static volatile uint8_t s_sched_locked = 0;
static volatile uint8_t s_sched_pending = 0;
static uint32_t s_idle_stack[64]; /* 256 bytes cho Idle Thread */

static inline uint32_t crit_enter(void) {
    uint32_t primask;
    __asm__ volatile ("mrs %0, primask\ncpsid i" : "=r"(primask) :: "memory");
    return primask;
}

static inline void crit_exit(uint32_t primask) {
    __asm__ volatile (
        "dsb\n"
        "msr primask, %0\n"
        "isb\n"
        :: "r"(primask) : "memory"
    );
}

static inline void trigger_pendsv(void) {
    if (s_started) {
        if (s_sched_locked) {
            s_sched_pending = 1;
        } else {
            SCB_ICSR = ICSR_PENDSVSET;
            __asm__ volatile ("dsb\nisb" ::: "memory");
        }
    }
}

void rtos_sched_lock(void) {
    uint32_t pm = crit_enter();
    s_sched_locked++;
    crit_exit(pm);
}

void rtos_sched_unlock(void) {
    uint32_t pm = crit_enter();
    if (s_sched_locked > 0) {
        s_sched_locked--;
        if (s_sched_locked == 0 && s_sched_pending) {
            s_sched_pending = 0;
            if (s_started) {
                SCB_ICSR = ICSR_PENDSVSET;
                __asm__ volatile ("dsb\nisb" ::: "memory");
            }
        }
    }
    crit_exit(pm);
}

static void mem_copy(uint8_t *dst, const uint8_t *src, uint16_t n) {
    for (uint16_t i = 0; i < n; i++) dst[i] = src[i];
}

/* ====== Idle Thread (Prio 0): Đưa phần cứng vào Sleep Mode (__WFI) ====== */
static void idle_task_entry(void *arg) {
    (void)arg;
    /* Đảm bảo SLEEPDEEP = 0 (CPU Sleep Mode, ngoại vi UART/SPI/TIM vẫn thức) */
    SCB_SCR &= ~(1U << 2);
    while (1) {
        g_rtos_stats.idle_wfi_count++;
        __asm__ volatile ("wfi");
    }
}

static void task_exit_trap(void) {
    while (1) {
        __asm__ volatile ("wfi");
    }
}

void rtos_init(void) {
    g_rtos_stats.tick_ms        = 0;
    g_rtos_stats.ctx_switches   = 0;
    g_rtos_stats.idle_wfi_count = 0;
    g_rtos_stats.num_tasks      = 0;
    s_started                   = 0;

    /* Tạo sẵn Idle Task ở ID 0, Priority 0 */
    rtos_task_create("Idle_PwrSave", idle_task_entry, 0, 0,
                     s_idle_stack, sizeof(s_idle_stack) / sizeof(uint32_t));
}

int rtos_task_create(const char *name, rtos_task_fn_t fn, void *arg,
                     uint8_t prio, uint32_t *stack_buf, uint32_t stack_words) {
    if (g_rtos_stats.num_tasks >= RTOS_MAX_TASKS || stack_words < 32U) {
        return -1;
    }

    uint8_t id = (uint8_t)g_rtos_stats.num_tasks++;
    rtos_tcb_t *tcb = &g_tcbs[id];

    /* Căn chỉnh đỉnh stack 8-byte theo chuẩn ARM AAPCS */
    uint32_t top_addr = ((uint32_t)(stack_buf + stack_words)) & ~7U;
    uint32_t *sp = (uint32_t *)top_addr;

    /* Khung 8 thanh ghi do phần cứng Cortex-M3 tự unstack */
    *(--sp) = 0x01000000U;          /* xPSR (Thumb bit = 1) */
    *(--sp) = (uint32_t)fn;         /* PC */
    *(--sp) = (uint32_t)task_exit_trap; /* LR */
    *(--sp) = 0x12121212U;          /* R12 */
    *(--sp) = 0x03030303U;          /* R3 */
    *(--sp) = 0x02020202U;          /* R2 */
    *(--sp) = 0x01010101U;          /* R1 */
    *(--sp) = (uint32_t)arg;        /* R0 */

    /* Khung 8 thanh ghi do PendSV/SVC pop thủ công (R11..R4) */
    *(--sp) = 0x11111111U;          /* R11 */
    *(--sp) = 0x10101010U;          /* R10 */
    *(--sp) = 0x09090909U;          /* R9 */
    *(--sp) = 0x08080808U;          /* R8 */
    *(--sp) = 0x07070707U;          /* R7 */
    *(--sp) = 0x06060606U;          /* R6 */
    *(--sp) = 0x05050505U;          /* R5 */
    *(--sp) = 0x04040404U;          /* R4 */

    tcb->sp            = sp;
    tcb->name          = name;
    tcb->id            = id;
    tcb->base_prio     = prio;
    tcb->prio          = prio;
    tcb->state         = RTOS_STATE_READY;
    tcb->wake_tick     = 0;
    tcb->wait_obj      = 0;
    tcb->wait_mask     = 0;
    tcb->matched_flags = 0;
    tcb->wait_all      = 0;
    tcb->wait_clear    = 0;
    tcb->wait_result   = 0;
    tcb->run_count     = 0;

    return (int)id;
}

/* Được gọi từ PendSV_Handler (trong vùng tắt ngắt) */
void rtos_select_next_task(void) {
    uint32_t n = g_rtos_stats.num_tasks;
    uint8_t start_id = g_current_tcb ? (uint8_t)((g_current_tcb->id + 1U) % n) : 0U;

    rtos_tcb_t *best = &g_tcbs[0]; /* Fallback luôn có Idle Task (ID 0) READY */
    int best_prio = -1;

    for (uint32_t i = 0; i < n; i++) {
        uint32_t idx = (start_id + i) % n;
        rtos_tcb_t *t = &g_tcbs[idx];
        if (t->state == RTOS_STATE_READY && (int)t->prio > best_prio) {
            best_prio = (int)t->prio;
            best = t;
        }
    }

    if (g_current_tcb != best) {
        g_rtos_stats.ctx_switches++;
        g_current_tcb = best;
    }
    best->run_count++;
}

void rtos_start(void) {
    /* Đặt PendSV (bits 23:16) và SysTick (bits 31:24) ở độ ưu tiên thấp nhất (0xFF) */
    SCB_SHPR3 |= 0xFFFF0000U;

    /* Cấu hình SysTick 1 ms @ HSI 8 MHz */
    SYST_RVR = 8000U - 1U;
    SYST_CVR = 0U;
    SYST_CSR = (1U << 2) | (1U << 1) | (1U << 0); /* HCLK | TICKINT | ENABLE */

    /* Chọn task ưu tiên cao nhất để chạy đầu tiên */
    g_current_tcb = 0;
    rtos_select_next_task();
    s_started = 1;

    rtos_svc_start();
}

void SysTick_Handler(void) {
    uint32_t pm = crit_enter();
    uint32_t now = ++g_rtos_stats.tick_ms;
    uint8_t need_sched = 0;

    for (uint32_t i = 1; i < g_rtos_stats.num_tasks; i++) {
        rtos_tcb_t *t = &g_tcbs[i];
        if (t->state != RTOS_STATE_READY && t->wake_tick != RTOS_WAIT_FOREVER) {
            if ((int32_t)(now - t->wake_tick) >= 0) {
                t->wait_result = 0; /* Timeout / hết thời gian delay */
                t->wait_obj    = 0;
                t->state       = RTOS_STATE_READY;
                need_sched     = 1;
            }
        }
    }

    /* Round-robin mỗi 5 ms cho các task cùng mức ưu tiên hoặc khi có task vừa tỉnh dậy */
    if (need_sched || (now % 5U) == 0U) {
        trigger_pendsv();
    }
    crit_exit(pm);
}

void rtos_yield(void) {
    trigger_pendsv();
}

uint32_t rtos_now(void) {
    return g_rtos_stats.tick_ms;
}

void rtos_delay(uint32_t ms) {
    if (ms == 0) {
        rtos_yield();
        return;
    }
    uint32_t pm = crit_enter();
    rtos_tcb_t *cur = (rtos_tcb_t *)g_current_tcb;
    cur->wake_tick = g_rtos_stats.tick_ms + ms;
    cur->state     = RTOS_STATE_DELAYED;
    trigger_pendsv();
    crit_exit(pm);
}

void rtos_delay_until(uint32_t *last_wake_tick, uint32_t period_ms) {
    uint32_t pm = crit_enter();
    uint32_t target = *last_wake_tick + period_ms;
    *last_wake_tick = target;
    int32_t diff = (int32_t)(target - g_rtos_stats.tick_ms);
    if (diff > 0) {
        rtos_tcb_t *cur = (rtos_tcb_t *)g_current_tcb;
        cur->wake_tick = target;
        cur->state     = RTOS_STATE_DELAYED;
        trigger_pendsv();
    }
    crit_exit(pm);
}

/* ====== MUTEX (Có Priority Inheritance) ====== */
void rtos_mutex_init(rtos_mutex_t *m) {
    m->locked = 0;
    m->owner  = 0;
}

int rtos_mutex_lock(rtos_mutex_t *m, uint32_t timeout_ms) {
    uint32_t pm = crit_enter();
    rtos_tcb_t *cur = (rtos_tcb_t *)g_current_tcb;
    uint32_t deadline = (timeout_ms == RTOS_WAIT_FOREVER) ?
                        RTOS_WAIT_FOREVER : (g_rtos_stats.tick_ms + timeout_ms);

    while (m->locked) {
        if (timeout_ms == 0) {
            crit_exit(pm);
            return 0;
        }
        if (deadline != RTOS_WAIT_FOREVER &&
            (int32_t)(g_rtos_stats.tick_ms - deadline) >= 0) {
            crit_exit(pm);
            return 0;
        }

        /* Priority Inheritance */
        rtos_tcb_t *owner = (rtos_tcb_t *)m->owner;
        if (owner && owner->prio < cur->prio) {
            owner->prio = cur->prio;
        }

        cur->wait_obj    = m;
        cur->wait_result = 0;
        cur->wake_tick   = deadline;
        cur->state       = RTOS_STATE_WAIT_MUTEX;
        trigger_pendsv();
        crit_exit(pm);

        pm = crit_enter();
    }

    m->locked = 1;
    m->owner  = cur;
    crit_exit(pm);
    return 1;
}

void rtos_mutex_unlock(rtos_mutex_t *m) {
    uint32_t pm = crit_enter();
    rtos_tcb_t *cur = (rtos_tcb_t *)g_current_tcb;
    if (m->owner != cur) {
        crit_exit(pm);
        return;
    }

    cur->prio = cur->base_prio;
    m->locked = 0;
    m->owner  = 0;

    /* Đánh thức task ưu tiên cao nhất đang chờ để nó tự chiếm Mutex */
    rtos_tcb_t *best = 0;
    int best_prio = -1;
    for (uint32_t i = 1; i < g_rtos_stats.num_tasks; i++) {
        rtos_tcb_t *t = &g_tcbs[i];
        if (t->state == RTOS_STATE_WAIT_MUTEX && t->wait_obj == m) {
            if ((int)t->prio > best_prio) {
                best_prio = (int)t->prio;
                best = t;
            }
        }
    }

    if (best) {
        best->wait_obj    = 0;
        best->wait_result = 1;
        best->state       = RTOS_STATE_READY;
        trigger_pendsv();
    }
    crit_exit(pm);
}

/* ====== CỜ RTOS (EVENT FLAGS GROUP) ====== */
void rtos_event_init(rtos_event_t *ev) {
    ev->flags = 0;
}

static int event_match(uint32_t flags, uint32_t mask, uint8_t wait_all) {
    if (wait_all) return ((flags & mask) == mask);
    return ((flags & mask) != 0U);
}

void rtos_event_set(rtos_event_t *ev, uint32_t mask) {
    uint32_t pm = crit_enter();
    ev->flags |= mask;
    uint32_t clear_accum = 0;
    uint8_t woke = 0;

    for (uint32_t i = 1; i < g_rtos_stats.num_tasks; i++) {
        rtos_tcb_t *t = &g_tcbs[i];
        if (t->state == RTOS_STATE_WAIT_EVENT && t->wait_obj == ev) {
            if (event_match(ev->flags, t->wait_mask, t->wait_all)) {
                t->matched_flags = ev->flags & t->wait_mask;
                if (t->wait_clear) clear_accum |= t->matched_flags;
                t->wait_obj    = 0;
                t->wait_result = 1;
                t->state       = RTOS_STATE_READY;
                woke           = 1;
            }
        }
    }

    ev->flags &= ~clear_accum;
    if (woke) trigger_pendsv();
    crit_exit(pm);
}

void rtos_event_clear(rtos_event_t *ev, uint32_t mask) {
    uint32_t pm = crit_enter();
    ev->flags &= ~mask;
    crit_exit(pm);
}

uint32_t rtos_event_get(const rtos_event_t *ev) {
    return ev->flags;
}

uint32_t rtos_event_wait(rtos_event_t *ev, uint32_t mask,
                         uint8_t wait_all, uint8_t clear_on_exit,
                         uint32_t timeout_ms) {
    uint32_t pm = crit_enter();
    if (event_match(ev->flags, mask, wait_all)) {
        uint32_t matched = ev->flags & mask;
        if (clear_on_exit) ev->flags &= ~matched;
        crit_exit(pm);
        return matched;
    }

    if (timeout_ms == 0) {
        crit_exit(pm);
        return 0;
    }

    rtos_tcb_t *cur     = (rtos_tcb_t *)g_current_tcb;
    cur->wait_obj       = ev;
    cur->wait_mask      = mask;
    cur->wait_all       = wait_all;
    cur->wait_clear     = clear_on_exit;
    cur->matched_flags  = 0;
    cur->wait_result    = 0;
    cur->wake_tick      = (timeout_ms == RTOS_WAIT_FOREVER) ?
                          RTOS_WAIT_FOREVER : (g_rtos_stats.tick_ms + timeout_ms);
    cur->state          = RTOS_STATE_WAIT_EVENT;
    trigger_pendsv();
    crit_exit(pm);

    return cur->wait_result ? cur->matched_flags : 0U;
}

/* ====== MESSAGE QUEUE ====== */
void rtos_queue_init(rtos_queue_t *q, void *storage, uint16_t item_size, uint16_t capacity) {
    q->buf       = (uint8_t *)storage;
    q->item_size = item_size;
    q->capacity  = capacity;
    q->head      = 0;
    q->tail      = 0;
    q->count     = 0;
}

static void queue_wake_one(rtos_queue_t *q, uint8_t wait_state) {
    rtos_tcb_t *best = 0;
    int best_prio = -1;
    for (uint32_t i = 1; i < g_rtos_stats.num_tasks; i++) {
        rtos_tcb_t *t = &g_tcbs[i];
        if (t->state == wait_state && t->wait_obj == q) {
            if ((int)t->prio > best_prio) {
                best_prio = (int)t->prio;
                best = t;
            }
        }
    }
    if (best) {
        best->wait_obj    = 0;
        best->wait_result = 1;
        best->state       = RTOS_STATE_READY;
        trigger_pendsv();
    }
}

int rtos_queue_send(rtos_queue_t *q, const void *item, uint32_t timeout_ms) {
    uint32_t pm = crit_enter();
    if (q->count >= q->capacity) {
        if (timeout_ms == 0) {
            crit_exit(pm);
            return 0;
        }
        rtos_tcb_t *cur = (rtos_tcb_t *)g_current_tcb;
        cur->wait_obj    = q;
        cur->wait_result = 0;
        cur->wake_tick   = (timeout_ms == RTOS_WAIT_FOREVER) ?
                           RTOS_WAIT_FOREVER : (g_rtos_stats.tick_ms + timeout_ms);
        cur->state       = RTOS_STATE_WAIT_Q_SEND;
        trigger_pendsv();
        crit_exit(pm);

        pm = crit_enter();
        if (q->count >= q->capacity) {
            crit_exit(pm);
            return 0;
        }
    }

    mem_copy(&q->buf[q->head * q->item_size], (const uint8_t *)item, q->item_size);
    q->head = (uint16_t)((q->head + 1U) % q->capacity);
    q->count++;
    queue_wake_one(q, RTOS_STATE_WAIT_Q_RECV);
    crit_exit(pm);
    return 1;
}

int rtos_queue_recv(rtos_queue_t *q, void *out_item, uint32_t timeout_ms) {
    uint32_t pm = crit_enter();
    if (q->count == 0) {
        if (timeout_ms == 0) {
            crit_exit(pm);
            return 0;
        }
        rtos_tcb_t *cur = (rtos_tcb_t *)g_current_tcb;
        cur->wait_obj    = q;
        cur->wait_result = 0;
        cur->wake_tick   = (timeout_ms == RTOS_WAIT_FOREVER) ?
                           RTOS_WAIT_FOREVER : (g_rtos_stats.tick_ms + timeout_ms);
        cur->state       = RTOS_STATE_WAIT_Q_RECV;
        trigger_pendsv();
        crit_exit(pm);

        pm = crit_enter();
        if (q->count == 0) {
            crit_exit(pm);
            return 0;
        }
    }

    mem_copy((uint8_t *)out_item, &q->buf[q->tail * q->item_size], q->item_size);
    q->tail = (uint16_t)((q->tail + 1U) % q->capacity);
    q->count--;
    queue_wake_one(q, RTOS_STATE_WAIT_Q_SEND);
    crit_exit(pm);
    return 1;
}
