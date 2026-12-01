# Bitsy's tables (pure Python; writes ../bitsy/bs_tables.h; nothing else reads or writes on import):
#   TIME: the synced values, fastest first (1/64 .. 1/2 with triplets, in beats Q12), then the free
#         range from slow to fast (0.5 Hz .. 1 kHz, as a delay length in 44.1 kHz samples), as Heaven's Gates' RATE
#   CLOCK: the delay's sample rate, 500 Hz .. 44.1 kHz on a log scale, 32 steps (0.3: a Shift value; Q16 of 44.1 kHz)
#   python3 gen_tables.py
import math, os
HERE = os.path.dirname(os.path.abspath(__file__))
SYNC = [('1/64', 1, 16), ('1/32t', 1, 12), ('1/32', 1, 8), ('1/16t', 1, 6), ('1/16', 1, 4), ('1/8t', 1, 3),
        ('1/8', 1, 2), ('1/4t', 2, 3), ('1/4', 1, 1), ('1/2t', 4, 3), ('1/2', 2, 1)]   # (name, beats = a / b); 0.4 (Tim):
                                                                                        # no dotted values
NFREE, F0, F1 = 48, 0.5, 1000.0
CLK_LO = 500.0

def hz_name(f):
    if f >= 1000: return '%.1f khz' % (f / 1000)
    if f >= 100: return '%d hz' % round(f)
    if f >= 10: return '%d hz' % round(f)
    return '%.1f hz' % f

def main():
    names, val = [], []
    for n, a, b in SYNC: names.append(n); val.append(round(4096 * a / b))
    free = []
    for i in range(NFREE):
        f = F0 * (F1 / F0) ** (i / (NFREE - 1))
        names.append(hz_name(f)); val.append(max(2, round(44100 / f))); free.append(f)
    clk = [round(65536 * CLK_LO * (44100 / CLK_LO) ** (i / 31) / 44100) for i in range(32)]
    clk[31] = 65536
    out = ['/* Bitsy: tables from test/gen_tables.py (don\'t edit). */', '#ifndef BS_TABLES_H', '#define BS_TABLES_H',
           '#include <stdint.h>', '#define BS_NSYNC %d' % len(SYNC), '#define BS_NTIME %d' % len(names),
           '/* TIME: 0 .. BS_NSYNC - 1 synced (beats, Q12), then free (a delay length in 44.1 kHz samples) */',
           'static const uint32_t bs_time_val[BS_NTIME] = {']
    for i in range(0, len(val), 12): out.append('    ' + ', '.join(str(v) for v in val[i:i + 12]) + ',')
    out += ['};', 'static const char *const bs_time_name[BS_NTIME] = {']
    for i in range(0, len(names), 8): out.append('    ' + ', '.join('"%s"' % s for s in names[i:i + 8]) + ',')
    out += ['};', '#define BS_NCLK 32', '/* CLOCK: the delay\'s sample rate at each of its 32 steps, Q16 of 44.1 kHz */',
            'static const uint32_t bs_clk_tab[BS_NCLK] = {']
    for i in range(0, 32, 12): out.append('    ' + ', '.join(str(v) for v in clk[i:i + 12]) + ',')
    out += ['};', '#endif', '']
    p = os.path.join(HERE, '..', 'bitsy', 'bs_tables.h')
    open(p, 'w').write('\n'.join(out)); print('wrote', p, len(names), 'TIME values')

if __name__ == '__main__': main()
