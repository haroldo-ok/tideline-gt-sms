; Tideline GT - tile stream player.  Uploads are display-safe (>=27 cycles between VRAM writes).
	.module video
	.include "banks.inc"
	.globl _up_buf,_combo_tab,_cur_bank,_cur_ptr,_ram_code
	.globl _video_init,_video_upload,_video_commit
MAP	.equ 0xFFFF
	.area _DATA
last_combo: .ds 1
c2:	.ds 1
c3:	.ds 1
cr:	.ds 1
	.area _CODE
; ---- expanders, copied to RAM because the colour logic is patched in
st2:	ld e,#0
	.db 0xDD,0x2E,8		; ld ixl,8
l2row:	ld b,(hl)
st2p:
	ld a,e
	nop
	out (0xBE),a
	inc l
	nop
	ld a,e
	nop
	out (0xBE),a
	nop
	nop
	ld a,e
	nop
	out (0xBE),a
	.db 0xDD,0x2D		; dec ixl (nothing below touches Z)
	ld a,e
	nop
	out (0xBE),a
	jr nz,l2row
	ret
st3:	ld e,#0
	.db 0xDD,0x2E,8
l3row:	ld b,(hl)
	inc l
	ld c,(hl)
	ld a,b
	or c
	ld d,a
st3p:
	ld a,e
	nop
	out (0xBE),a
	inc l
	nop
	ld a,e
	nop
	out (0xBE),a
	nop
	nop
	ld a,e
	nop
	out (0xBE),a
	.db 0xDD,0x2D		; dec ixl (nothing below touches Z)
	ld a,e
	nop
	out (0xBE),a
	jr nz,l3row
	ret
stend:
O3	.equ st3-st2
OP2	.equ st2p-st2
OP3	.equ st3p-st2
_video_init::
	ld hl,#st2
	ld de,#_ram_code
	ld bc,#stend-st2
	ldir
	ret
; a = slot -> VRAM write address set
.macro SETSLOT
	rrca
	rrca
	rrca
	ld d,a
	and #0xE0
	di
	out (0xBF),a
	ld a,d
	and #0x1F
	or #0x40
	out (0xBF),a
	ei
.endm
; de = packed address: low MASK bits + top 2 bits = bank, rest = address
.macro FETCHADDR MASK,BASE
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	push hl
	ld a,d
	rlca
	rlca
	and #3
	add a,a
	add a,a
	add a,a
	add a,a
	ld b,a
	ld a,e
	and #MASK
	add a,b
	add a,#BASE
	ld (MAP),a
	ld a,e
	and #0xFF-MASK
	ld l,a
	ld a,d
	and #0x3F
	or #0x80
	ld h,a
.endm
.macro PATCH P,?pl
	ld a,(hl)
	inc hl
	push hl
	ld hl,#last_combo
	cp (hl)
	jr z,pl
	ld (hl),a
	ld l,a
	ld h,#0
	add hl,hl
	add hl,hl
	add hl,hl
	ld de,#_combo_tab
	add hl,de
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld (_ram_code+P+0),de
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld (_ram_code+P+6),de
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld (_ram_code+P+12),de
	ld e,(hl)
	inc hl
	ld d,(hl)
	inc hl
	ld (_ram_code+P+18),de
pl:	pop hl
.endm
; ---- read the next step record, upload its tiles, leave cur_ptr at the cell list
_video_upload::
	push ix
	ld a,(_cur_bank)
	ld (MAP),a
	ld hl,(_cur_ptr)
	ld a,h
	cp #0xC0
	jr z,nextbk
	ld a,(hl)
	inc a
	jr nz,v3
nextbk:	ld a,(_cur_bank)
	inc a
	ld (_cur_bank),a
	ld (MAP),a
	ld hl,#0x8000
v3:	ld de,#_up_buf
	ld a,(hl)
	inc hl
	ld (c2),a
	call copy4
	ld a,(hl)
	inc hl
	ld (c3),a
	call copy4
	ld a,(hl)
	inc hl
	ld (cr),a
	or a
	jr z,v4
	ld c,a
	ld b,#0
	push hl
	ld l,c
	ld h,b
	add hl,hl
	add hl,bc
	ld b,h
	ld c,l
	pop hl
	ldir
v4:	ld (_cur_ptr),hl
	ld hl,#_up_buf
	ld a,#0xFF		; force a patch: compare against an impossible pair is not available,
	ld (last_combo),a	; so 255 is patched explicitly when it comes first
	ld a,(c2)
	or a
	jr z,do3
	ld b,a
	push hl
	inc hl
	ld a,(hl)
	cpl
	ld (last_combo),a
	pop hl
v5:	push bc
	ld a,(hl)
	inc hl
	SETSLOT
	PATCH OP2
	FETCHADDR 7,T2_BANK
	call _ram_code
	pop hl
	pop bc
	dec b
	jp nz,v5
do3:	ld a,(c3)
	or a
	jr z,dor
	ld b,a
	push hl
	inc hl
	ld a,(hl)
	cpl
	ld (last_combo),a
	pop hl
v6:	push bc
	ld a,(hl)
	inc hl
	SETSLOT
	PATCH OP3
	FETCHADDR 15,T3_BANK
	call _ram_code+O3
	pop hl
	pop bc
	dec b
	jp nz,v6
dor:	ld a,(cr)
	or a
	jr z,v8
	ld b,a
v7:	push bc
	ld a,(hl)
	inc hl
	SETSLOT
	FETCHADDR 31,TR_BANK
	ld bc,#0x20BE
v71:	outi
	jr nz,v71
	pop hl
	pop bc
	djnz v7
v8:	pop ix
	ret
copy4:	or a
	ret z
	ld c,a
	ld b,#0
	sla c
	rl b
	sla c
	rl b
	ldir
	ret
; ---- name table changes: fast while blanking, then paced (stays ahead of the beam)
; short header: flips<<6 | (count-1)<<4 | skip.  Jumps to ESC when skip = 15
.macro SHORTHEAD ESC,?s1
	ld c,(hl)
	inc hl
	ld a,c
	and #0x0F
	cp #0x0F
	jr z,ESC
	add a,a
	add a,e
	ld e,a
	jr nc,s1
	inc d
s1:	ld a,c
	rrca
	rrca
	rrca
	rrca
	and #3
	inc a
.endm
.macro RUNHEAD ?h1,?h2
	ld a,(hl)		; skip
	inc hl
	add a,a
	jr nc,h1
	inc d
h1:	add a,e
	ld e,a
	jr nc,h2
	inc d
h2:	ld c,(hl)		; count | flips<<6
	inc hl
	ld a,c
	and #0x3F
.endm
.macro RUNADDR ?h3
	ld b,a
	ld a,e
	out (0xBF),a
	ld a,d
	out (0xBF),a
	ld a,b
	add a,a
	add a,e
	ld e,a
	jr nc,h3
	inc d
h3:	ld a,c
	and #0xC0
	rlca
	rlca
	rlca
	ld c,#0xBE
.endm
_video_commit::
	di
	ld a,(_cur_bank)
	ld (MAP),a
	ld hl,(_cur_ptr)
	ld de,#0x7800+192	; row 3
v11:	SHORTHEAD v10
	RUNADDR
v13:	outi
	out (0xBE),a
	jp nz,v13
	jp v11
v10:	RUNHEAD
	jr z,v12
	RUNADDR
	jp v13
v12:	dec hl			; zero count: skip 0 = end, 1 = go paced, 255 = long skip
	dec hl
	ld a,(hl)
	inc hl
	inc hl
	or a
	jp z,v19
	inc a
	jp z,v11
	dec de			; undo the marker's skip of one cell
	dec de
v14:	SHORTHEAD v17
	RUNADDR
v16:	outi
	nop
	nop
	nop
	nop
	out (0xBE),a
	nop
	jp nz,v16
	jp v14
v17:	RUNHEAD
	jr z,v15
	RUNADDR
	jp v16
v15:	dec hl
	dec hl
	ld a,(hl)
	inc hl
	inc hl
	or a
	jp nz,v14
v19:	ld (_cur_ptr),hl
	ei
	ret

; u16 mul8(u8 a (A), u8 b (L)) -> DE   (sdcccall 1)
	.globl _mul8
_mul8::
	ld e,l
	ld d,#0
	ld h,a
	ld l,d
	add hl,hl
	jr nc,m0
	add hl,de
m0:
	add hl,hl
	jr nc,m1
	add hl,de
m1:
	add hl,hl
	jr nc,m2
	add hl,de
m2:
	add hl,hl
	jr nc,m3
	add hl,de
m3:
	add hl,hl
	jr nc,m4
	add hl,de
m4:
	add hl,hl
	jr nc,m5
	add hl,de
m5:
	add hl,hl
	jr nc,m6
	add hl,de
m6:
	add hl,hl
	jr nc,m7
	add hl,de
m7:
	ex de,hl
	ret
