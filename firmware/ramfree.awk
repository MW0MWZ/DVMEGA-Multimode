# RAM left for the stack on the Uno: 2048 less .data, .bss and .noinit
# (avr-size -A output).
/^\.(data|bss|noinit) / { used += $2 }
END { print 2048 - used }
