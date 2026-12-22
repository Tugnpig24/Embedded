#!/usr/bin/env python3
"""Sinh 3 hinh thay the cho slide nhom (slide 13, 17, 18): .tex doc lap -> PDF -> PNG.
Hinh 17 dung bo mo phong lap lich sched_trace.py (mot CPU, moi thoi diem dung mot hang chay)."""
import sys, os
sys.path.insert(0, os.path.dirname(__file__))
import sched_trace as S

HEAD = r"""\documentclass[tikz,border=6pt]{standalone}
\usepackage[T5]{fontenc}\usepackage[utf8]{inputenc}\usepackage[vietnamese]{babel}\usepackage{lmodern}
\renewcommand{\familydefault}{\sfdefault}
\usetikzlibrary{arrows.meta,positioning,patterns,calc,fit}
\begin{document}
"""
TAIL = "\\end{document}\n"

# ------------------------------------------------------------------ Slide 17: bieu do thuc thi
def fig17(path):
    W = 45
    ls = S.merge(S.simulate(window_ms=W)); S.check(ls, W)
    tl = S.timelines(ls)
    sc, rh = 0.36, 0.78
    rows = S.ROWS
    ys = {i: -(k + 1) * rh for k, i in enumerate(rows)}
    o = [HEAD, r"\begin{tikzpicture}[x=%.3fcm,y=1cm,font=\small]" % sc]
    ybot = ys[0] - 0.55
    for m in range(0, W + 1, 5):
        o.append(r"\draw[gray!45,very thin] (%d,0.1) -- (%d,%.2f); \node[below] at (%d,%.2f) {%d};" % (m, m, ybot, m, ybot, m))
    o.append(r"\draw[->,thick] (0,%.2f) -- (%d,%.2f) node[right] {$t-t_0$ (ms)};" % (ybot, W + 2, ybot))
    o.append(r"\node[left,font=\footnotesize] at (-0.3,0.25) {SysTick 1\,ms (đỏ cao: tick chia hết cho 5)};")
    for m in range(0, W + 1):
        h = 0.34 if m % 5 == 0 else 0.17
        o.append(r"\draw[red!70!black] (%d,0) -- (%d,%.2f);" % (m, m, h))
    for i in rows:
        y = ys[i]
        lab = "%s (ưu tiên %d)" % (S.NAMES[i].replace(" ", "~"), S.PRIO[i]) if i else "Idle (WFI)"
        o.append(r"\node[left] at (-0.3,%.2f) {%s};" % (y, lab))
        o.append(r"\draw[gray!60,very thin] (0,%.2f) -- (%d,%.2f);" % (y - 0.3, W, y - 0.3))
        for a, b, st in tl[i]:
            x0, x1 = a / 1000.0, b / 1000.0
            w = max(x1 - x0, 0.09 / sc * 0.5)
            if st == "run":
                sty = "fill=blue!30,draw=black,line width=0.4pt"
                if i == 10: sty = "pattern=north east lines,pattern color=black!60,draw=black,line width=0.4pt"
                if i == 0: sty = "fill=gray!25,draw=black,line width=0.4pt"
                o.append(r"\draw[%s] (%.3f,%.2f) rectangle (%.3f,%.2f);" % (sty, x0, y - 0.3, x0 + w, y + 0.3))
            elif st == "ready":
                o.append(r"\draw[dashed,line width=0.4pt] (%.3f,%.2f) rectangle (%.3f,%.2f);" % (x0, y - 0.3, x1, y - 0.05))
    notes = [(6, 6.5, r"gửi 8 byte bằng polling TXE: \textbf{giữ CPU 6,3\,ms}, rồi ngủ 80\,ms"),
             (1, 6.9, r"ghi lệnh 0,4\,ms $\to$ ngủ 20\,ms; đọc lúc tick 26"),
             (2, 8.0, r"ghi lệnh 1,0\,ms $\to$ ngủ 35\,ms; đọc lúc tick 42"),
             (3, 9.8, r"giữ mutex, ghi 5 thanh ghi (1,8\,ms) $\to$ ngủ 180\,ms"),
             (4, 10.2, r"đọc 0,4\,ms, đặt cờ $\to$ Packager thức dậy"),
             (7, 10.6, r"đóng gói 0,1\,ms $\to$ queue $\to$ Monitor chạy ngay"),
             (9, 14.0, r"\textbf{gửi DATA 38\,B: 3,3\,ms} (polling USART3)"),
             (8, 11.0, r"0,1\,ms"),]
    for rid, x, txt in notes:
        o.append(r"\node[anchor=west,font=\footnotesize,text=red!60!black] at (%.2f,%.2f) {%s};" % (x, ys[rid], txt))
    o.append(r"\node[anchor=west,font=\footnotesize,text=black!70] at (34.6,%.2f) {\emph{LCD: 4 đợt giả định}};" % ys[10])
    # chu giai
    ly = ybot - 0.95
    o.append(r"\draw[fill=blue!30,draw=black] (0,%.2f) rectangle (1.2,%.2f) node[right=2pt,font=\footnotesize] {đang chạy (mỗi lúc đúng một hàng)};" % (ly - 0.12, ly + 0.12))
    o.append(r"\draw[dashed] (18,%.2f) rectangle (19.2,%.2f) node[right=2pt,font=\footnotesize] {sẵn sàng, chờ CPU};" % (ly - 0.12, ly + 0.12))
    o.append(r"\draw[gray] (30,%.2f) -- (31.2,%.2f) node[right=2pt,font=\footnotesize,black] {ngủ / chờ (không dùng CPU)};" % (ly, ly))
    o.append(r"\node[anchor=west,font=\scriptsize,text=black!70] at (0,%.2f) {Tình huống xấu nhất: mọi task chu kỳ cùng đến hạn (mỗi 6\,s) và gói DATA 4\,s đến hạn. Thời gian CPU suy từ tốc độ bit (I2C 80\,kHz, USART 9600/115200), chưa đo bằng DWT.};" % (ly - 0.55))
    o.append(r"\end{tikzpicture}" + "\n" + TAIL)
    open(path, "w").write("\n".join(o))
    idle = sum(b - a for a, b, st in tl[0] if st == "run") / 1000.0
    return idle

# ------------------------------------------------------------------ Slide 18: thoi gian da tang (giay)
def fig18(path):
    W = 28
    sc = 0.58
    rows = [("SHT31 / SGP40 / BH1750 (1 s)", 1, "blue!60!black", 1.0), ("ZH03B nhận khung (1 s)", 1, "orange!70!black", 1.0),
            ("S8 CO$_2$ (2 s)", 2, "teal", 2.0), ("BME680 (3 s)", 3, "green!50!black", 3.0)]
    o = [HEAD, r"\begin{tikzpicture}[x=%.3fcm,y=1cm,font=\small,>={Stealth}]" % sc]
    y = 0.0; ys = {}
    names = ["sens1", "zh", "s8", "bme", "data", "ping", "post"]
    labs = [r"SHT31, SGP40, BH1750 (1\,s)", r"ZH03B: khung PM (1\,s)", r"S8 CO$_2$ (2\,s)", r"BME680 (3\,s)",
            r"STM32 $\to$ ESP32: DATA (4\,s)", r"PING $\to$ PONG (3\,s)", r"ESP32 $\to$ ThingsBoard (POST)"]
    for k, n in enumerate(names): ys[n] = -k * 0.85 - (0.9 if n == "post" else 0)
    ybot = ys["post"] - 0.7
    for t in range(0, W + 1, 4):
        o.append(r"\draw[gray!45,very thin] (%d,0.35) -- (%d,%.2f);" % (t, t, ybot))
    o.append(r"\draw[->,thick] (0,%.2f) -- (%d,%.2f) node[right] {$t$ (s)};" % (ybot, W + 1, ybot))
    for t in range(0, W + 1, 2):
        o.append(r"\draw (%d,%.2f) -- (%d,%.2f) node[below,font=\footnotesize] {%d};" % (t, ybot + 0.08, t, ybot - 0.08, t))
    for n, l in zip(names, labs):
        o.append(r"\node[left] at (-0.3,%.2f) {%s};" % (ys[n], l))
        o.append(r"\draw[gray!50,very thin] (0,%.2f) -- (%d,%.2f);" % (ys[n] - 0.25, W, ys[n] - 0.25))
    def imp(n, ts, col):
        for t in ts: o.append(r"\draw[%s,line width=1.4pt] (%.2f,%.2f) -- (%.2f,%.2f);" % (col, t, ys[n] - 0.2, t, ys[n] + 0.2))
    imp("sens1", range(0, W + 1), "blue!60!black"); imp("zh", range(0, W + 1), "orange!70!black")
    imp("s8", range(0, W + 1, 2), "teal"); imp("bme", range(0, W + 1, 3), "green!50!black")
    data = list(range(4, W + 1, 4))
    for t in data: o.append(r"\fill[blue!50!black] (%d,%.2f) circle (0.09);" % (t, ys["data"]))
    for t in data: o.append(r"\node[above,font=\scriptsize] at (%d,%.2f) {\#%d};" % (t, ys["data"] + 0.1, data.index(t) + 1))
    for t in range(3, W + 1, 3): o.append(r"\fill[gray!70!black] (%.2f,%.2f) -- (%.2f,%.2f) -- (%.2f,%.2f) -- cycle;" % (t - 0.14, ys["ping"] - 0.2, t + 0.14, ys["ping"] - 0.2, t, ys["ping"] + 0.2))
    # POST: lan dau + moi 16 s + canh bao
    post = [(4, "1 mẫu (gói đầu)", "green!50!black"), (20, "4 mẫu (hết cửa sổ 16\\,s)", "green!50!black"), (24, "1 mẫu: cảnh báo đổi", "red")]
    for t, lab, col in post:
        o.append(r"\draw[->,%s,thick] (%d,%.2f) -- (%d,%.2f);" % (col, t, ys["post"] - 0.25, t, ys["post"] + 0.28))
    o.append(r"\node[anchor=south,font=\scriptsize,text=green!40!black,align=center] at (4,%.2f) {1 mẫu\\(gói đầu)};" % (ys["post"] + 0.28))
    o.append(r"\node[anchor=south,font=\scriptsize,text=green!40!black,align=center] at (20,%.2f) {4 mẫu\\(sau 16\,s)};" % (ys["post"] + 0.28))
    o.append(r"\node[anchor=south,font=\scriptsize,text=red,align=center] at (24.0,%.2f) {1 mẫu: cảnh báo đổi\\(gói \#6 mang cờ mới)};" % (ys["post"] + 0.28))
    o.append(r"\draw[red,dashed] (24,%.2f) -- (24,%.2f);" % (ys["data"] - 0.1, ys["post"] - 0.25))
    o.append(r"\node[anchor=north west,font=\scriptsize,text=black!70,text width=%.1fcm] at (0,%.2f) {Mỗi vạch/chấm là một \emph{sự kiện tức thời}, không phải thời gian chạy CPU (mỗi lần chỉ vài ms). DATA phát khi Packager chạy và đã $\ge$4000\,ms kể từ lần trước; ESP32 POST ở mẫu đầu tiên, rồi mỗi 16\,s, hoặc ngay khi gói DATA mang cờ cảnh báo mới tới.};" % (W*sc, ybot - 0.5))
    o.append(r"\end{tikzpicture}" + "\n" + TAIL)
    open(path, "w").write("\n".join(o))

# ------------------------------------------------------------------ Slide 13: khoi dong + chuyen ngu canh
def fig13(path):
    o = [HEAD, r"""\begin{tikzpicture}[font=\small,>={Stealth},
 box/.style={draw,rounded corners=3pt,align=center,text width=7.6cm,inner sep=5pt,fill=white},
 st/.style={box,text width=11.5cm}]
\node[draw,rounded corners=10pt,fill=red!70!black,text=white,font=\bfseries,inner sep=6pt] (m) at (3.8,0) {main()};
\node[box,below=0.5cm of m] (i) {\textbf{Khởi tạo phần cứng và tạo task}\\ mỗi task có ngăn xếp riêng (PSP) và TCB; ngắt và nhân dùng ngăn xếp MSP};
\node[box,below=0.5cm of i] (s) {\textbf{rtos\_start()}\\ SysTick = 1\,ms; PendSV và SysTick ở ưu tiên thấp nhất (0xFF);\\ chọn task ưu tiên cao nhất rồi gọi SVC};
\node[draw,rounded corners=18pt,fill=red!70!black,text=white,font=\bfseries,text width=6.5cm,align=center,inner sep=9pt,below=0.7cm of s] (run) {TASK ĐANG CHẠY\\[-1pt]{\footnotesize\mdseries (chế độ luồng, ngăn xếp PSP)}};
\draw[->] (m)--(i); \draw[->] (i)--(s); \draw[->] (s)--(run);
\node[st,fill=yellow!25,anchor=north west] (a) at (9.2,0.6) {\textbf{1. Có yêu cầu đổi task $\to$ đặt cờ PendSV}\\[2pt]
{\footnotesize • task gọi \texttt{rtos\_delay}, chờ mutex/event/queue (tự chặn mình)\\ • một lệnh đồng bộ đánh thức task khác (event/queue/mutex)\\ • tick có task hết hạn chờ, hoặc tick chia hết cho 5 (round-robin)\\ • nếu đang \texttt{rtos\_sched\_lock} (giao dịch I2C): hoãn đến lúc unlock}};
\node[st,fill=red!8,below=0.45cm of a] (b) {\textbf{2. PendSV: lưu task cũ}\\[2pt]
{\footnotesize phần cứng tự cất R0--R3, R12, LR, PC, xPSR; assembly cất R4--R11 vào PSP cũ, lưu đỉnh ngăn xếp vào TCB}};
\node[st,fill=green!10,below=0.45cm of b] (c) {\textbf{3. \texttt{rtos\_select\_next\_task()}}\\[2pt]
{\footnotesize quét các task bắt đầu từ id kế tiếp, chọn task READY có ưu tiên lớn nhất (bằng nhau thì gặp trước: round-robin);\\ không có task nào READY thì chạy Idle (\texttt{WFI})}};
\node[st,fill=red!8,below=0.45cm of c] (d) {\textbf{4. Nạp task mới và thoát PendSV}\\[2pt]
{\footnotesize assembly nạp R4--R11 từ PSP mới, cập nhật PSP; phần cứng tự nạp 8 thanh ghi còn lại và chạy tiếp đúng dòng lệnh}};
\draw[->] (a)--(b); \draw[->] (b)--(c); \draw[->] (c)--(d);
\draw[->,thick] (run.east) -- ++(1.2,0) |- (a.west);
\draw[->,thick] (d.south) -- ++(0,-0.5) -| (run.south);
\end{tikzpicture}
""" + TAIL]
    open(path, "w").write("\n".join(o))

if __name__ == "__main__":
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    idle = fig17(os.path.join(out, "slide17_lap_lich.tex"))
    fig18(os.path.join(out, "slide18_thoi_gian_da_tang.tex"))
    fig13(os.path.join(out, "slide13_chuyen_ngu_canh.tex"))
    print("idle in 45ms window: %.2f ms" % idle)
