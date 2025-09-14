set terminal png size 800,600
set output "accuracy_for_various_m_b_values_reddit_author.png"

set title 'String Mapping Accuracy Reddit Author Column'
set xlabel 'b'
set ylabel 'Accuracy'
set yrange [0:1.1]
set key at graph 0.95, 0.95

plot for [i=0:11] 'out_author.dat' index i using 1:2 with lines title sprintf("m = %d", i+4)