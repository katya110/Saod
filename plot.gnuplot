set terminal pngcairo size 1000,600 enhanced font "Arial,12"
set xlabel "Количество элементов" font "Arial,11"
set ylabel "Время, мс" font "Arial,11"
set grid xtics ytics lc rgb "#CCCCCC" lt 1 lw 1
set key top left box

# ============================================
# ТАБЛИЦА 3а (строки 0..9) — случайные ключи
# ============================================
set output "graph_alpha_rand_ins.png"
set title "Таблица 3а, вставка (случайные ключи)" font "Arial,12"
plot "rez.txt" every ::0::9 using 1:2 with linespoints title "alpha=0.5"  lw 2 pt 7 ps 1.5 lc rgb "#FF3333", \
     "rez.txt" every ::0::9 using 1:3 with linespoints title "alpha=0.67" lw 2 pt 9 ps 1.5 lc rgb "#3333FF", \
     "rez.txt" every ::0::9 using 1:4 with linespoints title "alpha=1.0"  lw 2 pt 5 ps 1.5 lc rgb "#009933"

set output "graph_alpha_rand_src.png"
set title "Таблица 3а, поиск (случайные ключи)" font "Arial,12"
plot "rez.txt" every ::0::9 using 1:5 with linespoints title "alpha=0.5"  lw 2 pt 7 ps 1.5 lc rgb "#FF3333", \
     "rez.txt" every ::0::9 using 1:6 with linespoints title "alpha=0.67" lw 2 pt 9 ps 1.5 lc rgb "#3333FF", \
     "rez.txt" every ::0::9 using 1:7 with linespoints title "alpha=1.0"  lw 2 pt 5 ps 1.5 lc rgb "#009933"

set output "graph_alpha_rand_del.png"
set title "Таблица 3а, удаление (случайные ключи)" font "Arial,12"
plot "rez.txt" every ::0::9 using 1:8  with linespoints title "alpha=0.5"  lw 2 pt 7 ps 1.5 lc rgb "#FF3333", \
     "rez.txt" every ::0::9 using 1:9  with linespoints title "alpha=0.67" lw 2 pt 9 ps 1.5 lc rgb "#3333FF", \
     "rez.txt" every ::0::9 using 1:10 with linespoints title "alpha=1.0"  lw 2 pt 5 ps 1.5 lc rgb "#009933"

# ============================================
# ТАБЛИЦА 3б (строки 10..19) — отсортированные ключи
# ============================================
set output "graph_alpha_sort_ins.png"
set title "Таблица 3б, вставка (отсортированные ключи)" font "Arial,12"
plot "rez.txt" every ::10::19 using 1:2 with linespoints title "alpha=0.5"  lw 2 pt 7 ps 1.5 lc rgb "#FF3333", \
     "rez.txt" every ::10::19 using 1:3 with linespoints title "alpha=0.67" lw 2 pt 9 ps 1.5 lc rgb "#3333FF", \
     "rez.txt" every ::10::19 using 1:4 with linespoints title "alpha=1.0"  lw 2 pt 5 ps 1.5 lc rgb "#009933"

set output "graph_alpha_sort_src.png"
set title "Таблица 3б, поиск (отсортированные ключи)" font "Arial,12"
plot "rez.txt" every ::10::19 using 1:5 with linespoints title "alpha=0.5"  lw 2 pt 7 ps 1.5 lc rgb "#FF3333", \
     "rez.txt" every ::10::19 using 1:6 with linespoints title "alpha=0.67" lw 2 pt 9 ps 1.5 lc rgb "#3333FF", \
     "rez.txt" every ::10::19 using 1:7 with linespoints title "alpha=1.0"  lw 2 pt 5 ps 1.5 lc rgb "#009933"

set output "graph_alpha_sort_del.png"
set title "Таблица 3б, удаление (отсортированные ключи)" font "Arial,12"
plot "rez.txt" every ::10::19 using 1:8  with linespoints title "alpha=0.5"  lw 2 pt 7 ps 1.5 lc rgb "#FF3333", \
     "rez.txt" every ::10::19 using 1:9  with linespoints title "alpha=0.67" lw 2 pt 9 ps 1.5 lc rgb "#3333FF", \
     "rez.txt" every ::10::19 using 1:10 with linespoints title "alpha=1.0"  lw 2 pt 5 ps 1.5 lc rgb "#009933"