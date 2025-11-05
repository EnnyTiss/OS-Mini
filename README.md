## Projet réalisé par : 
    - Arawinth Ganesh Alexander Camatchy
    - Oumayma Jamali
    - Adrien Ligné

## Lien de la documentation du projet :
    https://systemes.pages.ensimag.fr/psys-doc/

## Entry point de noyau :
    kernel_start dans Kernel/start.c

## Compilation du projet :
Les commandes pour compiler le projet :

    Commande `make run` -> `make clean && make` + `qemu-system-i386 -machine q35 -m 256 -kernel kernel/kernel.bin`
    Commande `make debug` -> `make clean && make` + `qemu-system-i386 -machine q35 -m 256 -kernel kernel/kernel.bin -S -s`

Après compilation, c'est le shell de la phase 7 qui est lancé avec la liste des commandes disponibles:
- ps : Afficher les informations sur les processus existants
- clear : Effacer l'ecran
- echo : Faire passer l'affichage en mode echo on ou echo off
- exit : Quitter le shell
- tests : Lancer tous les tests du noyau
- test <n> : Lancer le test n du noyau
- help : Afficher cette aide

## Avancement Roadmap :
    Phase 1 : OK 
    Phase 2 : OK
    Phase 3 : OK
    Phase 3 bis : OK
    Phase 4 : OK
    Phase 4 bis : OK
    Phase 5 : NOK (non commencée)
    Phase 6 : OK
    Phase 7 : OK (shell minimaliste)
    Phase extension : NOK (non commencée)


## Gros bugs rencontrés (et corrigés) :
Bien qu'il y ait eu des bugs mineurs comme dans tout projet, certains étaient plus bloquants ou ont pris plus de temps à corriger :

    PHASE 2 et 3 : 
        - Pile mal allouée
        - Mauvaises adresses dans la pile donc pagefault (écran bleu)
        - Long débuguage
    
    PHASE 6 :
        - Processus bloqués mais ils ne récupèrent pas la sortie 
        - Ecrasement du buffer de sortie -> problème avec le caractère ASCII 13 (entrée) qui envoie un '\0' au lieu de '\n'
        - Priorité des processus BLOCKED_IO non prise en compte dans l'ordonnanceur quand on veut les réveiller

        
