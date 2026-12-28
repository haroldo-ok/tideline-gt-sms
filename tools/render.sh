for i in 0 1 2 3 4 5 6 $([ -z "$LITE" ] && echo 7); do tools/world $i gen/s$i >gen/s$i.txt & [ $((i%2)) = 1 ] && wait; done; wait
