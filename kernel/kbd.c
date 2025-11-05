#include "kbd.h"
#include "console.h"
#include "cpu.h"


static char kbd_buf[KBD_BUF_SIZE];
static int kbd_buf_start = 0;
static int kbd_buf_end = 0;
static int kbd_line_ready;


void write(const char* str, unsigned long len) {
    if (echo_in_cons) cons_write(str, len);
}

/*
* Vous devez implanter keyboard_data.
 * Cette fonction reçoit une chaîne de caractères qui
 * correspond au texte converti à partir des scan codes
* prendre en compte les cas ASCII type 13...*/
void keyboard_data(char *str) {
    for (int i = 0; str[i] != '\0'; i++) {
        unsigned char c = (unsigned char)str[i];
        switch (str[i]) {
            case 8: // BS
                if (kbd_buf_end > 0) {
                    kbd_buf_end--;
                    write("\b \b", 3);
                }
                break;
            case 9: // HLT
                int spaces = 8 - (kbd_buf_end % 8);
                for (int s = 0; s < spaces && kbd_buf_end < KBD_BUF_SIZE - 1; s++) {
                    kbd_buf[kbd_buf_end++] = ' ';
                    write(" ", 1);
                }
                // write("\t", 1);
                break;
            case 10: // Line Feed (LF)
                write("\n", 1);
                break;
            case 13: // Carriage Return (CR)
                write("\n", 1);
                kbd_buf[kbd_buf_end++] = c;
                break;
            case 127: // Backspace
                if (kbd_buf_end > 0) {
                    kbd_buf_end--;
                    write("\b \b", 3);
                }
                break;
            default:
                if (c >= 32 && c <= 126) {
                    if (kbd_buf_end < KBD_BUF_SIZE - 1) {
                        kbd_buf[kbd_buf_end++] = c;
                        write((char*)&c, 1);
                    }
                } else if (c < 32) {
                    c += 64; // Convert to control character representation
                    // les autres caractères de code inférieur à 32 sont affichés par le caractère \^ suivi par le caractère 64 + code (par exemple, Ctrl+C qui donne le code 3, s'affiche \^C),
                    if (kbd_buf_end < KBD_BUF_SIZE - 1) {
                        kbd_buf[kbd_buf_end++] = c;
                        char ctrl_char[2] = {'^', c};
                        write(ctrl_char, 2);
                    }
                }
                break;
        }
        if (c == 13 || c == 10) {
            if (kbd_buf_end < KBD_BUF_SIZE)
                kbd_buf[kbd_buf_end] = '\0';
            kbd_line_ready = 1;
        }
    }
}


/*
void kbd_leds(unsigned char leds) {
    // Cette fonction peut être utilisée pour gérer les LED du clavier
    // Actuellement, elle ne fait rien, mais vous pouvez l'implémenter si nécessaire
    // Par exemple, vous pourriez mettre à jour l'état des LED sur le clavier physique
    keyboard_pckbd_leds(leds);
}*/

bool kbd_is_line_ready(void) {
    return kbd_line_ready;
}

char kbd_get_char(void) {
    if (kbd_buf_start == kbd_buf_end) {
        kbd_line_ready = 0;
        kbd_buf_start = 0;
        kbd_buf_end = 0;
        return '\0';
    }
    char c = kbd_buf[kbd_buf_start];
    kbd_buf_start++;
    return c;

}

int handler_it_kbd(void){
    // Cette fonction est appelée par le gestionnaire d'interruption du clavier
    // Elle doit lire les codes de scan du clavier et les traiter
    int scancode = inb(0x60); // Lire le code de scan depuis le port 0x60
    do_scancode(scancode); // Traiter le code de scan
    outb(0x20, 0x20); // Envoyer l'acknowledge à l'ICW du contrôleur d'interruption

    return 0;
}