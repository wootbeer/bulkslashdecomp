"""SH-2 instructions: decode one 16-bit word to what the GNU assembler takes back to the same word."""

# pattern, text, kind. n m = registers, d = displacement, i = immediate
# kinds: '' plain, bra bsr bt bts (delayed bt/bf) jmp jsr rts rte braf bsrf trapa pcw pcl mova
_T = '''
0000nnnn00000010 stc sr,Rn
0000nnnn00010010 stc gbr,Rn
0000nnnn00100010 stc vbr,Rn
0000nnnn00000011 bsrf Rn |bsrf
0000nnnn00100011 braf Rn |braf
0000nnnnmmmm0100 mov.b Rm,@(r0,Rn)
0000nnnnmmmm0101 mov.w Rm,@(r0,Rn)
0000nnnnmmmm0110 mov.l Rm,@(r0,Rn)
0000nnnnmmmm0111 mul.l Rm,Rn
0000000000001000 clrt
0000000000011000 sett
0000000000101000 clrmac
0000000000001001 nop
0000000000011001 div0u
0000nnnn00101001 movt Rn
0000nnnn00001010 sts mach,Rn
0000nnnn00011010 sts macl,Rn
0000nnnn00101010 sts pr,Rn
0000000000001011 rts |rts
0000000000011011 sleep
0000000000101011 rte |rte
0000nnnnmmmm1100 mov.b @(r0,Rm),Rn
0000nnnnmmmm1101 mov.w @(r0,Rm),Rn
0000nnnnmmmm1110 mov.l @(r0,Rm),Rn
0000nnnnmmmm1111 mac.l @Rm+,@Rn+
0001nnnnmmmmdddd mov.l Rm,@(D4,Rn)
0010nnnnmmmm0000 mov.b Rm,@Rn
0010nnnnmmmm0001 mov.w Rm,@Rn
0010nnnnmmmm0010 mov.l Rm,@Rn
0010nnnnmmmm0100 mov.b Rm,@-Rn
0010nnnnmmmm0101 mov.w Rm,@-Rn
0010nnnnmmmm0110 mov.l Rm,@-Rn
0010nnnnmmmm0111 div0s Rm,Rn
0010nnnnmmmm1000 tst Rm,Rn
0010nnnnmmmm1001 and Rm,Rn
0010nnnnmmmm1010 xor Rm,Rn
0010nnnnmmmm1011 or Rm,Rn
0010nnnnmmmm1100 cmp/str Rm,Rn
0010nnnnmmmm1101 xtrct Rm,Rn
0010nnnnmmmm1110 mulu.w Rm,Rn
0010nnnnmmmm1111 muls.w Rm,Rn
0011nnnnmmmm0000 cmp/eq Rm,Rn
0011nnnnmmmm0010 cmp/hs Rm,Rn
0011nnnnmmmm0011 cmp/ge Rm,Rn
0011nnnnmmmm0100 div1 Rm,Rn
0011nnnnmmmm0101 dmulu.l Rm,Rn
0011nnnnmmmm0110 cmp/hi Rm,Rn
0011nnnnmmmm0111 cmp/gt Rm,Rn
0011nnnnmmmm1000 sub Rm,Rn
0011nnnnmmmm1010 subc Rm,Rn
0011nnnnmmmm1011 subv Rm,Rn
0011nnnnmmmm1100 add Rm,Rn
0011nnnnmmmm1101 dmuls.l Rm,Rn
0011nnnnmmmm1110 addc Rm,Rn
0011nnnnmmmm1111 addv Rm,Rn
0100nnnn00000000 shll Rn
0100nnnn00010000 dt Rn
0100nnnn00100000 shal Rn
0100nnnn00000001 shlr Rn
0100nnnn00010001 cmp/pz Rn
0100nnnn00100001 shar Rn
0100nnnn00000010 sts.l mach,@-Rn
0100nnnn00010010 sts.l macl,@-Rn
0100nnnn00100010 sts.l pr,@-Rn
0100nnnn00000011 stc.l sr,@-Rn
0100nnnn00010011 stc.l gbr,@-Rn
0100nnnn00100011 stc.l vbr,@-Rn
0100nnnn00000100 rotl Rn
0100nnnn00100100 rotcl Rn
0100nnnn00000101 rotr Rn
0100nnnn00010101 cmp/pl Rn
0100nnnn00100101 rotcr Rn
0100nnnn00000110 lds.l @Rn+,mach
0100nnnn00010110 lds.l @Rn+,macl
0100nnnn00100110 lds.l @Rn+,pr
0100nnnn00000111 ldc.l @Rn+,sr
0100nnnn00010111 ldc.l @Rn+,gbr
0100nnnn00100111 ldc.l @Rn+,vbr
0100nnnn00001000 shll2 Rn
0100nnnn00011000 shll8 Rn
0100nnnn00101000 shll16 Rn
0100nnnn00001001 shlr2 Rn
0100nnnn00011001 shlr8 Rn
0100nnnn00101001 shlr16 Rn
0100nnnn00001010 lds Rn,mach
0100nnnn00011010 lds Rn,macl
0100nnnn00101010 lds Rn,pr
0100nnnn00001011 jsr @Rn |jsr
0100nnnn00011011 tas.b @Rn
0100nnnn00101011 jmp @Rn |jmp
0100nnnn00001110 ldc Rn,sr
0100nnnn00011110 ldc Rn,gbr
0100nnnn00101110 ldc Rn,vbr
0100nnnnmmmm1111 mac.w @Rm+,@Rn+
0101nnnnmmmmdddd mov.l @(D4,Rm),Rn
0110nnnnmmmm0000 mov.b @Rm,Rn
0110nnnnmmmm0001 mov.w @Rm,Rn
0110nnnnmmmm0010 mov.l @Rm,Rn
0110nnnnmmmm0011 mov Rm,Rn
0110nnnnmmmm0100 mov.b @Rm+,Rn
0110nnnnmmmm0101 mov.w @Rm+,Rn
0110nnnnmmmm0110 mov.l @Rm+,Rn
0110nnnnmmmm0111 not Rm,Rn
0110nnnnmmmm1000 swap.b Rm,Rn
0110nnnnmmmm1001 swap.w Rm,Rn
0110nnnnmmmm1010 negc Rm,Rn
0110nnnnmmmm1011 neg Rm,Rn
0110nnnnmmmm1100 extu.b Rm,Rn
0110nnnnmmmm1101 extu.w Rm,Rn
0110nnnnmmmm1110 exts.b Rm,Rn
0110nnnnmmmm1111 exts.w Rm,Rn
0111nnnniiiiiiii add #S,Rn
10000000nnnndddd mov.b r0,@(D1,Rn)
10000001nnnndddd mov.w r0,@(D2,Rn)
10000100mmmmdddd mov.b @(D1,Rm),r0
10000101mmmmdddd mov.w @(D2,Rm),r0
10001000iiiiiiii cmp/eq #S,r0
10001001dddddddd bt B8 |bt
10001011dddddddd bf B8 |bt
10001101dddddddd bt.s B8 |bts
10001111dddddddd bf.s B8 |bts
1001nnnndddddddd mov.w PW,Rn |pcw
1010dddddddddddd bra B12 |bra
1011dddddddddddd bsr B12 |bsr
11000000dddddddd mov.b r0,@(G1,gbr)
11000001dddddddd mov.w r0,@(G2,gbr)
11000010dddddddd mov.l r0,@(G4,gbr)
11000011iiiiiiii trapa #U |trapa
11000100dddddddd mov.b @(G1,gbr),r0
11000101dddddddd mov.w @(G2,gbr),r0
11000110dddddddd mov.l @(G4,gbr),r0
11000111dddddddd mova PL,r0 |mova
11001000iiiiiiii tst #U,r0
11001001iiiiiiii and #U,r0
11001010iiiiiiii xor #U,r0
11001011iiiiiiii or #U,r0
11001100iiiiiiii tst.b #U,@(r0,gbr)
11001101iiiiiiii and.b #U,@(r0,gbr)
11001110iiiiiiii xor.b #U,@(r0,gbr)
11001111iiiiiiii or.b #U,@(r0,gbr)
1101nnnndddddddd mov.l PL,Rn |pcl
1110nnnniiiiiiii mov #S,Rn
'''


def _table():
    t = [None] * 65536
    for line in _T.strip().splitlines():
        pat, text = line.split(' ', 1)
        text, _, kind = text.partition(' |')
        mask = int(''.join('1' if c in '01' else '0' for c in pat), 2)
        val = int(''.join('1' if c == '1' else '0' for c in pat), 2)
        free = 0xFFFF & ~mask
        x = free
        while True:
            t[val | x] = (text, kind, pat)
            if not x:
                break
            x = (x - 1) & free
    return t


_TABLE = _table()
DELAYED = {'bra', 'bsr', 'bts', 'jmp', 'jsr', 'rts', 'rte', 'braf', 'bsrf'}
ENDS = {'bra', 'jmp', 'rts', 'rte', 'braf'}


class Ins:
    __slots__ = ('word', 'text', 'kind', 'target', 'n', 'm')


def decode(word, pc):
    """The instruction, or None. `text` has {} where the label of `target` goes."""
    e = _TABLE[word]
    if e is None:
        return None
    i = Ins()
    text, i.kind, pat = e
    i.word, i.target = word, None
    at = pat.find('n')
    i.n = word >> (12 - at) & 15 if at >= 0 else None
    at = pat.find('m')
    i.m = word >> (12 - at) & 15 if at >= 0 else None
    if i.n is not None:
        text = text.replace('Rn', f'r{i.n}')
    if i.m is not None:
        text = text.replace('Rm', f'r{i.m}')
    lo = word & 255
    s8 = lo - 256 if lo > 127 else lo
    if 'D4' in text:
        text = text.replace('D4', str((word & 15) * 4))
    elif 'D2' in text:
        text = text.replace('D2', str((word & 15) * 2))
    elif 'D1' in text:
        text = text.replace('D1', str(word & 15))
    elif '#S' in text:
        text = text.replace('#S', f'#{s8}')
    elif '#U' in text:
        text = text.replace('#U', f'#{lo}')
    elif 'G' in text:
        for k in '124':
            text = text.replace('G' + k, str(lo * int(k)))
    elif 'B8' in text:
        i.target = pc + 4 + s8 * 2
        text = text.replace('B8', '{}')
    elif 'B12' in text:
        d = word & 0xFFF
        i.target = pc + 4 + (d - 4096 if d > 2047 else d) * 2
        text = text.replace('B12', '{}')
    elif 'PW' in text:
        i.target = pc + 4 + lo * 2
        text = text.replace('PW', '{}')
    elif 'PL' in text:
        i.target = (pc & ~3) + 4 + lo * 4
        text = text.replace('PL', '{}')
    i.text = text
    return i
