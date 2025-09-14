set terminal png size 800,600
set output ARG2

set title 'Bloom Filter Insertions With Increasing Key Size'
set xlabel 'Key Size (Bytes)'
set ylabel 'Execution Time (ns)'
#set logscale x 2

#f(x) = a*(log(x)/log(2))+b # Logarithmic fit
f(x) = a*x+b # Linear fit
fit f(x) ARG1 using 1:2 via a, b

plot ARG1 using 1:2 with linespoints title 'Bloom Filter Insertions With Increasing Key Size', \
	f(x) title 'Linear Fit' with lines