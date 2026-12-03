set terminal pngcairo size 800,600 enhanced font 'Verdana,12'
set output 'plot.png'
set title 'Function and its Derivative'
set xlabel 'x'
set ylabel 'y'
set grid
set key right top box
set xrange [-10:10]
set yrange [-10:10]
plot (sin(((15 * (x ** 3)) + 9)) + (cos(((15 * x) - 7)) ** 3)) title 'f(x)' with lines lw 2 lc 'blue', ((cos(((15 * (x ** 3)) + 9)) * (45 * (x ** 2))) + ((3 * (cos(((15 * x) - 7)) ** 2)) * (-15 * sin(((15 * x) - 7))))) title 'f''(x)' with lines lw 2 lc 'red' dt 2, (((((0.840613 + (0.840613 * x)) + (0.420306 * (x ** 2))) + (0.140102 * (x ** 3))) + (0.0350255 * (x ** 4))) + (0.00700511 * (x ** 5))) title 'T(x)' with lines lw 2 lc 'green' dt 3, ((16.8035 * x) + 0.840613) title 'g(x)' with lines lw 2 lc 'orange' dt 4
