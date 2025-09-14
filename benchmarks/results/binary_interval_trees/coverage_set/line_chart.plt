set terminal png size 800,600
set output "coverage_set_calculation_comparison.png"

set title 'Coverage Set Calculation Speed'
set xlabel 'Tree Size (bits)'
set ylabel 'Execution Time (ns)'
set logscale x 2

plot '928e5e11cf86b17d98b52828ea83f59bafc71332_naive_implementation.dat' using 1:2 with linespoints title 'Original Coverage Set Calculation', \
	'3f074e9ad8c1135e61c4118eaa62d9b4be2a8b0c.dat' using 1:2 with linespoints title 'Optimized (log2(N))'
