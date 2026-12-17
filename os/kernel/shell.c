#include "shell.h"

#include "activation.h"
#include "apps.h"
#include "keyboard.h"
#include "lib.h"
#include "pit.h"
#include "stardard.h"
#include "util.h"
#include "vga.h"

#define LINE_MAX 128

static char line[LINE_MAX];
static char current_user[32];
static int users_count = 0;
static int pending_create = 0;

static void activation_screen(void)
{
    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_write_line("== Gomios activation ==");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_write_line("enter the promo code from your gift card:");
    vga_write_line("(a fresh code is required for every new user)");
}

static void create_user_screen(void)
{
    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_write_line("== create your user ==");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_write_line("createuser <name> [password]   (password is optional)");
}

static void prompt(void)
{
    vga_set_color(VGA_LIGHT_CYAN, VGA_BLACK);
    vga_write("* gomios > ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
}

static void about(void)
{
    vga_write_line("Gomios -- 'the OS that stays out of your way'");
    vga_write_line("C + C++ + Rust + asm. Educational core, not a Microsoft product.");
}

static void meminfo(void)
{
    vga_write_line("low mem: 640 KB, kernel @ 0x10000, free up to 0x9FBFF");
}

static void uptime(void)
{
    vga_write("uptime: ");
    vga_write_dec((int64_t)pit_seconds());
    vga_write_line(" s");
}

/* State persistence hooks. Weak by default (bare-metal: state lives in
 * RAM for the session); a hosted port (Android) overrides them to load
 * and save the state file, so users and burned codes survive updates. */
__attribute__((weak)) int shell_restore_user(char *name, int size)
{
    (void)name;
    (void)size;
    return 0;
}

__attribute__((weak)) void shell_state_user_created(const char *name, int has_password)
{
    (void)name;
    (void)has_password;
}

__attribute__((weak)) void shell_state_code_burned(const char *code)
{
    (void)code;
}

__attribute__((weak)) int shell_state_code_used(const char *code)
{
    (void)code;
    return 0;
}

static int split(char *s, char **argv, int max)
{
    int argc = 0;
    while (*s && argc < max) {
        while (*s == ' ')
            s++;
        if (!*s)
            break;
        argv[argc++] = s;
        while (*s && *s != ' ')
            s++;
        if (*s)
            *s++ = 0;
    }
    return argc;
}

static void dispatch(char *input)
{
    char *argv[8];
    static char qbuf[LINE_MAX];
    memcpy(qbuf, input, LINE_MAX);
    int argc = split(input, argv, 8);
    if (argc == 0)
        return;

    if (streq(argv[0], "activate") && argc == 2) {
        if (!shell_state_code_used(argv[1]) && activation_check(argv[1])) {
            activation_mark_used();
            shell_state_code_burned(argv[1]);
            pending_create = 1;
            vga_set_color(VGA_LIGHT_GREEN, VGA_BLACK);
            vga_write_line("code accepted. one user can now be created.");
            vga_set_color(VGA_WHITE, VGA_BLACK);
            if (users_count == 0)
                create_user_screen();
            else
                vga_write_line("now run: createuser <name> [password]");
        } else {
            vga_set_color(VGA_LIGHT_RED, VGA_BLACK);
            vga_write_line("invalid or already used code.");
            vga_set_color(VGA_WHITE, VGA_BLACK);
        }
        return;
    }

    if (streq(argv[0], "createuser")) {
        if (!pending_create) {
            vga_write_line("a new user needs a fresh promo code: activate <CODE>");
            return;
        }
        if (argc < 2) {
            vga_write_line("usage: createuser <name> [password]");
            return;
        }
        size_t n = strlen(argv[1]);
        if (n >= sizeof(current_user))
            n = sizeof(current_user) - 1;
        memcpy(current_user, argv[1], n);
        current_user[n] = 0;
        users_count++;
        pending_create = 0;
        shell_state_user_created(current_user, argc >= 3);
        vga_write("user '");
        vga_write(current_user);
        if (argc >= 3)
            vga_write_line("' created (password set). welcome to Gomios.");
        else
            vga_write_line("' created (no password). welcome to Gomios.");
        return;
    }

    if (users_count == 0 && !pending_create) {
        vga_write_line("activation required: activate <CODE>");
        return;
    }

    if (streq(argv[0], "help")) {
        vga_write_line("commands: help about clear echo uptime meminfo ls cat calc edit remind");
        vga_write_line("stardard: notes table browser assistant store montage roblox whoami");
    } else if (streq(argv[0], "whoami")) {
        if (users_count)
            vga_write_line(current_user);
        else
            vga_write_line("no user yet");
    } else if (streq(argv[0], "stardard")) {
        stardard_suite();
    } else if (streq(argv[0], "notes")) {
        stardard_notes();
    } else if (streq(argv[0], "table")) {
        stardard_table();
    } else if (streq(argv[0], "browser")) {
        stardard_browser(argc >= 2 ? argv[1] : "");
    } else if (streq(argv[0], "assistant")) {
        stardard_assistant(qbuf + 10);
    } else if (streq(argv[0], "store")) {
        stardard_store(argc, argv);
    } else if (streq(argv[0], "montage")) {
        stardard_montage();
    } else if (streq(argv[0], "roblox")) {
        stardard_roblox();
    } else if (streq(argv[0], "about")) {
        about();
    } else if (streq(argv[0], "clear")) {
        vga_clear();
    } else if (streq(argv[0], "echo")) {
        for (int i = 1; i < argc; i++) {
            vga_write(argv[i]);
            vga_putc(' ');
        }
        vga_putc('\n');
    } else if (streq(argv[0], "uptime")) {
        uptime();
    } else if (streq(argv[0], "meminfo")) {
        meminfo();
    } else if (streq(argv[0], "ls")) {
        apps_ls();
    } else if (streq(argv[0], "cat") && argc == 2) {
        apps_cat(argv[1]);
    } else if (streq(argv[0], "calc") && argc == 4) {
        apps_calc(argv[1], argv[2][0], argv[3]);
    } else if (streq(argv[0], "edit")) {
        apps_edit();
    } else if (streq(argv[0], "remind") && argc >= 2) {
        apps_remind(input + 7);
    } else if (streq(argv[0], "remind")) {
        apps_remind_list();
    } else {
        vga_write("no such command: ");
        vga_write_line(argv[0]);
        vga_write_line("type help");
    }
}

static void read_line(void)
{
    size_t n = 0;
    for (;;) {
        int c = keyboard_getchar();
        if (c < 0)
            continue;
        if (c == '\n') {
            vga_putc('\n');
            line[n] = 0;
            return;
        }
        if (c == '\b') {
            if (n > 0) {
                n--;
                vga_write("\b \b");
            }
            continue;
        }
        if (n < LINE_MAX - 1) {
            line[n++] = (char)c;
            vga_putc((char)c);
        }
    }
}

void shell_run(void)
{
    if (shell_restore_user(current_user, sizeof(current_user)))
        users_count = 1;
    while (users_count == 0) {
        if (!pending_create)
            activation_screen();
        read_line();
        dispatch(line);
    }
    for (;;) {
        prompt();
        read_line();
        dispatch(line);
    }
}
