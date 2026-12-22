#!/usr/bin/env python3
"""Mo phong lap lich cua nhan RTOS (rtos_kernel.c) de ve bieu do thoi gian theo ti le.

Quy tac lay tu ma nguon:
  - SysTick 1 ms: danh thuc task het delay; pend PendSV neu co task thuc day hoac tick%5==0.
  - rtos_select_next_task(): quet tu id hien tai+1, chon task READY co prio lon nhat (hoa -> task gap truoc),
    Idle (id 0, prio 0) luon READY.
  - rtos_sched_lock(): PendSV bi hoan lai den khi unlock (moi giao dich I2C bit-bang).
  - Ham dong bo (event/queue/mutex/delay) pend PendSV ngay.
Thoi luong C_i SUY RA tu toc do bit (I2C ~80 kHz, USART 9600/115200), CHUA DO bang DWT.
Dau ra: danh sach doan (task, bat dau, ket thuc, trang thai) + khung TikZ.
"""
import sys, json

BYTE_I2C = 112.5      # us / byte (9 xung SCL, ~80 kHz)
I2C_OVH = 25.0        # us cho START/STOP
def i2c(nbytes): return nbytes * BYTE_I2C + I2C_OVH
CHAR_9600 = 1000000.0 * 10 / 9600      # 1041.7 us / byte
CHAR_115200 = 1000000.0 * 10 / 115200  # 86.8 us / byte

NAMES = ["Idle", "T1 SHT31", "T2 SGP40", "T3 BME680", "T4 BH1750", "T5 ZH03B",
         "T6 SenseAir", "T7 Packager", "T8 Monitor", "T9 Gateway", "T10 LCD"]
PRIO = [0, 3, 3, 3, 3, 4, 4, 3, 5, 5, 2]
READY, RUN, BLOCK = "ready", "run", "block"

# ---- kich ban (script) cua tung task o trang thai on dinh: moi action la mot tuple
def scripts(t0_ms, push_gw, lcd_bursts, lcd_run_us, lcd_dma_us):
    T = {}
    def sht31():
        yield ("lock_m",); yield ("run", i2c(3), True); yield ("unlock_m",)
        yield ("delay", 20)
        yield ("lock_m",); yield ("run", i2c(7), True); yield ("unlock_m",)
        yield ("run", 50, False); yield ("set_sens",); yield ("delay_until", t0_ms + 1000)
    def sgp40():
        yield ("lock_m",); yield ("run", i2c(9), True); yield ("unlock_m",)
        yield ("delay", 35)
        yield ("lock_m",); yield ("run", i2c(4), True); yield ("unlock_m",)
        yield ("run", 100, False); yield ("set_sens",); yield ("delay_until", t0_ms + 1000)
    def bme680():
        yield ("lock_m",)
        for _ in range(5): yield ("run", i2c(3), True)
        yield ("unlock_m",)
        yield ("delay", 180)
        yield ("delay_until", t0_ms + 3000)
    def bh1750():
        yield ("lock_m",); yield ("run", i2c(3), True); yield ("unlock_m",)
        yield ("run", 20, False); yield ("set_sens",); yield ("delay_until", t0_ms + 1000)
    def zh03b():
        yield ("run", 100, False); yield ("delay_until", t0_ms + 200)
    def senseair():
        yield ("run", 6 * CHAR_9600, False)     # usart1_send 8 byte: vong while(TXE) ~ (n-2) thoi gian ky tu
        yield ("delay", 80)
    def packager():
        yield ("wait_sens",)
        yield ("run", 100, False)
        yield ("q_send", "mon")
        if push_gw: yield ("q_send", "gw")
        yield ("set_lcd",)
        yield ("delay", 500)
    def monitor():
        yield ("q_recv", "mon"); yield ("run", 100, False)
    def gateway():
        yield ("q_recv", "gw"); yield ("run", 38 * CHAR_115200, False)   # usart3_send 38 byte, cho TC
    def lcd():
        yield ("wait_lcd",)
        for _ in range(lcd_bursts):
            yield ("run", lcd_run_us, False); yield ("dma", lcd_dma_us)
    return [None, sht31, sgp40, bme680, bh1750, zh03b, senseair, packager, monitor, gateway, lcd]

class Task:
    def __init__(s, i, gen):
        s.id, s.prio, s.gen = i, PRIO[i], gen
        s.state = READY if i == 0 else BLOCK
        s.wake_us = None        # het han delay/timeout (chi danh thuc o tick) 
        s.dma_us = None         # hoan thanh DMA (ngat, danh thuc ngay)
        s.wait = None           # ("sens"|"mon"|"gw"|"lcd"|"mutex")
        s.rem = 0; s.lock = False; s.cur = None

def simulate(t0_ms=6000, window_ms=60, push_gw=True, lcd_bursts=4, lcd_run_us=2000, lcd_dma_us=4000):
    sc = scripts(t0_ms, push_gw, lcd_bursts, lcd_run_us, lcd_dma_us)
    tasks = [Task(i, None) for i in range(11)]
    for i in range(1, 11): tasks[i].gen = sc[i]()
    # trang thai ngay truoc t0: T1..T6 vua het delay (se duoc danh thuc o tick t0); T7..T10 dang cho
    for i in (1, 2, 3, 4, 5, 6):
        tasks[i].state = BLOCK; tasks[i].wake_us = 0
    tasks[7].wait = "sens"; tasks[7].state = BLOCK; tasks[7].wake_us = 10**12
    tasks[8].wait = "mon"; tasks[8].state = BLOCK; tasks[8].wake_us = 10**12
    tasks[9].wait = "gw"; tasks[9].state = BLOCK; tasks[9].wake_us = 10**12
    tasks[10].wait = "lcd"; tasks[10].state = BLOCK; tasks[10].wake_us = 10**12
    for i in (7, 8, 9, 10):  # chuan bi generator den cho chan (action dau la wait)
        a = next(tasks[i].gen); assert a[0] in ("wait_sens", "q_recv", "wait_lcd"); tasks[i].cur = a
    mutex = {"owner": None, "waiters": []}
    sens_bits = [0]; qlen = {"mon": 0, "gw": 0}; lcd_flag = [0]
    sched_locked = [0]; pending = [False]
    current = [0]
    segs = []    # (task, t_start, t_end, state)
    events = []  # (t, text)
    now = 0.0   # us (tinh tu t0)
    end = window_ms * 1000.0
    next_tick = 0.0   # tick tai t0 (task wake_us=0)
    last_state = {}

    def ready(t): return t.state == READY
    def select():
        n = len(tasks); start = (current[0] + 1) % n
        best = tasks[0]; bp = -1
        for k in range(n):
            t = tasks[(start + k) % n]
            if t.state == READY and t.prio > bp: bp, best = t.prio, t
        current[0] = best.id
    def pend():
        if sched_locked[0]: pending[0] = True
        else: do_pendsv[0] = True
    do_pendsv = [False]

    def wake_if(obj_name):
        woke = False
        for t in tasks:
            if t.state == BLOCK and t.wait == obj_name:
                t.state = READY; t.wait = None; t.wake_us = None; t.cur = None; woke = True
                break
        return woke

    def advance_gen(t):
        """lay action ke tiep cua task (khi no chay xong action truoc)."""
        try:
            t.cur = next(t.gen)
        except StopIteration:
            # vong lap: tao lai generator
            t.gen = sc[t.id](); t.cur = next(t.gen)
        a = t.cur
        if a[0] == "run": t.rem = a[1]; t.lock = a[2]

    def exec_nonrun(t):
        """thuc hien cac action tuc thoi cho tau den khi gap 'run' hoac bi chan. Tra ve True neu bi chan."""
        while True:
            a = t.cur
            k = a[0]
            if k == "run":
                return False
            if k == "lock_m":
                if mutex["owner"] is None: mutex["owner"] = t.id
                else:
                    t.state = BLOCK; t.wait = "mutex"; t.wake_us = now + 100000; mutex["waiters"].append(t.id)
                    pend(); return True
            elif k == "unlock_m":
                mutex["owner"] = None
                if mutex["waiters"]:
                    w = tasks[mutex["waiters"].pop(0)]
                    mutex["owner"] = w.id; w.state = READY; w.wait = None; w.wake_us = None
                    advance_gen(w)   # w tiep tuc sau lock_m
                    pend()
            elif k == "delay":
                t.state = BLOCK; t.wake_us = (int(now // 1000.0) + a[1]) * 1000.0; t.wait = "timer"; pend(); advance_gen(t); return True
            elif k == "delay_until":
                t.state = BLOCK; t.wake_us = (a[1] - t0_ms) * 1000.0; t.wait = "timer"; pend(); advance_gen(t); return True
            elif k == "dma":
                t.state = BLOCK; t.dma_us = now + a[1]; t.wait = "dma"; pend(); advance_gen(t); return True
            elif k == "set_sens":
                sens_bits[0] = 1
                if wake_if("sens"):
                    sens_bits[0] = 0; pend()
            elif k == "set_lcd":
                lcd_flag[0] = 1
                if wake_if("lcd"): lcd_flag[0] = 0; pend()
            elif k == "q_send":
                q = a[1]
                qlen[q] += 1
                if wake_if(q): qlen[q] -= 1; pend()
            elif k == "wait_sens":
                if sens_bits[0]: sens_bits[0] = 0
                else: t.state = BLOCK; t.wait = "sens"; t.wake_us = now + 1000000.0; pend(); advance_gen(t); return True
            elif k == "q_recv":
                q = a[1]
                if qlen[q]: qlen[q] -= 1
                else: t.state = BLOCK; t.wait = q; t.wake_us = now + 1000000.0; pend(); advance_gen(t); return True
            elif k == "wait_lcd":
                if lcd_flag[0]: lcd_flag[0] = 0
                else: t.state = BLOCK; t.wait = "lcd"; t.wake_us = now + 1000000.0; pend(); advance_gen(t); return True
            advance_gen(t)

    # luu y: task T7..T10 dang cho tai action dau; khi duoc danh thuc, cur=None -> advance de lay action ke tiep
    # (sau action wait)
    def resume(t):
        if t.cur is None: advance_gen(t)
        if t.cur[0] != "run":
            blocked = exec_nonrun(t)
            return blocked
        return False

    def record(tid, t1, st):
        if t1 <= now_rec[0]: return
        segs.append((tid, now_rec[0], t1, st)); now_rec[0] = t1
    now_rec = [0.0]

    # khoi tao: cho tick dau tien tai t=0
    current[0] = 0
    started = {t.id: False for t in tasks}
    # vong mo phong
    log_states = []   # (t, [state of each task], running id)
    prev_snapshot = None
    def snapshot(t_from, t_to):
        nonlocal prev_snapshot
        snap = tuple(("run" if (current[0] == t.id) else t.state) if t.id else ("run" if current[0] == 0 else "ready") for t in tasks)
        log_states.append((t_from, t_to, snap))

    t = 0.0
    # tick tai t=0
    def do_tick():
        woke = False
        for k in range(1, 11):
            x = tasks[k]
            if x.state == BLOCK and x.wake_us is not None and x.dma_us is None and x.wake_us <= t + 1e-6:
                if x.wait == "mutex": mutex["waiters"].remove(x.id) if x.id in mutex["waiters"] else None
                x.state = READY; x.wait = None; x.wake_us = None
                if x.cur is None: pass
                woke = True
        ms = int(round(t / 1000.0))
        if woke or ((t0_ms + ms) % 5 == 0): pend()
    def do_dma():
        for k in range(1, 11):
            x = tasks[k]
            if x.state == BLOCK and x.dma_us is not None and x.dma_us <= t + 1e-6:
                x.state = READY; x.dma_us = None; x.wait = None; pend()
    def pendsv():
        if sched_locked[0]: pending[0] = True; return
        select()
    # chay
    last_t = 0.0
    tick_us = 0.0
    do_tick()
    while t < end - 1e-9:
        now = t
        # xu ly pendsv dang cho
        if do_pendsv[0] and not sched_locked[0]:
            do_pendsv[0] = False; select()
        c = tasks[current[0]]
        # neu task dang READY & chua co action 'run' thi nap
        if current[0] != 0 and c.state == READY:
            if c.cur is None or c.cur[0] != "run":
                if c.cur is None: advance_gen(c)
                if c.cur[0] != "run":
                    blocked = exec_nonrun(c)
                    if do_pendsv[0] and not sched_locked[0]:
                        do_pendsv[0] = False; select()
                    continue
            # bat dau 1 doan run
            if c.cur[0] == "run" and c.lock and sched_locked[0] == 0 and getattr(c, "_lk", None) != id(c.cur):
                sched_locked[0] = 1; c._lk = id(c.cur)
        # thoi diem ke tiep: tick, dma, het doan run
        nxt_tick = (int(t // 1000.0) + 1) * 1000.0
        cand = [nxt_tick, end]
        for k in range(1, 11):
            if tasks[k].dma_us is not None: cand.append(tasks[k].dma_us)
        run_end = None
        if current[0] != 0 and c.state == READY and c.cur[0] == "run":
            run_end = t + c.rem; cand.append(run_end)
        t_next = min(x for x in cand if x > t + 1e-9) if any(x > t + 1e-9 for x in cand) else end
        t_next = min(cand_x for cand_x in cand if cand_x > t + 1e-9)
        dt = t_next - t
        assert current[0] == 0 or tasks[current[0]].state == READY, ('running task not ready', t, current[0])
        snapshot(t, t_next)
        if run_end is not None:
            c.rem -= dt
        t = t_next
        now = t
        if run_end is not None and abs(t - run_end) < 1e-6:
            c.rem = 0
            if c.lock:
                sched_locked[0] = 0; c._lk = None
                if pending[0]: pending[0] = False; do_pendsv[0] = True
            advance_gen(c)
        if abs(t - round(t / 1000.0) * 1000.0) < 1e-6 and t < end - 1e-9 or abs(t - round(t / 1000.0) * 1000.0) < 1e-6:
            do_tick()
        do_dma()
    return log_states

def merge(log_states):
    out = []
    for a, b, snap in log_states:
        if out and out[-1][2] == snap and abs(out[-1][1] - a) < 1e-6:
            out[-1] = (out[-1][0], b, snap)
        else: out.append((a, b, snap))
    return out

# ---------------- sinh TikZ ----------------
ROWS = [8, 9, 5, 6, 1, 2, 3, 4, 7, 10, 0]   # thu tu hang: prio cao -> thap
def timelines(ls, nt=11):
    tl = {i: [] for i in range(nt)}
    for a, b, snap in ls:
        for i in range(nt):
            st = snap[i]
            if i and st not in ("run", "ready"): st = "block"
            if tl[i] and tl[i][-1][2] == st and abs(tl[i][-1][1] - a) < 1e-6:
                tl[i][-1] = (tl[i][-1][0], b, st)
            else: tl[i].append((a, b, st))
    return tl

def check(ls, window_ms):
    tot = 0.0
    for a, b, snap in ls:
        assert sum(1 for s in snap if s == "run") == 1, (a, snap)
        tot += b - a
    assert abs(tot - window_ms * 1000.0) < 1e-3, tot
    # thoi gian chay + Idle = cua so
    return True

def tikz(ls, window_ms, sc=0.33, rh=0.62):
    tl = timelines(ls)
    L = []
    L.append("% Sinh tu sim/sched_trace.py -- KHONG sua tay")
    L.append("\\begin{tikzpicture}[x=%.3fcm,y=1cm,font=\\scriptsize]" % sc)
    top = 0
    ys = {}
    for k, i in enumerate(ROWS): ys[i] = -(k + 1) * rh
    ytick = 0.0
    # luoi 5 ms
    ybot = ys[0] - 0.45
    for m in range(0, window_ms + 1, 5):
        L.append("\\draw[gray!45,very thin] (%d,%.2f) -- (%d,%.2f);" % (m, ytick + 0.05, m, ybot))
        L.append("\\node[below] at (%d,%.2f) {%d};" % (m, ybot, m))
    L.append("\\draw[->] (0,%.2f) -- (%d,%.2f) node[right] {$t-t_0$ (ms)};" % (ybot, window_ms + 2, ybot))
    # SysTick
    L.append("\\node[left] at (0,%.2f) {SysTick (1\\,ms)};" % (ytick + 0.18))
    for m in range(0, window_ms + 1):
        h = 0.28 if m % 5 == 0 else 0.14
        L.append("\\draw[red!70!black,thin] (%d,%.2f) -- (%d,%.2f);" % (m, ytick, m, ytick + h))
    for i in ROWS:
        y = ys[i]
        label = ("%s (%d)" % (NAMES[i].replace(" ", "~"), PRIO[i])) if i else "Idle (0)"
        L.append("\\node[left] at (0,%.2f) {%s};" % (y, label))
        L.append("\\draw[gray!60,very thin] (0,%.2f) -- (%d,%.2f);" % (y - 0.22, window_ms, y - 0.22))
        for a, b, st in tl[i]:
            x0, x1 = a / 1000.0, b / 1000.0
            w = max(x1 - x0, 0.45 / sc * 0.1)   # doan rat ngan: ve toi thieu ~0.45 mm
            if st == "run":
                sty = "fill=blue!30,draw=black,line width=0.3pt"
                if i == 10: sty = "pattern=north east lines,pattern color=black!60,draw=black,line width=0.3pt"
                if i == 0: sty = "fill=gray!25,draw=black,line width=0.3pt"
                L.append("\\draw[%s] (%.3f,%.2f) rectangle (%.3f,%.2f);" % (sty, x0, y - 0.22, x0 + w, y + 0.22))
            elif st == "ready":
                L.append("\\draw[dashed,line width=0.3pt] (%.3f,%.2f) rectangle (%.3f,%.2f);" % (x0, y - 0.22, x1, y - 0.04))
    L.append("\\end{tikzpicture}")
    return "\n".join(L)

if __name__ == "__main__":
    W = 45
    ls = merge(simulate(window_ms=W))
    check(ls, W)
    for a, b, snap in ls:
        run = [NAMES[i] for i, st in enumerate(snap) if st == "run"]
        rdy = [NAMES[i] for i, st in enumerate(snap) if st == "ready" and i]
        print(f"{a/1000:8.3f}-{b/1000:8.3f} ms RUN={run} READY={rdy}")
    open(sys.argv[1] if len(sys.argv) > 1 else "sched_trace.tex", "w").write(tikz(ls, W) + "\n")
