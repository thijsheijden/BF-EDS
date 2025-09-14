set terminal pngcairo size 1200,900
set output 'accuracy_for_various_m_b_values_reddit_author_multiplot.png'

# Set up a multiplot layout: 4 rows x 3 cols (adjust if needed)
set multiplot layout 4,3 title "String Mapping Accuracy Reddit Author Column" font ",14"

do for [i=0:11] {
    set title sprintf("m = %d", i+4)
    set yrange [0:1.1]
    plot 'out_author.dat' index i using 1:2 with linespoints title ''
}

unset multiplot
