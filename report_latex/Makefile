# Dùng: make (build PDF), make clean (xoá file phụ; KHÔNG xoá main.pdf)
all:
	latexmk -pdf -interaction=nonstopmode -halt-on-error main.tex
clean:
	latexmk -c
.PHONY: all clean
