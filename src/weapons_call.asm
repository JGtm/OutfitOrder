; The game's call to its weapon reader, replaced by a jump to here (weapons.h): the stack and the registers are those of that call.
; So this makes the same call, to our function, and goes back right after the one of the game.
extern my_rank:proc
extern g_rank_back:qword
.code
rank_call proc
    call my_rank
    jmp qword ptr [g_rank_back]
rank_call endp
end
