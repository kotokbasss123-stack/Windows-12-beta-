#include "stardard.h"

#include "lib.h"
#include "util.h"
#include "vga.h"

static int has_word(const char *s, const char *w)
{
    size_t n = strlen(w);
    while (*s) {
        if ((*s == *w || (*s ^ 0x20) == *w) && memcmp(s, w, n) == 0)
            return 1;
        s++;
    }
    return 0;
}

static void header(const char *title)
{
    vga_set_color(VGA_BLACK, VGA_LIGHT_CYAN);
    vga_write(" ");
    vga_write(title);
    vga_write(" ");
    vga_set_color(VGA_WHITE, VGA_BLACK);
    vga_putc('\n');
}

void stardard_suite(void)
{
    vga_write_line("Stardard -- the standard Gomios suite:");
    vga_write_line("  notes table browser assistant store montage roblox");
    vga_write_line("dark translucent windows: rendered in the Ultra 64 GUI");
}

void stardard_notes(void)
{
    header("Notes");
    vga_write_line("[dark translucent panel]");
    vga_write_line("- shopping: bread, tea");
    vga_write_line("- call the bank tomorrow");
    vga_write_line("(type 'notes' again to reopen; saved in memory this session)");
}

void stardard_table(void)
{
    header("Table");
    vga_write_line("[dark translucent panel]");
    vga_write_line("item     qty   price");
    vga_write_line("coffee   2     350");
    vga_write_line("milk     1     90");
    vga_write_line("total          440");
}

void stardard_browser(const char *url)
{
    header("Gomios Navigator");
    if (!url || !*url) {
        vga_write_line("start page: gomios://home");
        vga_write_line("assistant is built in: type 'assistant <question>'");
        return;
    }
    vga_write("opening ");
    vga_write_line(url);
    vga_write_line("(network stack is on the roadmap; this is the shell demo)");
}

void stardard_assistant(const char *q)
{
    header("Gomios Assistant");
    if (!q || !*q) {
        vga_write_line("ask me: 'assistant <question>'");
        return;
    }
    if (has_word(q, "time") || has_word(q, "hour"))
        vga_write_line("the clock is on the desktop in Ultra 64 (RTC).");
    else if (has_word(q, "roblox"))
        vga_write_line("Roblox runs on the 64-bit editions. See 'store'.");
    else if (has_word(q, "slow") || has_word(q, "lag"))
        vga_write_line("close background apps; Light editions use less CPU.");
    else
        vga_write_line("noted. full on-device model is on the roadmap.");
}

void stardard_store(int argc, char **argv)
{
    header("BioStore");
    if (argc >= 3 && streq(argv[1], "install")) {
        vga_write("installing ");
        vga_write(argv[2]);
        vga_write_line("... done (demo package)");
        return;
    }
    vga_write_line("top apps:");
    vga_write_line("  roblox          games        64-bit only");
    vga_write_line("  roblox-studio   games        64-bit only");
    vga_write_line("  montage-pro     video editor 64-bit only");
    vga_write_line("install: store install <name>");
}

void stardard_montage(void)
{
    header("Montage");
    vga_write_line("[dark translucent timeline]");
    vga_write_line("| clip1 | clip2 | title | music |");
    vga_write_line("cut: 00:00-00:12   render: on the roadmap");
}

void stardard_roblox(void)
{
#ifdef __i386__
    vga_write_line("Roblox needs the 64-bit Gomios editions.");
    vga_write_line("this is the 32-bit build: light, but no 64-bit apps.");
#else
    header("Roblox");
    vga_write_line("64-bit edition detected.");
    vga_write_line("install from BioStore: store install roblox");
    vga_write_line("(the real player is a third-party app; on the roadmap)");
#endif
}
