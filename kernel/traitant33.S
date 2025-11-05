.globl traitant_IT_33
#début du traitant
traitant_IT_33:
    # sauvegarde des registres importants
        pushl %eax
        pushl %edx
        pushl %ecx
    # appel a la fonction C realisant le traitant
        call handler_it_kbd
    # restauration des registres importants
        popl %ecx
        popl %edx
        popl %eax
    # fin du traitant
        iret