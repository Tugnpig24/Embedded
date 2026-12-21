#ifndef RTOS_H
#define RTOS_H

#include <stdint.h>

#define RTOS_MAX_TASKS          12U
#define RTOS_WAIT_FOREVER       0xFFFFFFFFU

/* Trạng thái Task */
#define RTOS_STATE_READY        0U
#define RTOS_STATE_DELAYED      1U
#define RTOS_STATE_WAIT_MUTEX   2U
#define RTOS_STATE_WAIT_EVENT   3U
#define RTOS_STATE_WAIT_Q_RECV  4U
#define RTOS_STATE_WAIT_Q_SEND  5U

typedef void (*rtos_task_fn_t)(void *arg);

/* Task Control Block (sp BẮT BUỘC nằm ở offset 0 cho Assembly PendSV/SVC) */
typedef struct {
    volatile uint32_t *sp;
    const char        *name;
    uint8_t            id;
    uint8_t            base_prio;
    uint8_t            prio;
    uint8_t            state;
    uint32_t           wake_tick;
    void              *wait_obj;
    uint32_t           wait_mask;
    uint32_t           matched_flags;
    uint8_t            wait_all;
    uint8_t            wait_clear;
    uint8_t            wait_result;
    uint32_t           run_count;
} rtos_tcb_t;

/* Mutex (có Priority Inheritance) */
typedef struct {
    volatile uint8_t     locked;
    volatile rtos_tcb_t *owner;
} rtos_mutex_t;

/* Cờ RTOS (32-bit Event Flags Group) */
typedef struct {
    volatile uint32_t flags;
} rtos_event_t;

/* Message Queue */
typedef struct {
    uint8_t          *buf;
    uint16_t          item_size;
    uint16_t          capacity;
    volatile uint16_t head;
    volatile uint16_t tail;
    volatile uint16_t count;
} rtos_queue_t;

/* Thống kê Kernel */
typedef struct {
    volatile uint32_t tick_ms;
    volatile uint32_t ctx_switches;
    volatile uint32_t idle_wfi_count;
    uint32_t          num_tasks;
} rtos_stats_t;

extern volatile rtos_tcb_t  *g_current_tcb;
extern rtos_tcb_t            g_tcbs[RTOS_MAX_TASKS];
extern volatile rtos_stats_t g_rtos_stats;

/* Core Kernel APIs */
void     rtos_init(void);
int      rtos_task_create(const char *name, rtos_task_fn_t fn, void *arg,
                          uint8_t prio, uint32_t *stack_buf, uint32_t stack_words);
void     rtos_start(void);
void     rtos_yield(void);
void     rtos_sched_lock(void);
void     rtos_sched_unlock(void);
uint32_t rtos_now(void);
void     rtos_delay(uint32_t ms);
void     rtos_delay_until(uint32_t *last_wake_tick, uint32_t period_ms);

/* Mutex APIs */
void     rtos_mutex_init(rtos_mutex_t *m);
int      rtos_mutex_lock(rtos_mutex_t *m, uint32_t timeout_ms);
void     rtos_mutex_unlock(rtos_mutex_t *m);

/* Event Flags (Cờ RTOS) APIs */
void     rtos_event_init(rtos_event_t *ev);
void     rtos_event_set(rtos_event_t *ev, uint32_t mask);
void     rtos_event_clear(rtos_event_t *ev, uint32_t mask);
uint32_t rtos_event_get(const rtos_event_t *ev);
uint32_t rtos_event_wait(rtos_event_t *ev, uint32_t mask,
                         uint8_t wait_all, uint8_t clear_on_exit,
                         uint32_t timeout_ms);

/* Message Queue APIs */
void     rtos_queue_init(rtos_queue_t *q, void *storage, uint16_t item_size, uint16_t capacity);
int      rtos_queue_send(rtos_queue_t *q, const void *item, uint32_t timeout_ms);
int      rtos_queue_recv(rtos_queue_t *q, void *out_item, uint32_t timeout_ms);

#endif
