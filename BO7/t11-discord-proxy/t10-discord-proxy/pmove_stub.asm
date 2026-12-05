; Mid-function hook for pmove.cpp: runs at 0x458731e in the trace function 0x4587190, after its ignore list is built,
; with the trace query in rbx. Saves the volatile registers, calls pmove_ignore_players(query), then resumes through
; the Detours trampoline (which holds the overwritten mov rax, [rbx+30h] / cmp byte ptr [rax+4a1h], 0).

extern pmove_ignore_players:proc
extern pmove_ignore_resume:qword

.code

pmove_ignore_stub proc
    push rax
    push rcx
    push rdx
    push r8
    push r9
    push r10
    push r11
    sub rsp, 88h                        ; 6 xmm saves + shadow space; 7 pushes + 88h keeps rsp 16-aligned
    movdqu xmmword ptr [rsp + 20h], xmm0
    movdqu xmmword ptr [rsp + 30h], xmm1
    movdqu xmmword ptr [rsp + 40h], xmm2
    movdqu xmmword ptr [rsp + 50h], xmm3
    movdqu xmmword ptr [rsp + 60h], xmm4
    movdqu xmmword ptr [rsp + 70h], xmm5
    mov rcx, rbx
    call pmove_ignore_players
    movdqu xmm0, xmmword ptr [rsp + 20h]
    movdqu xmm1, xmmword ptr [rsp + 30h]
    movdqu xmm2, xmmword ptr [rsp + 40h]
    movdqu xmm3, xmmword ptr [rsp + 50h]
    movdqu xmm4, xmmword ptr [rsp + 60h]
    movdqu xmm5, xmmword ptr [rsp + 70h]
    add rsp, 88h
    pop r11
    pop r10
    pop r9
    pop r8
    pop rdx
    pop rcx
    pop rax
    jmp qword ptr [pmove_ignore_resume]
pmove_ignore_stub endp

end
