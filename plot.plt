set terminal pngcairo size 800,600 enhanced font 'Verdana,12'
set output 'plot.png'
set title 'Function and its Derivative'
set xlabel 'x'
set ylabel 'y'
set grid
set key right top box
set xrange [-10:10]
set yrange [-10:10]
plot (sin(x) + cos((2 * x))) title 'f(x)' with lines lw 2 lc 'blue', (cos(x) - (2 * sin((2 * x)))) title 'f''(x)' with lines lw 2 lc 'red' dt 2
