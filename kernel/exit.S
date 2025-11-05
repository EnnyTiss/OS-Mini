.globl exit
exit:
    movl %eax, (%esp)     # placer la valeur de retour comme argument
    call exit_processus   # appeler la version C de exit avec l’argument dans la pile
1:  jmp 1b                # boucle infinie